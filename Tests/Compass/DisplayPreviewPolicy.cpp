#include "../../Source/UnwrittenLands/CompassNative/DisplayPreviewPolicy.h"
#include <cassert>
#include <limits>
using namespace CompassNative::DisplayPreview;
int main(){
    const Observation ready{true,true,true,true,true,true,true,100.,115.};
    assert(CanKeep(ready));auto q=ready;q.Applied=false;assert(Check(q)==Decision::Wait&&!CanKeep(q));
    q.Now=104.;assert(Check(q)==Decision::Revert&&!CanKeep(q));
    q=ready;q.Now=115.;assert(Check(q)==Decision::Revert&&!CanKeep(q));
    q=ready;q.Now=115.001;assert(!CanKeep(q));q=ready;q.Now=99.99;assert(!CanKeep(q));
    q=ready;q.Focused=false;assert(Check(q)==Decision::Revert&&!CanKeep(q));
    q=ready;q.Owner=false;assert(!CanKeep(q));q=ready;q.SameSurface=false;assert(!CanKeep(q));
    q=ready;q.KnownMonitor=false;assert(!CanKeep(q));q=ready;q.SameMonitor=false;assert(!CanKeep(q));
    q=ready;q.Active=false;assert(!CanKeep(q));q=ready;q.Now=std::numeric_limits<double>::quiet_NaN();assert(!CanKeep(q));
    q=ready;q.Deadline=std::numeric_limits<double>::infinity();assert(!CanKeep(q));
    q=ready;q.Now=114.999;assert(CanKeep(q));
}
