#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerSeat.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace ExplorerSeat;
    int count=0;
    for (int hz:{24,30,60,90,120,240})
    for (bool still:{false,true})
    for (double released:{.18,.83,1.72,4.3,11.71})
    {
        const double start=136., end=start+Duration, at=start+released;
        const double first=Phase(released,Duration-released);
        double old=first;
        for(int frame=0;frame<=hz;++frame)
        {
            const double elapsed=double(frame)/hz;
            const double p=ReturnPhase(start,end,at,at+elapsed,still);
            assert(p>=0. && p<=old+1.e-10);
            if (frame==0) assert(std::abs(p-first)<1.e-10);
            if (elapsed>(still ? Stop : .28)) assert(p==0.);
            const double draw=Form(p,0.).Drop;
            const double expected=first*std::max(0.,1.-elapsed/(still ? Stop : .28));
            assert(std::abs(p-expected)<1.e-9);
            assert(std::abs(draw-Form(expected,0.).Drop)<1.e-9);
            ++count;
            old=p;
        }
    }
    const double bad=std::numeric_limits<double>::quiet_NaN();
    for (double at:{bad,-1.,12.,13.}) assert(ReturnPhase(0.,12.,at,at,true)==0.);
    assert(ReturnPhase(0.,12.,3.,2.8,true)==0.);
    assert(ReturnPhase(0.,12.,3.,bad,true)==0.);
    assert(ReturnPhase(0.,12.,3.,2.95,true)==1.);
    // Simulate a release that reaches the client after up to eight
    // missed evaluations. The authority timestamp is shared on arrival.
    for (int delay=0;delay<=8;++delay)
    for (int frame=258+delay;frame<=315;++frame)
    {
        const double mark=258./60., now=frame/60.;
        const double fromAuthority=ReturnPhase(0.,12.,mark,now,true);
        const double expected=std::max(0.,1.-(frame-258)/28.8);
        assert(std::abs(fromAuthority-expected)<1.e-10);
        ++count;
    }
    // Re-entry recorded at 60 Hz with an estimated clock lagging
    // authority by 1.492 frames. Check receipt on this tick or the next.
    for (int delay:{0,1})
    for (int f=277;f<=285;++f)
    {
        const double at=258./60.,now=f/60.;
        const double estimate=now-1.492/60.;
        const double shown=PresentationTime(at,estimate,31.+(258+delay)/60.,31.+now);
        const auto Drop=[at](double x){return Form(ReturnPhase(0.,12.,at,x,true),0.).Drop;};
        const double gap=std::abs(Drop(shown)-Drop(now));
        assert(gap<.07 && gap*80.31<5.5);
        if (f==277)
        {
            assert(Drop(shown)>.10 && Drop(shown)<.35);
            assert(std::abs(Drop(estimate)-Drop(now))>.07);
        }
        ++count;
    }
    assert(PresentationTime(3.,3.32,2.,2.1)==3.32);
    assert(PresentationTime(3.,2.99,-1.,20.)==2.99);
    assert(PresentationTime(3.,2.99,2.,1.)==2.99);
    assert(PresentationTime(3.,2.7,2.,2.3)==2.7);
    std::printf("PASS %d pose samples\n",count);
}
#endif
