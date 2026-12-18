#include "../../Source/UnwrittenLands/Wildlife/WildQuadrupeds.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace Wilds;
    int steps=0;
    for (auto type:{Rabbit,Squirrel,Raccoon,Deer,Horse})
    {
        const auto& def=Catalogue[type];
        const auto frame=Skeleton(type);
        Support trail{true,true,4.,0.};
        std::array<Support,4> feet;
        for (int i=0;i<4;++i)
        {
            feet[i]=trail;
            feet[i].Ground+=.5*def.Length*(frame.StanceLength*(i<2?.18:-.18)+frame.Track*(i%2?.09:-.09));
        }
        Body a{Member(123,type)},b=a;
        Surroundings inputs;
        inputs.Range=def.AlertRadius*.8;
        inputs.LineOfSight=false;
        assert(Advance(a,type,inputs,.05,feet,trail) && a.Mode!=State::Flee);
        inputs.Noise=1.;
        assert(Advance(a,type,inputs,.05,feet,trail) && a.Mode==State::Flee);
        inputs.Noise=0.;
        assert(a.Speed<=frame.Acceleration*.1);
        assert(std::abs(std::tan(a.Pitch)-.18)<1.e-10 && std::abs(std::tan(a.Roll)+.09)<1.e-10);
        b=a;
        for (int i=0;i<200;++i)
        {
            assert(Advance(a,type,inputs,.05,feet,trail));
            assert(a.Speed>=0. && a.Speed<=def.Cruise);
            for (int k=0;k<4;++k) assert(a.Feet[k]>=feet[k].Ground);
            ++steps;
        }
        // Replay an unchanged section after absence, retaining the alert
        // clock and integrated stride, not just a new random animation.
        for (int i=0;i<200;++i) assert(Advance(b,type,inputs,.05,feet,trail));
        assert(a.Mode!=State::Flee && a.Distance==b.Distance && a.Phase==b.Phase && a.Feet==b.Feet);
        const auto distance=a.Distance;
        auto ledge=trail;
        ledge.Ground-=2.;
        assert(Advance(a,type,inputs,.05,feet,ledge));
        assert(a.Speed==0. && a.Mode==State::Watch && a.Distance==distance);
        ledge=trail;
        ledge.Clear=false;
        assert(Advance(a,type,inputs,.05,feet,ledge) && a.Distance==distance);
        inputs.LineOfSight=true;
        inputs.Trunk=true;
        assert(Advance(a,type,inputs,.05,feet,trail));
        assert(a.Mode==(type==Squirrel?State::Climb:State::Flee));
        for (auto& p:feet) p.WaterDepth=2.;
        assert(Advance(a,type,inputs,.05,feet,trail));
        assert(a.Mode==State::Swim && a.Height>5. && a.Height<6.);
        const auto time=a.Seconds;
        inputs.Wind=std::numeric_limits<double>::quiet_NaN();
        assert(!Advance(a,type,inputs,.05,feet,trail) && a.Seconds==time);
        inputs.Wind=1.;
        feet[2].Ground=std::numeric_limits<double>::quiet_NaN();
        assert(!Advance(a,type,inputs,.05,feet,trail) && a.Seconds==time);
    }
    std::printf("PASS five species, %d uneven-support steps plus replay, approach, sound, ledge, obstruction and swim\n",steps);
}
