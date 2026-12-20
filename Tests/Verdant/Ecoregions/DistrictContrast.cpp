#include "Verdant/Ecoregions/DistrictPattern.h"
#include "Verdant/Ecoregions/DistrictSky.h"
#include <cstdio>
#include <cstdlib>

namespace D=Verdant::Ecoregions::District;
namespace V=D::Preview;
namespace P=Verdant::Province;
#define EXPECT_DISTINCT(Expr) do {if (!(Expr)) {std::printf("FAIL line %d: %s\n",__LINE__,#Expr);std::exit(1);}} while(false)

// 16 equal-area habitats on a 4 by 4 grid of square patches. Copying,
// rotating and swapping two square interiors preserve the histogram.
static V::Result Grid(bool Rotate,bool Swap)
{
    V::Result R{};
    R.Fine.assign(D::SurveyCount,std::uint8_t(V::NonLand));
    for (int Y=0;Y<64;++Y)
    for (int X=0;X<64;++X)
    {
        int Id=(Y/16)*4+X/16;
        if (Swap && (Id==0 || Id==5)) Id=5-Id;
        const int U=Rotate ? 63-Y : X,W=Rotate ? X : Y;
        R.Fine[(224+W)*D::SurveySide+224+U]=std::uint8_t(Id);
        ++R.Coverage.Land;
        ++R.Coverage.Regions[Id].Dominant;
    }
    R.Arrangement=V::Raster::Initial;
    for (auto Code:R.Fine) V::Raster::Fold(R.Arrangement,Code);
    return R;
}

struct Hill
{
    const P::Chart& Chart;
    bool East;
    auto Seed() const {return Chart.Seed;}
    bool Valid() const {return true;}
    auto ChartSignature() const {return Chart.Signature();}
    unsigned Digest() const {return East ? 2 : 1;}
    std::optional<D::Site> Sample(double X,double Y) const
    {
        D::Site S{X,Y,35.,80.,24.,19.,.1,.7,.1,.6,.4,.6,.3,{}};
        if (std::hypot(X+Chart.Start.X,Y+Chart.Start.Y)<1.) S.BankM=-1.;
        const auto A=Chart.Start;
        const double R=std::hypot(X-A.X-(East ? 0. : 64.),Y-A.Y-(East ? 64. : 0.));
        if (R<1.) S.ElevationM+=17.6;
        return S;
    }
};

int main()
{
    auto A=Grid(false,false);
    auto B=Grid(true,false);
    const auto Turn=V::Contrast(A,B);
    EXPECT_DISTINCT(Turn && Turn->SameFamilySet && Turn->AreaDistance==0.);
    EXPECT_DISTINCT(Turn->Aligned.ChangedFamily==4096 && Turn->BestDifferent==0 && Turn->BestTransform==1);
    EXPECT_DISTINCT(Turn->First.Pairs==24 && Turn->First.Interior[0]==100 && Turn->First.BorderM[0][1]==64);
    EXPECT_DISTINCT(!Turn->PairsAdded && !Turn->PairsLost && Turn->First.WaterM[0]==128);
    auto C=Grid(false,true);
    C.Coverage.Undersized=1u<<8; // carry the supplied failure even when the set is identical
    const auto Moved=V::Contrast(A,C);
    EXPECT_DISTINCT(Moved && Moved->Second.Undersized==(1u<<8));
    EXPECT_DISTINCT(Moved->AreaDistance==0. && Moved->BestDifferent==512 && Moved->PairsLost==2 && Moved->PairsAdded==2);
    C.Fine[0]=0;
    EXPECT_DISTINCT(!V::Measure(C));

    const unsigned Required[]={101,201,301},Missing[]={101,201},All[]={201,301,101,201};
    const auto SameIncomplete=V::Audit(Required,Missing,Missing);
    EXPECT_DISTINCT(SameIncomplete && SameIncomplete->Same && !SameIncomplete->Complete());
    EXPECT_DISTINCT(V::Audit(Required,All,Required)->Complete());
    struct Counts {unsigned Forms[303]{};};
    Counts First{},Second{};
    for (unsigned Id:{101u,102u,103u,201u,202u,203u,301u,302u}) First.Forms[Id]=1;
    Second=First;
    Second.Forms[103]=0;
    const auto Forms=V::AdultForms(First,Second);
    EXPECT_DISTINCT(Forms && !Forms->Complete() && Forms->MissingSecond.size()==1 && Forms->MissingSecond[0]==103);

    const auto Chart=P::Make(204);
    const auto Keep=[]{return true;};
    A.Layout=B.Layout=Chart.Signature(); A.Terrain=1; B.Terrain=2;
    const Hill North{Chart,false},East{Chart,true};
    const auto U=V::Skyline(A,Chart,North,false,Keep),W=V::Skyline(B,Chart,East,false,Keep);
    EXPECT_DISTINCT(U && W && U->Dry && W->Dry && U->DryNeighbours==36);
    EXPECT_DISTINCT(U->RangeM[0]==64 && U->Tenths[0]==140 && W->Tenths[9]==140);
    const auto Sky=V::CompareSky(*U,*W);
    EXPECT_DISTINCT(Sky && Sky->NorthUpDegrees>.77 && Sky->BestTurnDegrees==0. && Sky->Turn==9);
    const auto Water=V::Skyline(A,Chart,North,true,Keep);
    EXPECT_DISTINCT(Water && !Water->Dry && !V::CompareSky(*U,*Water));
    EXPECT_DISTINCT(!V::Skyline(B,Chart,North,false,Keep));
    EXPECT_DISTINCT(!V::Skyline(A,Chart,North,false,[]{return false;}));
    std::puts("PASS district contrast analytic controls");
}
