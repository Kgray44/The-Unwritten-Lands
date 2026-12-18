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
    std::printf("PASS %d pose samples\n",count);
}
#endif
