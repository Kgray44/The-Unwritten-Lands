#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerChairRise.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using ExplorerChair::FRise;
    int cases=0;
    for (int hz:{24,30,60,90,120,240})
    for (double start:{.15,.5,1.})
    for (double speed:{0.,50.,430.,760.})
    {
        FRise rise;
        rise.Sit(1.,start);
        double peak=0.,last=start;
        for (int i=0;i<hz;++i)
        {
            const double now=1.+double(i)/hz;
            const double pose=rise.Advance(now,i ? speed/hz : 0.,speed,true);
            assert(pose<=last+1.e-10 && pose>=0.);
            if (i==0) assert(std::abs(pose-start)<1.e-10);
            if (double(i)/hz>=FRise::Duration+.00001) assert(pose==0.);
            peak=std::max(peak,(last-pose)*30.);
            last=pose;
        }
        assert(peak<=30.*1.5/(hz*FRise::Duration)+1.e-6);
        if (speed==430. && start==1.) std::printf("%d Hz peak drop change 30.000 -> %.3f cm\n",hz,peak);
        ++cases;
    }
    // ChairB camera samples after the second use was broken by W.
    FRise chair;
    chair.Sit(32.3514,1.);
    const double first=chair.Advance(32.4763,14.,200.,true,.1249);
    const double next=chair.Advance(32.6080,25.,250.,true,.1317);
    assert(first>.5 && first<.8 && next>.05 && next<.2);
    assert(chair.Advance(32.7325,35.,300.,true,.1245)==0.);
    chair.Sit(0.,1.);
    assert(chair.Advance(.1249,14.,200.,true,.0416)==0.);
    chair.Sit(0.,1.);
    assert(chair.Advance(.125,88.,240.,true,.125)==0.);
    chair.Sit(0.,1.);
    assert(chair.Advance(.20,14.,200.,true,.20)==0.);
    std::printf("ChairB camera rise fractions %.3f %.3f 1.000\n",1.-first,1.-next);
    for (int scenario=0;scenario<6;++scenario)
    {
        FRise rise;
        rise.Sit(1.,1.);
        const double fast=std::numeric_limits<double>::infinity();
        const double time=scenario==0 ? .99 : scenario==1 ? 1.3 : scenario==2 ? fast : 1.02;
        assert(rise.Advance(time,scenario==3 ? 100. : 0.,scenario==4 ? fast : 100.,scenario!=5)==0.);
        assert(rise.Advance(1.03,0.,0.,true)==0.);
    }
    std::printf("PASS %d releases, 6 discontinuities\n",cases);
}
#endif
