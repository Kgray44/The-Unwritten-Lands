#include "Verdant/Ecoregions/DistrictSurvey.h"
#include <cstdio>
#include <cstdlib>

namespace D=Verdant::Ecoregions::District;
using Family=Verdant::Ecoregions::Family;
#define REQUIRE_MARSH(Test) do {if (!(Test)) {std::printf("FAIL line %d: %s\n",__LINE__,#Test); std::exit(1);}} while(false)

// Synthetic soft bank at 45 degrees. Seven sample centres per row over
// eight rows, with a 4 m lateral offset per row. The outer edge is moist
// but off the contributing-area thread. This uses the ordinary connected
// survey test, including its unchanged axial span.
static D::Site Bank(int X,int Y)
{
    const double B=3.+double(X-Y)/std::sqrt(2.);
    D::Site S{double(X),double(Y),1.4+.18*B,76.,B+9.,B,.18,
        .57,.10,.36+.21*(1.-Coast::Ramp(0.,24.,B)),.31,.72,.06,{}};
    S.Region.Affinity[unsigned(Family::Marsh)]=.90;
    S.Region.Affinity[unsigned(Family::Riparian)]=.10;
    return S;
}

int main()
{
    const auto Map=D::Survey([](int X,int Y)->std::optional<D::Site>{
        auto S=Bank(X,Y);
        if (Y<2 || Y>30 || X<Y || X>Y+24) S.CoastM=-1.;
        return S;
    });
    REQUIRE_MARSH(Map && Map->Land==56);
    const auto& M=Map->Regions[unsigned(Family::Marsh)];
    REQUIRE_MARSH(M.Substantial && M.Largest==56 && M.LongestM==24);
    const auto Edge=Bank(26,2);
    for (unsigned I=0;I<7;++I)
    {
        auto S=Edge;
        if (I==0) S.Moisture=.32;
        if (I==1) S.Bedrock=.40;
        if (I==2) S.LandscapeGrade=.38;
        if (I==3) S.Soil=.26;
        if (I==4) S.ElevationM=10.;
        if (I==5) S.CoastM=220.;
        if (I==6) { S.BankM=32.; S.ChannelM=42.; }
        const auto C=D::Sample(S);
        REQUIRE_MARSH(C && D::Leading(*C)!=Family::Marsh);
    }
    std::puts("PASS oblique estuary bench and dry edge controls");
}
