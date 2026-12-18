#include "ForgeRecord.h"
#include <cstdio>
#include <filesystem>
#include <fstream>

using namespace Ingenuity::Forge;

namespace
{
// Private editor workshop identity, matching FStation::Record.
constexpr std::uint32_t Owner=0x49474633u, Site=0x42454433u;
using Data=std::vector<std::uint8_t>;

int Fail(const char* Reason,int Frame=0)
{
    std::fprintf(stderr,"FORGE FAIL frame=%d reason=%s\n",Frame,Reason);
    return 1;
}

struct Replay
{
    Layout L;
    Motion M;
    Train T;
    Data Bytes;
    bool Read(const Data& Input)
    {
        return Load(Input,Owner,Site,L,M,T) && Save(L,M,Owner,Site,Bytes) && Bytes==Input;
    }
    bool Frame()
    {
        const auto Old=M;
        if (!M.Advance(L,T,1./60.) || M.InputJ<Old.InputJ || M.LightJ<Old.LightJ ||
            M.HeatJ<Old.HeatJ || !RecordDetail::Behavior(M,T)) return false;
        return Save(L,M,Owner,Site,Bytes);
    }
    void Report(int N) const
    {
        std::printf("FORGE state frame=%d turning=%d trip=%d omegaRadS=%.17g outputW=%.17g "
                    "inputJ=%.17g kineticJ=%.17g heatJ=%.17g lightJ=%.17g residualJ=%.17g debtS=%.17g\n",
                    N,int(M.Turning),int(M.Trip),M.Omega,M.OutputW,M.InputJ,M.Kinetic(T),
                    M.HeatJ,M.LightJ,M.Balance(T),M.Debt);
        for (int I=0;I<L.Count;++I)
        {
            const auto& P=L.Parts[I];
            if (P.Type==Kind::Gear || P.Type==Kind::Generator)
                std::printf("FORGE rotor frame=%d id=%u kind=%s ratio=%.17g omegaRadS=%.17g spinRad=%.17g\n",
                            N,unsigned(P.Id),P.Type==Kind::Gear ? "gear" : "generator",
                            T.Ratios[I],M.Omega*T.Ratios[I],P.Spin);
        }
    }
    void Describe() const
    {
        int Meshes=0, Supports=0;
        bool ReversedLoad=false;
        for (int I=0;I<L.Count;++I)
        {
            if (T.Supported[I]) ++Supports;
            if (L.Parts[I].Type==Kind::Generator && T.Ratios[I]<0.) ReversedLoad=true;
        }
        for (int I=0;I<T.Count;++I)
        {
            const auto& Edge=T.Links[I];
            if (L.Parts[Edge.A].Type==Kind::Gear && L.Parts[Edge.B].Type==Kind::Gear) ++Meshes;
        }
        const bool Gear8=L.Count==8 && T.Valid && T.Used==6 && Meshes==1 && Supports==2 && ReversedLoad;
        std::printf("FORGE record bytes=%zu parts=%d routes=%d valid=%d driven=%d links=%d "
                    "meshes=%d gear8=%d inertiaKgM2=%.17g\n",Bytes.size(),L.Count,L.Routes,
                    int(T.Valid),T.Used,T.Count,Meshes,int(Gear8),T.J);
        for (int I=0;I<T.Count;++I)
        {
            const auto& Edge=T.Links[I];
            const auto& A=L.Parts[Edge.A];
            const auto& B=L.Parts[Edge.B];
            if (A.Type!=Kind::Gear || B.Type!=Kind::Gear) continue;
            const auto R=Compare(A,B);
            std::printf("FORGE mesh a=%u b=%u teethA=%d teethB=%d ratio=%.17g centresCm=%.17g "
                        "overlapCm=%.17g contactRatio=%.17g backlashCm=%.17g phaseError=%.17g "
                        "capacityNm=%.17g efficiency=%.17g\n",unsigned(A.Id),unsigned(B.Id),
                        A.Teeth.Count,B.Teeth.Count,Edge.Ratio,R.Radial,R.Contact.Overlap,
                        R.Contact.Contact,R.Contact.Backlash,R.Contact.PhaseError,Edge.MaxNm,Edge.Efficiency);
        }
    }
};
}

#ifdef _WIN32
int wmain(int Argc,wchar_t** Argv)
#else
int main(int Argc,char** Argv)
#endif
{
    if (Argc!=2) return Fail("expected one Assembly.igf path");
    std::ifstream File(std::filesystem::path(Argv[1]),std::ios::binary);
    if (!File) return Fail("cannot open record");
    // Read one byte past the largest wire record to reject an appended tail
    // without trusting a file size or allocating from file contents.
    Data Input(RecordDetail::Maximum+1);
    File.read(reinterpret_cast<char*>(Input.data()),std::streamsize(Input.size()));
    if (File.bad() || !File.eof() || File.gcount()<=0) return Fail("read error or invalid size");
    Input.resize(std::size_t(File.gcount()));
    Replay A,B;
    if (!A.Read(Input) || !B.Read(Input)) return Fail("invalid or noncanonical record");
    A.Describe();
    A.Report(0);
    const Motion Start=A.M;
    double Peak=std::abs(A.M.Balance(A.T));
    for (int N=1;N<=120;++N)
    {
        if (!A.Frame() || !B.Frame()) return Fail("invalid motion or energy",N);
        if (A.Bytes!=B.Bytes) return Fail("divergent replay",N);
        Peak=std::max(Peak,std::abs(A.M.Balance(A.T)));
    }
    A.Report(120);
    std::printf("FORGE PASS frames=120 hz=60 matched=120 maxResidualJ=%.17g deltaInputJ=%.17g "
                "deltaLightJ=%.17g deltaHeatJ=%.17g deltaKineticJ=%.17g\n",Peak,A.M.InputJ-Start.InputJ,
                A.M.LightJ-Start.LightJ,A.M.HeatJ-Start.HeatJ,A.M.Kinetic(A.T)-Start.Kinetic(A.T));
    return 0;
}
