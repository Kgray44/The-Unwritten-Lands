#include "Verdant/Ecoregions/District.h"
#include "Verdant/Province.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace D=Verdant::Ecoregions::District;
namespace E=Verdant::Ecoregions;
using F=E::Family;
#define REQUIRE_DISTRICT(Test) do {if (!(Test)) {std::printf("FAIL line %d: %s\n",__LINE__,#Test); std::exit(1);}} while(false)

static D::Site Suitable(F Kind)
{
    D::Site S{0.,0.,38.,210.,121.,115.,.10,.78,.09,.57,.33,.67,.48,{}};
    S.Region.Affinity[unsigned(Kind)]=1.;
    switch (Kind)
    {
        case F::Riparian: S.BankM=2.; S.ChannelM=7.; S.Moisture=.8; break;
        case F::Marsh: S.Drainage=1.; S.Moisture=.97; S.LandscapeGrade=.01; break;
        case F::Mountain: S.ElevationM=81.; S.LandscapeGrade=.42; S.Bedrock=.39; break;
        case F::Subalpine: S.ElevationM=108.; break;
        case F::Alpine: S.ElevationM=164.; break;
        case F::RockyCoast: S.Bedrock=.87; S.LandscapeGrade=.66; [[fallthrough]];
        case F::Dune: S.CoastM=3.; S.ElevationM=1.; break;
        case F::CoastalWood: S.CoastM=43.; S.ElevationM=13.; break;
        case F::Storm: S.Exposure=.8; break;
        default: break;
    }
    return S;
}

static void Check(const E::Community& C)
{
    double Sum=0.;
    for (double V:C.Weights) { REQUIRE_DISTRICT(E::Detail::Fraction(V)); Sum+=V; }
    REQUIRE_DISTRICT(std::abs(Sum-1.)<1.e-5 && !C.HasMeasuredCanopy);
    REQUIRE_DISTRICT(std::abs(C.Conifer+C.Hardwood+C.Pioneer+C.Wetwood-1.f)<1.e-5f);
    const auto H=D::Pressure(C);
    for (double V:{H.Enclosure,H.Open,H.Pioneer,H.Lee,H.Evergreen,H.Mature,H.Fallen,H.Density,H.Moisture})
        REQUIRE_DISTRICT(E::Detail::Fraction(V));
}

int main()
{
    for (unsigned I=0;I<E::FamilyCount;++I)
    {
        const auto C=D::Sample(Suitable(F(I)));
        REQUIRE_DISTRICT(C);
        Check(*C);
        REQUIRE_DISTRICT(C->Weight(F(I))>.40);
        for (float W:C->Weights) REQUIRE_DISTRICT(W<=C->Weight(F(I)));
    }
    auto Low=Suitable(F::Hardwood);
    auto Gap=Suitable(F::Meadow);
    REQUIRE_DISTRICT(D::Pressure(*D::Sample(Gap)).Open>D::Pressure(*D::Sample(Low)).Open);
    REQUIRE_DISTRICT(D::Sample(Low)->Hardwood>D::Sample(Suitable(F::OldGrowth))->Hardwood);
    REQUIRE_DISTRICT(D::Sample(Suitable(F::Storm))->Disturbance>D::Sample(Low)->Disturbance);
    auto High=Low;
    High.ElevationM=165.;
    REQUIRE_DISTRICT(D::Sample(High)->Density==0.f && D::Sample(High)->Weight(F::Alpine)>.9);
    auto Sea=Low;
    Sea.CoastM=-.1;
    REQUIRE_DISTRICT(!D::Sample(Sea));
    auto Bed=Low;
    Bed.BankM=-.01;
    REQUIRE_DISTRICT(!D::Sample(Bed));
    auto Invalid=Low;
    Invalid.Region.Affinity.fill(0.);
    REQUIRE_DISTRICT(!D::Sample(Invalid));
    Invalid=Low;
    Invalid.X=std::numeric_limits<double>::quiet_NaN();
    REQUIRE_DISTRICT(!D::Sample(Invalid));
    Low.Region=Suitable(F::Dune).Region;
    REQUIRE_DISTRICT(D::Sample(Low)->Weight(F::Dune)==0.f);
    // Analytic fixture on the actual global chart. No generated terrain
    // or production coverage is asserted by this test.
    for (unsigned Seed:{204u,232u,1166u,0u})
    {
        const auto Chart=Verdant::Province::Make(Seed);
        auto Read=[&](double X,double Y){
            auto S=Suitable(F::Mixed);
            S.X=X; S.Y=Y;
            return D::Sample(D::At(S,D::Context{Chart.Affinity(X,Y)}));
        };
        for (int X=-832;X<=832;X+=64)
        {
            const auto West=Read(X-1.e-4,8.),East=Read(X+1.e-4,8.),Centre=Read(X,8.);
            REQUIRE_DISTRICT(West && East && Centre && Centre==Read(X,8.));
            Check(*Centre);
            for (unsigned I=0;I<E::FamilyCount;++I)
                REQUIRE_DISTRICT(std::abs(West->Weights[I]-East->Weights[I])<.001);
        }
    }
    std::puts("PASS district responses and chart seam fixtures");
}
