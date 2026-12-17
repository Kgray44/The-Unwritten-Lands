#include "../Source/UnwrittenLands/CoastFooting.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Coast;

int main()
{
    const Field field{1166u,512.,84.};
    const FootSurface sand{1.,0.,0.,0.},soil{0.,0.,0.,1.},grass{0.,0.,1.,0.};
    const auto stone=FootSurfaceAt(field,5,0.,0.,3.,0.,true);
    assert(stone.Rock==1. && FootSurfaceAt(field,5,0.,0.,3.,2.).Rock==1.);
    assert(FootSurfaceAt(field,1,42.,0.,.12,0.).Sand==1.);
    for (int version=1;version<=LatestRecipe;++version)
    for (int x=-110;x<=110;x+=5)
    {
        const auto s=FootSurfaceAt(field,version,x,27.,.13*x,.18);
        assert(std::abs(s.Sand+s.Rock+s.Soil+s.Grass-1.)<1.e-9);
        assert(s.Sand>=0. && s.Rock>=0. && s.Soil>=0. && s.Grass>=0.);
    }

    BootState left,right;
    const auto water=PlantFoot(left,soil,0.,0.,0.,4.,410.,0.);
    assert(left.Wetness==1. && water.Droplets==0. && water.Imprint==0. && water.Dust==0.);
    const auto wet=PlantFoot(left,stone,.6,0.,0.,0.,410.,0.);
    const auto dry=PlantFoot(right,stone,.6,0.,0.,0.,410.,0.);
    assert(wet.Imprint>0. && wet.Duration>0. && wet.Droplets>0. && wet.Dust==0.);
    assert(dry.Imprint==0. && dry.Duration==0. && dry.Droplets==0. && right.Wetness==0.);
    const double retained=left.Wetness;
    assert(PlantFoot(left,stone,.6,0.,0.,0.,410.,0.).Imprint==0. && left.Wetness==retained);
    const auto next=PlantFoot(left,stone,1.2,0.,0.,0.,410.,0.);
    assert(next.Imprint<wet.Imprint && next.Droplets<wet.Droplets && left.Wetness<retained);
    assert(PlantFoot(left,stone,121.,0.,0.,0.,410.,0.).Imprint==0.);

    auto step=[](FootSurface surface,double moisture,double rain,double fall=0.)
    {
        BootState boot;
        return PlantFoot(boot,surface,1.,moisture,rain,0.,325.,fall);
    };
    const auto loose=step(sand,0.,0.),damp=step(sand,.86,0.),storm=step(sand,.86,1.);
    assert(loose.Dust>0. && damp.Dust==0. && damp.Imprint>loose.Imprint);
    assert(damp.Duration>storm.Duration && storm.Droplets>0.);
    assert(step(grass,0.,0.).Bend>.5 && step(stone,0.,0.).Bend==0.);
    assert(step(soil,0.,0.,710.).Dust>step(soil,0.,0.).Dust);
    const auto nan=std::numeric_limits<double>::quiet_NaN();
    assert(PlantFoot(right,soil,2.,nan,0.,0.,310.,0.).Dust==0. && right.LastTime==.6);
    std::puts("Footing PASS");
}
