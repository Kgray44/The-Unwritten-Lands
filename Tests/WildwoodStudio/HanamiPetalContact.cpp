#include "../../Source/UnwrittenLands/Verdant/Zephyr/GroundContact.h"
#include <cassert>
#include <limits>
using namespace Verdant::Zephyr::GroundContact;
int main()
{
    const auto Dry=PetalPlan(350.,0.,.05,.0,0.,.8);
    const auto Damp=PetalPlan(350.,0.,.35,.0,0.,.8);
    assert(Dry.Duration>0.&&Dry.Distance>Damp.Distance&&Dry.Height>Damp.Height&&!Dry.Brittle&&!Damp.Brittle);
    assert(Dry.Distance<=22.&&Dry.Height<=5.&&Dry.Duration<=.48);
    assert(PetalPlan(350.,0.,.46,.0,0.,.8).Duration==0.);
    assert(PetalPlan(350.,0.,.05,.46,0.,.8).Duration==0.);
    assert(PetalPlan(350.,0.,.05,.0,.1,.8).Duration==0.);
    assert(PetalPlan(0.,0.,.05,.0,0.,.8).Duration==0.);
    assert(PetalPlan(0.,200.,.05,.0,0.,.8).Duration>0.);
    assert(PetalPlan(350.,0.,std::numeric_limits<double>::quiet_NaN(),0.,0.,.8).Duration==0.);
    assert(PetalPlan(350.,0.,.05,0.,0.,.2).Turn<0.&&Dry.Turn>0.);
    assert(Plan(407,600.,0.,0.,0.,0.,.5).Brittle&&RootedPlan(350.,0.,.05,0.,0.).Distance==0.);
}
