#include "../../Source/UnwrittenLands/Wildlife/WildWindfall.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace Wilds;
    const auto Key=4065573845u;
    assert(Notice(Squirrel,{3.34*3.34,0.,0.,.5},false)==Cue::Sight);
    assert(Notice(Squirrel,{3.34*3.34,0.,2.,0.},false)==Cue::Footfall);
    assert(Notice(Squirrel,{3.34*3.34,0.,0.,8.},true)==Cue::None);
    assert(Notice(Squirrel,{1.,0.,0.,8.},true)==Cue::Sight);
    assert(!Perceived(Cue::Sight,true) && Perceived(Cue::Footfall,true));
    constexpr double Bad=std::numeric_limits<double>::quiet_NaN();
    Windfall::Decision Unseen;
    assert(!Unseen.MayLeave(0.,true) && !Unseen.Listen(Key,Bad,true));
    assert(Unseen.Listen(Key,0.,false) && Unseen.MayLeave(.119,true));
    assert(!Unseen.MayLeave(.12,true) && !Unseen.MayLeave(Bad,true) && !Unseen.MayLeave(0.,false));
    int checks=0;
    for (int hz:{24,30,60,120})
    for (int alarm=0;alarm<120;++alarm)
    {
        const double cleared=20.+alarm/double(hz);
        Windfall::Decision Trial;
        assert(Trial.Listen(Key,cleared-1.,true) && !Trial.MayLeave(0.,true));
        assert(Trial.Listen(Key,cleared,false) && Trial.Wary());
        const auto first=Trial.QuietUntil;
        assert(first>=cleared+5. && first<=cleared+6.6);
        assert(!Trial.Listen(Key,cleared-2.,false) && Trial.QuietUntil==first);
        assert(Trial.Listen(Key,first-.5/hz,true) && !Trial.MayLeave(0.,true));
        assert(Trial.Listen(Key,first+.5/hz,false) && !Trial.MayLeave(0.,true));
        const auto second=Trial.QuietUntil;
        assert(second>first+5.);
        assert(Trial.Listen(Key,second-1./hz,false) && !Trial.MayLeave(0.,true));
        assert(Trial.Listen(Key,second,false) && Trial.MayLeave(0.,true));
        assert(!Trial.MayLeave(.2,true) && !Trial.MayLeave(0.,false));
        ++checks;
    }
    std::printf("PASS %d interrupted watches, hearing, line of sight, rain and clearance\n",checks);
}
