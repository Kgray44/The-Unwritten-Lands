#include "../../Source/UnwrittenLands/UI/WayfinderII/WorldSheet.h"
using Sheet=WayfinderII::WorldSheet;
constexpr bool ReturnAndRetry()
{
    Sheet S;
    const auto First=S.Begin();
    if (!First || S.Begin() || S.Take(First)) return false;
    S.Release(false);
    const auto Second=S.Begin();
    if (First==Second || S.Finish(First,33) || !S.Finish(Second,0) || S.Take(Second)) return false;
    const auto Third=S.Begin();
    if (!S.Finish(Third,88) || S.Finish(Third,44) || S.Take(Second)) return false;
    if (S.Release(false)!=88 || S.Take(Third)) return false;
    const auto Fourth=S.Begin();
    return S.Finish(Fourth,95) && S.Take(Fourth)==95 && !S.Take(Fourth) && !S.Begin();
}
constexpr bool Interrupted()
{
    Sheet S;
    const auto Request=S.Begin();
    return !S.Release(true) && !S.Finish(Request,82) && !S.Take(Request) && !S.Begin();
}
static_assert(ReturnAndRetry() && Interrupted());
static_assert(Sheet::Shape(2048,16384,true,1.,0.));
static_assert(!Sheet::Shape(2048,16383,false,0.,0.));
static_assert(!Sheet::Shape(1024,16384,true,.5,.5));
static_assert(!Sheet::Shape(2048,16384,true,-.1,.5));
static_assert(!Sheet::Shape(2048,16384,true,.5,1.1));
int main() {return 0;}
