#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiPetalSupportFit.h"
#include <cassert>
#include <array>
using namespace Verdant::Zephyr::HanamiGround::SpringCarpet;
int main()
{
    const std::array<SupportFitSample,5> sloping{{{-7,-7,-.21},{7,-7,.07},{-7,7,-.07},{7,7,.21},{0,0,0}}};
    const auto Fit=FitPetalSupportPlane(sloping);
    assert(Fit.Valid&&Fit.UseTilt&&Fit.BeforeSpan>.4&&Fit.AfterSpan<.001);
    assert(Fit.GradientX>.019&&Fit.GradientX<.021&&Fit.GradientY>.009&&Fit.GradientY<.011);
    auto Flat=sloping;for(auto& P:Flat)P.ResidualCm=.08;
    assert(FitPetalSupportPlane(Flat).Valid&&!FitPetalSupportPlane(Flat).UseTilt);
    auto TooSteep=sloping;for(auto& P:TooSteep)P.ResidualCm*=8;
    const auto Bounded=FitPetalSupportPlane(TooSteep);assert(Bounded.Valid&&!Bounded.UseTilt);
    auto Line=sloping;for(auto& P:Line)P.Ycm=0;
    assert(!FitPetalSupportPlane(Line).UseTilt);
}
