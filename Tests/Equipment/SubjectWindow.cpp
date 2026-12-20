// Standalone C++20. No engine or camera actor needed.
#include "FieldSubject.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Requires assertions
#endif

int main()
{
    using namespace FieldKit;
    SubjectWindow window;
    assert(!window.SamePresentation(0));
    window.Seen(1.,4);
    assert(!window.Obscured(.99));
    assert(window.Obscured(1.06) && window.Waiting);
    assert(window.SamePresentation(4) && !window.SamePresentation(0) && !window.SamePresentation(5));
    assert(window.Obscured(1.15) && window.Obscured(1.23));
    assert(!window.CanResume(window.Retry(1.23)));
    assert(!window.CanResume(1.05));
    window.Seen(2.,5);
    assert(!window.Waiting && !window.SamePresentation(4));
    assert(!window.Obscured(2.19));
    int cases=0;
    for (double width:{800.,1014.,1280.,1600.,2048.,2560.})
    for (double aspect:{1.,4./3.,1.6,16./9.,21./9.})
    for (double mm:{24.,50.,120.,200.})
    for (double cm:{50.,500.,5000.,24000.})
    for (double sx:{-1.,1.}) for (double sy:{-1.,1.})
    {
        const double scale=cm*36./mm;
        const auto project=[&](double right,double up,bool following)
        {
            return SubjectRay::Project(cm,scale*right,scale*up,7.,mm,aspect,following);
        };
        auto pt=project(sx/6.,sy/(6.*aspect),true);
        assert(pt.Depth==cm && pt.Eligible(true,30.));
        assert(std::abs(width*pt.U-width*sx/6.)<1.e-8);
        assert(std::abs(width*pt.V+width*sy/(6.*aspect))<1.e-8);
        assert(!project(sx/6.,sy/(6.*aspect),false).Depth);
        assert(!project(0.,sy*.211/aspect,true).Depth);
        assert(!project(sx*.211,0.,true).Depth);
        assert(project(0.,0.,false).Eligible(false,cm+1.));
        assert(!project(0.,0.,false).Eligible(false,cm-1.));
        ++cases;
    }
    std::printf("PASS subject hold, replacement and %d framing cases\n",cases);
}
