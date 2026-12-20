// C++20. Limits in this fixture exercise the virtual device only.
#include "../../Source/UnwrittenLands/Tether/TreeGrip.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
namespace Grip=Tether::TreeGrip;
namespace Reel=Ingenuity::Reel;
void Require(bool Pass,int LineNumber)
{
    if (!Pass) { std::fprintf(stderr,"sleeve line %d\n",LineNumber); std::exit(1); }
}
}
#define VERIFY_BELT(...) Require((__VA_ARGS__),__LINE__)
int main()
{
    constexpr double Scale=.9948992097071496;
    const Grip::Sleeve Signed{123,2.223+.1,1.725+.1,true};
    VERIFY_BELT(Signed.Fits() && Signed.Opening()-Grip::PadRadius>=5.);
    for (auto Bad:{Grip::Sleeve{},Grip::Sleeve{0,2.,1.,true},Grip::Sleeve{1,2.,1.,false},
         Grip::Sleeve{1,6.001,1.,true},Grip::Sleeve{1,1.,2.001,true},
         Grip::Sleeve{1,-.01,0.,true},Grip::Sleeve{1,0.,std::numeric_limits<double>::quiet_NaN(),true}})
        VERIFY_BELT(!Bad.Fits());
    const double Radius=16.*Scale;
    const auto Kit=Reel::Inspect(Reel::Field(),Reel::Stock(22,11,{31,32,33,34},12000.));
    const Grip::Head Tool{Reel::Fixed(Kit,Reel::Socket::Head),Kit.Revision,52,600000.,.006,.8,7500.,2600.,500.};
    const Grip::Timber Tree{876183355565ULL,9,.8,7200.,5600.,18000.,480.,true};
    std::array<Grip::Contact,4> Pads{};
    for (int I=0;I<4;++I)
        Pads[I]={Tree.Feature,Grip::Pad(Radius,I),{0.,double(Grip::Side(I)),0.},true};
    const auto Limit=Grip::Measure(Kit,Tool,Tree,Radius,215.,Pads,0.,Signed.Opening());
    VERIFY_BELT(Limit.Rated(Kit) && std::abs(Limit.WorkJ-54.)<1.e-8);
    for (int I=0;I<4;++I)
    {
        auto Drift=Pads;
        Drift[I].Local.Y+=.051;
        VERIFY_BELT(!Grip::Measure(Kit,Tool,Tree,Radius,215.,Drift).Rated(Kit));
        Drift=Pads;
        ++Drift[I].Feature;
        VERIFY_BELT(!Grip::Measure(Kit,Tool,Tree,Radius,215.,Drift).Rated(Kit));
    }
    for (int I=0;I<=1000;++I)
    {
        const auto P=Grip::Shape(.001*I,Radius,Tool.CompressionM,Signed.Opening());
        const auto Fit=Grip::Skirt(P,Signed);
        VERIFY_BELT(Fit.Inner>=0. && Fit.Inner<Fit.Outer && Fit.Outer<=Radius+7.11);
        if (I>=420 && I<=740) VERIFY_BELT(Fit.Inner>=Radius+5. && Fit.Inner>Radius+Signed.BulgeCm);
        if (I==1000)
        {
            VERIFY_BELT(Fit.Inner<Radius-Signed.InsetCm && Fit.Outer>Radius+Signed.BulgeCm);
            VERIFY_BELT(Fit.Seal>Signed.InsetCm && std::abs(P.Depth-Grip::Back-Radius)<1.e-8);
        }
    }
    const Grip::L::Stamp Seen{{1,2,3,4,5},70,2};
    auto Next=Seen;
    VERIFY_BELT(!Grip::ProposedStamp(Seen,Seen));
    ++Next.Step;
    VERIFY_BELT(Grip::ProposedStamp(Seen,Next));
    for (int I=0;I<4;++I)
    {
        auto Other=Next;
        if (I==0) ++Other.Step;
        if (I==1) ++Other.Route;
        if (I==2) ++Other.Identity.Generation;
        if (I==3) ++Other.Identity.WorldRevision;
        VERIFY_BELT(!Grip::ProposedStamp(Seen,Other));
    }
    auto Last=Seen;
    Last.Step=std::numeric_limits<Grip::Id>::max();
    Next.Step=0;
    VERIFY_BELT(!Grip::ProposedStamp(Last,Next));
    std::printf("sleeve 202, signed shell and next-step gate, %.2f J\n",Limit.WorkJ);
}
