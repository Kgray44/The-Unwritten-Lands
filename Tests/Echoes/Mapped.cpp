// Optional first-seed screen on read-only owner exports. No mesh creation,
// earth edits, asset registration or placement. Geometry alone can veto a
// site. The export contains no signed water, vegetation or ownership data.
#include "WildwoodStudio/StudioTerrain.h"
#include "Echoes/ProtectedWalk.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <map>

namespace E=Echoes;
namespace W=WildwoodStudio;
using Point=E::Point;
constexpr std::uint64_t FieldSeed=0x48414e414d493031ULL;
using Index=std::array<std::uint32_t,3>;

struct Faces
{
    std::vector<Point> Vertices;
    std::map<std::pair<int,int>,std::vector<Index>> Cells;

    // HanamiAstra03SignedReachActual::Save writes XYZ in cm, then int32 indices.
    explicit Faces(const char* File)
    {
        static_assert(sizeof(Point)==24 && sizeof(Index)==12);
        std::ifstream In(File,std::ios::binary);
        assert(In);
        Vertices.resize(834603);
        In.read(reinterpret_cast<char*>(Vertices.data()),Vertices.size()*sizeof(Point));
        for (auto& P : Vertices)
        {
            P={P.X*.01,P.Y*.01,P.Z*.01};
            assert(std::abs(P.X)<=257. && std::abs(P.Y)<=257. && std::isfinite(P.Z));
        }
        std::vector<Index> Triangles(5001468/3);
        In.read(reinterpret_cast<char*>(Triangles.data()),Triangles.size()*sizeof(Index));
        assert(In && In.peek()==std::ifstream::traits_type::eof());
        for (const auto& T : Triangles)
        {
            const auto& A=Vertices.at(T[0]); const auto& B=Vertices.at(T[1]); const auto& C=Vertices.at(T[2]);
            const double X=std::min({A.X,B.X,C.X}),Y=std::min({A.Y,B.Y,C.Y});
            const double MaxX=std::max({A.X,B.X,C.X}),MaxY=std::max({A.Y,B.Y,C.Y});
            // Only the west shore study window, in world space on seed 31.
            if (X>48. || MaxX< -48. || Y> -45. || MaxY< -110.) continue;
            assert(MaxX-X<12. && MaxY-Y<12.);
            for (int I=int(std::floor(X));I<=int(std::floor(MaxX));++I)
                for (int J=int(std::floor(Y));J<=int(std::floor(MaxY));++J)
                    Cells[{I,J}].push_back(T);
        }
    }

    std::optional<std::pair<double,double>> Read(double X,double Y) const
    {
        const auto It=Cells.find({int(std::floor(X)),int(std::floor(Y))});
        if (It==Cells.end()) return {};
        std::optional<std::pair<double,double>> Found;
        for (const auto& T : It->second)
        {
            const auto A=Vertices[T[0]],B=Vertices[T[1]],C=Vertices[T[2]];
            const double U=B.X-A.X,V=B.Y-A.Y,R=C.X-A.X,S=C.Y-A.Y,D=U*S-V*R;
            if (std::abs(D)<1.e-12) continue;
            const double I=((X-A.X)*S-(Y-A.Y)*R)/D,J=((Y-A.Y)*U-(X-A.X)*V)/D;
            if (I< -1.e-8 || J< -1.e-8 || I+J>1.+1.e-8) continue;
            const double H=B.Z-A.Z,K=C.Z-A.Z,Z=A.Z+I*H+J*K;
            const double Grade=std::hypot(H*S-K*V,K*U-H*R)/std::abs(D);
            if (Found && std::abs(Found->first-Z)>.001) return {};
            Found=std::make_pair(Z,Found ? std::max(Found->second,Grade) : Grade);
        }
        return Found;
    }
};

