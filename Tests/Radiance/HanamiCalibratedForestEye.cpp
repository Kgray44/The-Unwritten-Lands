#include "../../Source/UnwrittenLands/Radiance/ForestEye.h"
#include <cassert>
using namespace Radiance::ForestEye;
static void hold(FResponse& r,const FInput& i,int frames){for(int n=0;n<frames;++n){r.Tick(i,1.f/60.f);assert(r.Base<=3.001f&&r.Deep<=1.001f&&r.Total()<=4.001f);}}
int main(){
    constexpr float ratio=120000.f/8.f;
    FInput open;open.Cover=open.Ahead=open.Day=1;open.Current=true;open.Elevation=.4067f;
    // Actual prior raw percentiles exceed the useful dark range even at the
    // legacy 64 histogram ceiling: use as lower bound, not invented raw mean.
    open.Light=54.5882034f/ratio;open.Centre=61.1960907f/ratio;open.Ground=61.2010269f/ratio;
    FResponse r;hold(r,open,1200);assert(r.Total()==0);
    // Synthetic enclosed/severe dark case, not a native observation.
    FInput deep;deep.Current=true;deep.Cover=deep.Ahead=deep.Day=deep.Dark=1.f;deep.Elevation=.4067f;
    deep.Light=15.f/ratio;deep.Centre=deep.Ground=.15f/ratio;
    hold(r,deep,180);assert(r.Base>2.f&&r.Deep==0.f);
    hold(r,deep,900);assert(r.Base>2.99f&&r.Deep>.9f);
    auto edge=deep;edge.Sunward=1.f;hold(r,edge,90);assert(r.Total()<.02f);
    hold(r,deep,900);edge=deep;edge.Current=false;edge.Light=0.f;hold(r,edge,1);assert(r.Total()==0.f);
    hold(r,deep,900);edge=deep;edge.Cover=0.f;edge.Ahead=0.f;hold(r,edge,180);assert(r.Total()<.01f);
    return 0;
}
