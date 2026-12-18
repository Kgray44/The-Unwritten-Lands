// Unreal's Windows unity build can see the legacy empty qualifier.
#define near
#include "../../Source/UnwrittenLands/Wildlife/WildEcology.h"
#undef near
#include <cassert>
#include <cstdio>
#include <set>

int main()
{
    using namespace Wilds;
    for (const auto& d:Catalogue)
        assert(d.Length>0 && d.Group>=1 && d.MassKg>0 && d.Cruise>0 && d.BeatHz>0);
    std::set<uint32_t> ids;
    for (auto seed:{37u,83u,211u})
    for (int version=5;version<=7;++version)
    for (auto animal:{Gull,Thrush,Copper,Lantern,Trout,Rabbit,Squirrel,Raccoon,Deer,Horse})
    for (int j=0;j<Catalogue[animal].Group;++j)
    {
        auto id=Member(Site(seed,version,animal,42,-8),j);
        assert(ids.insert(id).second);
        assert(id==Member(Site(seed,version,animal,42,-8),j));
        assert(id!=Member(Site(seed,version,animal,42,-9),j));
    }
    SiteConditions meadow{.18,.91,.94,.3,.17,.78,.36,.45,0.,false};
    auto barren=meadow;
    barren.Food=0.; barren.Water=0.; barren.Depth=0.; barren.Trees=0.;
    for (auto type:{Copper,Thrush,Lantern,Trout,Rabbit,Deer})
        assert(Fitness(type,meadow)>Fitness(type,barren));
    meadow.Salt=true;
    assert(Fitness(Trout,meadow)==0.);
    assert(Fitness(Gull,meadow)>0.);
    assert(Activity(Copper,9.,0.,3.,.4)>Activity(Copper,9.,.9,11.,.4));
    assert(Activity(Copper,9.,0.,9.,1.)>Activity(Copper,9.,0.,9.,0.));
    assert(Activity(Lantern,-8.,0.,3.,.3)>Activity(Lantern,12.,0.,3.,.3));
    Alarm a,b;
    for (int tick=0;tick<=12000;++tick)
    {
        const double t=tick/120.;
        if (tick==53 || tick==485 || tick==789 || tick==831)
        {
            const auto prev=a.At(t);
            a.Set(t,tick==53 || tick==789);
            b.Set(t,tick==53 || tick==789);
            assert(std::abs(prev-a.At(t))<1.e-9);
        }
        const auto sample=a.At(t);
        assert(sample>=0. && sample<=1.);
        if (tick%269==0) assert(sample==b.At(t));
    }
    assert(a.At(100.)==0.);
    assert(ReturnTurn(1.,0.,0.,false)==1. && ReturnTurn(5.,0.,0.,false)==0.);
    const auto bound=Footfall(Rabbit,.15,.1,.1,1.,1.,0.,false,false);
    assert(bound.Behavior==State::Flee && bound.Pitch>0. && bound.Roll<0.);
    assert(bound.Lift[2]==bound.Lift[3]);
    assert(Footfall(Squirrel,1.,0.,0.,1.,1.,0.,true,false).Behavior==State::Climb);
    assert(Footfall(Raccoon,1.,0.,0.,0.,1.,0.,false,true).Behavior==State::Swim);
    assert(Footfall(Deer,1.,0.,0.,0.,1.,6.,false,false).Behavior==State::Follow);
    assert(Footfall(Horse,1.,0.,0.,0.,1.,0.,false,false,true).Behavior==State::Watch);
    assert(Footfall(Horse,1.,0.,0.,0.,0.,0.,false,false).Speed==0.);
    for (auto animal:{Squirrel,Rabbit,Raccoon,Deer,Horse})
    {
        assert(Footfall(animal,1.,0.,0.,0.,1.,0.,false,false).Behavior==State::Feed);
        assert(Footfall(animal,1.,.5,0.,1.,1.,0.,false,false).Speed <
               Footfall(animal,1.,0.,0.,1.,1.,0.,false,false).Speed);
    }
    std::printf("PASS %zu distinct samples, habitat, weather, interrupted approach, dormant replay, five gaits\n",ids.size());
}
