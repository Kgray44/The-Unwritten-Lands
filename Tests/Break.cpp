#include "../Source/UnwrittenLands/CoastBreak.h"
#include "../Source/UnwrittenLands/CoastSwash.h"
#include <cassert>
#include <cstdio>

using namespace Coast;

int main()
{
    const Plume river{119.,-16.,1.,0.,.23207};
    const auto out=river.WithRunoff(.85);
    const double x=out.X+3.,y=out.Y+1.9;
    assert(BreakLift(out,x,y,.3,.2,.6)>.8);
    assert(BreakLift(out,x,out.Y,.3,.2,.6)==0.);
    assert(BreakLift(out,x,out.Y+7.,.3,.2,.6)==0.);
    assert(BreakLift(out,x,y,.3,.2,-.6)==0.);
    assert(BreakLift(out,x,y,.3,-.1,.6)==0.);
    assert(BreakLift(out,x,y,1.9,.2,.6)==0.);
    assert(BreakLift(out,x,y,.02,.2,.6)==0.);
    assert(BreakLift({},x,y,.3,.2,.6)==0.);
    int left=0,right=0,receding=0;
    for (int k=0;k<1800;++k)
    for (double side : {-1.,1.})
    {
        const double t=k/60.,lateral=out.Y+side*1.9;
        const auto water=ShorePoint(x,lateral,t,.32,1.88,.65,true,1.,0.,out);
        if (!water.Wet) continue;
        const double gain=BreakLift(out,x,lateral,.32,water.Height,water.VZ);
        assert(gain>=0. && gain<=1.);
        if (water.VZ<=0.) {assert(gain==0.); ++receding;}
        if (gain>.07) ++(side>0. ? right : left);
    }
    assert(left>0 && right>0 && receding>0);
    printf("Break eligible left=%d right=%d receding rejected=%d\n",left,right,receding);
}
