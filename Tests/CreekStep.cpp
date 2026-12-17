#include "../Source/UnwrittenLands/CoastStep.h"
#include <cassert>
#include <cstdio>

int main()
{
    using Coast::CreekStep;
    for (double lift : {15.,45.,95.,160.,250.,416.})
    {
        const double t=Coast::Reentry(lift);
        const double z=3.+(lift+980./1.45)*(1.-std::exp(-1.45*t))/1.45-980.*t/1.45;
        assert(t>0. && t<1. && std::abs(z)<.01);
    }
    assert(Coast::WaterStrike(0.,0.,500.,0.,0.,0.).Count==0);
    assert(Coast::WaterStrike(0.,0.,500.,0.,0.,20.).Count>40);
    assert(Coast::WaterStrike(780.,0.,600.,-90.,0.,20.).Count==52);
    for (double speed : {31.,142.5,430.,600.,880.})
    for (double flow : {0.,35.,110.,180.,243.})
    {
        int previous=0;
        for (double depth : {-1.,0.,.05,1.,3.,6.,10.,15.,18.,30.,60.})
        {
            auto with=CreekStep(speed,0.,flow,0.,depth);
            auto against=CreekStep(-speed,0.,flow,0.,depth);
            auto across=CreekStep(0.,speed,flow,0.,depth);
            auto turn=CreekStep(0.,speed,0.,flow,depth);
            assert(with.Count>=previous && with.Count<=across.Count && across.Count<=against.Count);
            assert(with.Gain<=across.Gain && across.Gain<=against.Gain);
            assert(with.Count==turn.Count && with.CarryX==turn.CarryY && with.CarryY==0.);
            assert(against.Count<=52 && with.CarryX>=0. && with.CarryX<=135.0001);
            if (depth<=0.) assert(against.Count==0);
            previous=with.Count;
        }
    }
    auto wet=CreekStep(430.,0.,0.,0.,26.);
    assert(wet.Count==32 && std::abs(wet.Gain-.86)<.0001);
    const auto back=CreekStep(430.,0.,-100.,0.,26.);
    const auto down=CreekStep(430.,0.,100.,0.,26.);
    assert(back.Count>wet.Count && wet.Count>down.Count && back.CarryX<0. && down.CarryX>0.);
    const auto first=CreekStep(142.5,0.,0.,0.,26.);
    assert(CreekStep(142.5,0.,85.,0.,26.).Count<first.Count);
    assert(CreekStep(142.5,0.,-85.,0.,26.).Count>first.Count);
    std::printf("PASS step current down=%d still=%d upstream=%d\n",down.Count,wet.Count,back.Count);
}
