#include "../../Source/UnwrittenLands/Radiance/LanternExposure.h"
#include <cassert>
#include <cstdio>
using namespace Radiance;
int main()
{
    ForestEye::FInput I;I.Current=true;I.Light=.0001f;I.Cover=I.Ahead=I.Dark=I.Day=1.f;
    ForestEye::FResponse R;R.Base=3.f;R.Deep=1.f;
    for(int cap=1;cap<=4;++cap)assert(LanternExposure::Resolve(I,R,float(cap)).Exposure==float(cap));
    assert(LanternExposure::Resolve(I,R,0).Exposure==0); // original reference
    I.Sunward=1;assert(LanternExposure::Resolve(I,R,4).Exposure==0);
    I.Sunward=0;I.Open=.4f;assert(LanternExposure::Resolve(I,R,4).Exposure==0);
    I.Open=.1f;I.Lit=.2f;I.Dark=.8f;
    const auto Mixed=LanternExposure::Resolve(I,R,4);
    assert(Mixed.Exposure==0 && Mixed.ShadowContrastDelta>0 && Mixed.ShadowContrastDelta<=.08f);
    I.Open=.7f;assert(LanternExposure::Resolve(I,R,4).ShadowContrastDelta==0);
    I.Open=0;I.Current=false;assert(LanternExposure::Resolve(I,R,4).Exposure==0);
    I.Current=true;I.Light=NAN;assert(LanternExposure::Resolve(I,R,4).ShadowContrastDelta==0);
    std::printf("Lantern eye cap, immediate bright protection, measured bounded local shadow detail PASS\n");
}
