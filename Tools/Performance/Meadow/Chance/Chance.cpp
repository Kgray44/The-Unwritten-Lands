// Standalone density stage. No UObject, editor resources or renderer.
#include <Habitat.h>
#include <CoastLandform.h>
#include <array>
#include <bit>
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace
{
using namespace Coast;
struct Site
{
    int U,V,Part;
    double X,Y,Z,Grade,Gap;
};
struct Plant
{
    std::size_t Index;
    double Width,Breadth,Height;
    bool operator==(const Plant& R) const
    {
        auto Bits=[](double V){return std::bit_cast<std::uint64_t>(V);};
        return Index==R.Index && Bits(Width)==Bits(R.Width) && Bits(Breadth)==Bits(R.Breadth)
            && Bits(Height)==Bits(R.Height);
    }
};

// Same seeded jitter and sampling as AddMeadowTile. Synthetic square rocks
// deliberately vary fringe load. No BedAt override or asset hull is inferred.
std::vector<Site> Make(const Field& F,int Version,int Spacing)
{
    std::vector<Site> Sites;
    const double Step=F.Radius/128.;
    auto H=[&](int X,int Y){return 100.*TerrainHeight(F,Version,(X-128)*Step,(Y-128)*Step);};
    for (int V=-48;V<48;++V)
    for (int U=-48;U<48;++U)
    {
        const double CX=Spacing ? (std::floor((U+.5)/Spacing)+.5)*Spacing : 0.;
        const double CY=Spacing ? (std::floor((V+.5)/Spacing)+.5)*Spacing : 0.;
        auto Distance=[&](double X,double Y){return std::max(std::abs(X-CX),std::abs(Y-CY))*100.-85.;};
        const double Centre=Distance(U+.5,V+.5);
        const bool Rim=Spacing && Centre>=-71. && Centre<152.;
        for (int Part=0;Part<(Rim ? 10 : 1);++Part)
        {
            auto Rand=[&](U32 Salt){return Unit(F.Seed,U,V,114+Salt+Part*401);};
            const double X=U+(Part ? ((Part-1)%3+.05+.9*Rand(0))/3. : .04+.92*Rand(0));
            const double Y=V+(Part ? ((Part-1)/3+.05+.9*Rand(1))/3. : .04+.92*Rand(1));
            const double Gap=Part ? Distance(X,Y) : 0.;
            if (Part && (Gap<13. || Gap>29.+103.*Rand(7))) continue;
            const double GX=X/Step+128.,GY=Y/Step+128.;
            const int I=int(GX),J=int(GY);
            const double A=GX-I,B=GY-J;
            const bool Upper=A+B>1.;
            const double P=Upper ? H(I+1,J+1) : H(I,J);
            const double DX=(Upper ? H(I,J+1) : H(I+1,J))-P;
            const double DY=(Upper ? H(I+1,J) : H(I,J+1))-P;
            const double Z=P+DX*(Upper ? 1.-A : A)+DY*(Upper ? 1.-B : B);
            if (Z<=105. || (HasCoves(Version) && Z<480. && Rand(12)<LandformAt(F,X,Y,Z*.01).Sand)) continue;
            Sites.push_back({U,V,Part,X,Y,Z,std::max(std::abs(DX),std::abs(DY))/(100.*Step),Gap});
        }
    }
    return Sites;
}

template<bool Reference,bool Count>
__declspec(noinline) std::size_t Select(const Coast::Field& Field,const std::vector<Site>& Sites,
    float GrassCover,bool TryChance,std::vector<Plant>& Output)
{
    std::size_t Calls=0;
    Output.clear();
    for (std::size_t Index=0;Index<Sites.size();++Index)
    {
        const auto& [U,V,Part,X,Y,Z,Grade,Gap]=Sites[Index];
        auto Rand=[&](U32 Salt){return Unit(Field.Seed,U,V,114+Salt+Part*401);};
        if constexpr (Reference)
        {
#include <Reference.inl>
            Output.push_back({Index,Width,Breadth,Height});
        }
        else
        {
#include <Trial.inl>
            Output.push_back({Index,Width,Breadth,Height});
        }
    }
    return Calls;
}

void Check(bool Result)
{
    if (!Result) throw std::runtime_error("Density parity failed");
}

void Verify()
{
    std::size_t Total=0,Kept=0,Calls=0;
    for (int Version:{2,3,4,5})
    for (auto F:{Field{1166,512.,84.},Field{109,256.,150.},Field{39,1024.,10.}})
    {
        auto Sites=Make(F,Version,7);
        // Explicit slope, path, shore, gap and high-cover boundaries.
        for (double X:{-1.,0.,.7,2.28})
        for (double Z:{105.,105.01,395.,800.})
        for (double Grade:{0.,.28,.73,2.})
        for (double Gap:{13.,24.,70.,132.})
        for (int Part=0;Part<=9;++Part)
            Sites.push_back({int(X),-1,Part,X,-.7,Z,Grade,Gap});
        for (float Cover:{0.f,.01f,.5f,1.f,1.7f,1.88f,1.9f,2.35f,4.f})
        {
            std::vector<Plant> Oracle,Trial;
            Check(Select<true,true>(F,Sites,Cover,false,Oracle)==Sites.size());
            Check(Select<false,true>(F,Sites,Cover,false,Trial)==Sites.size() && Oracle==Trial);
            Calls+=Select<false,true>(F,Sites,Cover,true,Trial);
            Check(Oracle==Trial);
            Total+=Sites.size();
            Kept+=Oracle.size();
        }
    }
    Check(Kept>0 && Calls>=Kept && Calls<Total);
    std::printf("PASS decisions=%zu kept=%zu calls=%zu saved=%zu\n",Total,Kept,Calls,Total-Calls);
}

void Pairs(int Spacing,float Cover)
{
    const Field F{1166,512.,84.};
    const auto Sites=Make(F,5,Spacing);
    std::vector<Plant> Oracle,Trial;
    Oracle.reserve(Sites.size());
    Trial.reserve(Sites.size());
    Select<true,true>(F,Sites,Cover,false,Oracle);
    const auto Calls=Select<false,true>(F,Sites,Cover,true,Trial);
    Check(Oracle==Trial && !Oracle.empty());
    const auto Fringe=std::count_if(Sites.begin(),Sites.end(),[](const Site& S){return S.Part!=0;});
    std::printf("case spacing=%d cover=%.2f sites=%zu fringe=%lld kept=%zu calls=%zu\n",
                Spacing,Cover,Sites.size(),static_cast<long long>(Fringe),Trial.size(),Calls);
    auto Time=[&](bool Original)
    {
        using Clock=std::chrono::steady_clock;
        double Sum=0.;
        for (int Repeat=0;Repeat<5;++Repeat)
        {
            const auto Start=Clock::now();
            if (Original) Select<true,false>(F,Sites,Cover,false,Trial);
            else Select<false,false>(F,Sites,Cover,true,Trial);
            const auto End=Clock::now();
            Check(Oracle==Trial);
            Sum+=std::chrono::duration<double,std::milli>(End-Start).count();
        }
        return Sum/5.;
    };
    for (int I=-2;I<12;++I)
    {
        const bool First=I%2==0;
        const double A=Time(First),B=Time(!First);
        if (I>=0) std::printf("pair %d %.6f %.6f\n",I,First ? A : B,First ? B : A);
    }
}
}

int main(int Argc,char** Argv) try
{
    if (Argc!=2) return 2;
    const std::string_view Mode=Argv[1];
    if (Mode=="--verify") Verify();
    else if (Mode=="--pairs")
    {
        Pairs(0,2.35f);
        Pairs(14,1.f);
        Pairs(14,2.35f);
        Pairs(7,2.35f);
        Pairs(7,4.f);
    }
    else return 2;
}
catch (const std::runtime_error& Error)
{
    std::fprintf(stderr,"%s\n",Error.what());
    return 1;
}