static void Review(const W::TerrainField& Field,const char* Name,const char* Geometry)
{
    const Faces Mesh(Geometry);
    const auto Layout=Field.GetRosewaterLayout();
    const auto Local=[&](double X,double Y)
    {
        const auto P=Layout.Local(X,Y);
        return Point{P.X,P.Y,0.};
    };
    std::array<E::Strip,7> Old{},Current{};
    std::ifstream Input("strips.txt");
    for (auto* Walk : {&Old,&Current})
        for (auto& Strip : *Walk)
        {
            double X,Y,U,V;
            assert(Input>>X>>Y>>U>>V>>Strip.Radius);
            Strip.A=Local(X,Y); Strip.B=Local(U,V);
        }
    const auto Bank=Old[4].A;
    const auto Recipe=[&](double X,double Y)
    {
        const auto P=Layout.World(X,Y);
        const auto Q=Field.SampleMesh(P.X,P.Y,1.);
        return E::Ground{Q.HeightM,Q.WaterSurfaceM,Q.Slope,Q.Valid,Q.Wet,!Q.Wet && (Q.Channel || Q.Pond)};
    };
    std::map<std::pair<double,double>,E::Ground> Cache;
    unsigned Missing=0;
    const auto Actual=[&](double X,double Y)
    {
        auto [I,New]=Cache.try_emplace({X,Y});
        if (New)
        {
            const auto P=Layout.World(X,Y);
            auto Q=Recipe(X,Y);
            const auto Face=Mesh.Read(P.X,P.Y);
            if (!Face) {++Missing; Q.Valid=false;}
            else
            {
                Q.Z=Face->first; Q.Grade=Face->second;
                // Recipe water is a hypothesis only. Do not turn uncertain
                // shoreline points into new dry ground or a working port.
                if (Q.Wet && Q.Stage-Q.Z<=.025) Q.Valid=false;
            }
            I->second=Q;
        }
        return I->second;
    };
    const auto Link=[&](E::Site& S,const auto& Sample)
    {
        const auto End=Bank.Y>S.Floor.Y ? S.Path.back() : S.Path.front();
        const double X=End.X-Bank.X,Y=End.Y-Bank.Y,D=std::hypot(X,Y);
        if (D<12.8) return false;
        const auto Station=[&](double T,double W){return Point{Bank.X+(X*T+Y*W)/D,Bank.Y+(Y*T-X*W)/D,0.};};
        for (int I=0;I<=17;++I)
            for (double W : {-.55,0.,.55})
            {
                const auto P=Station(I*.4,W);
                if (!Sample(P.X,P.Y).Dry()) return false;
            }
        return E::FromBend(S,Station(6.8,0.),Sample);
    };
    unsigned Count=0,Fit=0,Connected=0,Clear=0;
    for (int Y=-35;Y<=35;++Y)
    {
        const double Edge=Layout.LakeX-Layout.RX*std::sqrt(1.-Y*Y/(Layout.RY*Layout.RY));
        for (double Offset : {1.5,2.,2.5,3.,3.5,4.,4.5})
        {
            const E::Reach R{1000+Count++,Edge-Offset,double(Y),60,61,true,5.8};
            auto S=E::Survey(E::Mill,3,FieldSeed,R,Actual);
            if (R.Id==1041)
            {
                auto Baseline=E::Survey(E::Mill,3,FieldSeed,R,Recipe);
                assert(Baseline && Link(*Baseline,Recipe));
                const auto Room=E::Interior(*Baseline,{});
                const auto A=E::Clearance(*Baseline,Room,Old),B=E::Clearance(*Baseline,Room,Current);
                assert(A && B && E::PreservesWalks(*Baseline,Room,Old,Current));
                unsigned FailGrade=0,FailDepth=0;
                double Worst=0.,Lowest=100.,Highest=-100.,Shallow=100.;
                for (int I=-5;I<=5;++I)
                    for (int J=-5;J<=5;++J)
                    {
                        const auto Q=Actual(R.X+.4*I,R.Y+.4*J);
                        Worst=std::max(Worst,Q.Grade);
                        Lowest=std::min(Lowest,Q.Z); Highest=std::max(Highest,Q.Z);
                        FailGrade+=unsigned(Q.Grade>.35);
                    }
                for (double I : {-.35,0.,.35})
                    for (double J : {-1.25,-.6,0.,.6,1.25})
                    {
                        const auto Q=Actual(R.X+R.RunnerX+I,R.Y+J);
                        Shallow=std::min(Shallow,Q.Stage-Q.Z);
                        FailDepth+=unsigned(!Q.Wet || !Q.Valid || Q.Stage-Q.Z<.16);
                    }
                std::printf("%s 1041 pad relief %.4f, worst grade %.4f, above .35 %u/121, "
                    "wheel min depth estimate %.4f, out of range %u/15\n",Name,Highest-Lowest,Worst,FailGrade,Shallow,FailDepth);
                // Deliberately cross the cottage and the last paving stone.
                auto Blocked=Current;
                Blocked[0]={Baseline->Cottage,Baseline->Cottage,.05};
                assert(!E::PreservesWalks(*Baseline,Room,Old,Blocked));
                Blocked[0]={Baseline->Approach.back(),Baseline->Approach.back(),.05};
                assert(!E::PreservesWalks(*Baseline,Room,Blocked,Current));
                assert(!E::PreservesWalks(*Baseline,Room,Old,{}));
                std::printf("%s origin 1041 recipe strip gaps %.3f/%.3f m, mapped fit %d\n",Name,*A,*B,int(bool(S)));
            }
            if (!S) continue;
            ++Fit;
            if (!Link(*S,Actual)) continue;
            ++Connected;
            const auto Room=E::Interior(*S,{});
            if (!E::PreservesWalks(*S,Room,Old,Current)) continue;
            if (++Clear<=3) std::printf("%s provisional origin %llu bounds %.3f/%.3f m\n",Name,R.Id,
                *E::Clearance(*S,Room,Old),*E::Clearance(*S,Room,Current));
        }
    }
    std::printf("%s samples %zu, origins %u, fit %u, linked %u, strip clear %u\n",
        Name,Cache.size(),Count,Fit,Connected,Clear);
    std::printf("Missing mapped samples %u\n",Missing);
    std::fflush(stdout);
    assert(Count==497 && !Cache.empty() && !Missing && !Fit);
}

int main(int argc,char** argv)
{
    assert(argc==3);
    W::TerrainRecipe R;
    R.Seed=FieldSeed; R.Version=W::RosewaterTerrainVersion;
    R.HalfExtentM=256.; R.CellM=4.; R.ReliefM=84.; R.MicroReliefM=.42; R.FineReliefM=.055;
    R.ContinuousDryValley=R.NaturalInletBanks=R.NaturalDryLandforms=true;
    W::TerrainField Field; assert(Field.Build(R) && Field.GetRosewaterLayout().Quarter==1);
    Review(Field,"control",argv[1]);
    Review(Field,"candidate",argv[2]);
}
