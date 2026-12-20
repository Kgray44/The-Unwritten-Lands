#include "Verdant/Ecoregions/DistrictPreview.h"
#include <cstdio>
#include <cstdlib>
#include <numeric>

namespace P=Verdant::Province;
namespace D=Verdant::Ecoregions::District;
namespace V=D::Preview;
using F=Verdant::Ecoregions::Family;
#define EXPECT_MAP(Expr) do { if (!(Expr)) {std::printf("FAIL line %d: %s\n",__LINE__,#Expr); std::exit(1);} } while(false)

// Exercise the same survey and actual chart on known samples. The tiny
// northwest corner is intentionally insufficient for habitat admission.
struct Draft
{
    const P::Chart& Chart;
    int Sand=15;
    int Channel=0;
    bool Missing=false;
    mutable unsigned Calls=0;

    bool Valid() const { return true; }
    auto Seed() const { return Chart.Seed; }
    auto ChartSignature() const { return Chart.Signature(); }
    std::uint64_t Digest() const { return 1200+Sand+100*Channel; }

    struct Sample : D::Site { double Grade=0.; };
    std::optional<Sample> At(int X,int Y) const
    {
        ++Calls;
        if (Missing && X==2 && Y==-2) return {};
        Sample S{};
        S.X=X; S.Y=Y;
        S.ElevationM=-1.; S.CoastM=-1.;
        if (X<1010 || Y>-1010) return S;
        const int I=4*((1022-X)/4)+(Y+1022)/4;
        S.CoastM=310.;
        S.BankM=I==Channel ? -1. : 100.;
        S.ChannelM=I==Channel ? 0. : 105.;
        if (I==Channel) return S;
        constexpr double Grades[]={.25,.52,.80,1.25,1.26};
        S.Grade=Grades[I%5];
        S.ElevationM=165.;
        if (I==Sand) S.CoastM=S.ElevationM=1.;
        return S;
    }
};

int main()
{
    static_assert(V::Raster::Index(0,4)==127*128);
    static_assert(V::Raster::Index(511,4)==0);
    static_assert(V::Raster::Index(512*512-1,4)==127);
    static_assert(V::Raster::Index(512*511,4)==128*128-1);
    const auto Chart=P::Make(204);
    const auto Other=P::Make(232);
    const auto Keep=[] {return true;};
    Draft Land{Chart};
    const auto A=V::Read(Chart,Land,Keep);
    EXPECT_MAP(A && Land.Calls==D::SurveyCount && A->Cells.size()==128*128);
    EXPECT_MAP(A->Coverage.Land==15 && !A->Coverage.Complete());
    const unsigned Both=(1u<<unsigned(F::Alpine))|(1u<<unsigned(F::Dune));
    EXPECT_MAP(A->Coverage.Missing==(65535u^Both) && A->Coverage.Undersized==Both);
    EXPECT_MAP(A->Missed==(1u<<unsigned(F::Dune)));
    EXPECT_MAP(A->U==(1024.+Chart.Start.Y)/2048. && A->V==(1024.-Chart.Start.X)/2048.);
    const auto& NW=A->Cells[0];
    EXPECT_MAP(NW.Land==15 && NW.River==1 && NW.HeightM==144.375);
    EXPECT_MAP(NW.Dominant==unsigned(F::Alpine) && NW.Votes==14);
    EXPECT_MAP(A->Cells[1].Dominant==V::NonLand && A->Cells.back().Land==0);
    EXPECT_MAP(A->Fine[0]==V::NonLand && A->Fine[3*512+3]==unsigned(F::Dune));
    for (unsigned N:A->Slopes) EXPECT_MAP(N==3);
    const auto& Hills=A->FamilySlopes[unsigned(F::Alpine)];
    EXPECT_MAP(std::accumulate(Hills.begin(),Hills.end(),0u)==14);
    EXPECT_MAP(A->FamilySlopes[unsigned(F::Dune)][0]==1);

    // A different seed and ticket alone cannot manufacture a difference.
    const auto Same=V::Read(Other,Draft{Other},Keep);
    EXPECT_MAP(Same && Same->Layout!=A->Layout && Same->Cells==A->Cells &&
        Same->Arrangement==A->Arrangement && Same->Footprints==A->Footprints);
    const auto Moved=V::Read(Chart,Draft{Chart,12},Keep);
    EXPECT_MAP(Moved && Moved->Arrangement!=A->Arrangement && Moved->MapSignature==A->MapSignature);
    const auto Shift=V::Compare(*A,*Moved);
    EXPECT_MAP(Shift && Shift->SharedLand==15 && Shift->ChangedFamily==2 && !Shift->ChangedLandMask);
    const auto Shore=V::Read(Chart,Draft{Chart,15,1},Keep);
    EXPECT_MAP(Shore);
    const auto Tide=V::Compare(*A,*Shore);
    EXPECT_MAP(Tide && Tide->SharedLand==14 && Tide->ChangedLandMask==2 && !Tide->ChangedFamily);

    Draft Partial{Chart};
    EXPECT_MAP(!V::Read(Other,Partial,Keep) && !Partial.Calls);
    EXPECT_MAP(!V::Read(Chart,Partial,[&]{return Partial.Calls<512;}));
    EXPECT_MAP(Partial.Calls==512);
    Partial.Missing=true;
    EXPECT_MAP(!V::Read(Chart,Partial,Keep));
    std::puts("PASS district preview mapping, admission failures and arrangement comparisons");
}
