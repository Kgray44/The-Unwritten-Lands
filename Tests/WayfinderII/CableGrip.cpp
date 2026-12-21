#include "../../Source/UnwrittenLands/UI/WayfinderII/CableGrip.h"
#include <cassert>
#include <initializer_list>
#include "../../Source/UnwrittenLands/UI/WayfinderII/CablePointer.h"

constexpr bool Clicks()
{
    WayfinderII::CablePointer P;
    if (P.Press(false) || P.Release() || !P.Press(true) || !P.Release()) return false;
    auto Tap=P.Read();
    if (!Tap.Start || !Tap.End || Tap.Down || Tap.Conflict || P.Read().End) return false;
    if (!P.Press(true) || !P.Read().Start || !P.Read().Down || P.Read().Start) return false;
    P.Cancel();
    if (!P.Release() || P.Read().End || P.Read().Down) return false;
    for (bool Early:{false,true})
    {
        if (!P.Press(true) || !P.Release() || !P.Press(true)) return false;
        if (Early && !P.Release()) return false;
        const auto Single=P.Read();
        if (!Single.Start || !Single.End || Single.Down || Single.Conflict) return false;
        if (!Early && !P.Release()) return false;
        const auto Empty=P.Read();
        if (Empty.Start || Empty.End || Empty.Down || Empty.Conflict || P.Captured) return false;
    }
    if (!P.Press(true) || !P.Press(true) || !P.Read().Conflict) return false;
    P.Cancel();
    return P.Release() && !P.Read().End && !P.Captured;
}
static_assert(Clicks());
int main()
{
    WayfinderII::CableGrip Hold;
    assert(!Hold.Begin(7,1,2,3,false,true) && !Hold.Begin(7,1,2,3,true,false));
    assert(!Hold.Begin(7,0,2,3,true,true) && !Hold.Begin(7,1,2,0,true,true));
    assert(Hold.Begin(7,1,2,3,true,true) && Hold.Matches(1,2,3));
    assert(!Hold.Matches(2,2,3) && !Hold.Matches(1,3,3) && !Hold.Matches(1,2,4));
    assert(Hold.Step(7,7,true) && !Hold.Step(7,7,true));
    assert(Hold.Begin(8,4,2,3,true,true) && !Hold.Begin(8,4,2,5,true,true));
    assert(!Hold.Step(8,8,false) && Hold.Step(9,8,false) && Hold.Step(10,9,false));
    assert(Hold.Step(10,10,true) && !Hold.Live());
    assert(Hold.Begin(15,4,2,3,true,true));
    assert(!Hold.Step(14,14,true) && !Hold.Step(16,14,false) && !Hold.Step(17,17,true));
    Hold={};
    assert(!Hold.Step(16,16,true));
}
