#pragma once
#include "WildAwareness.h"
#include "WildBark.h"

namespace Wilds::Windfall
{
// An animal can wait at either support. A disturbance during flight
// changes the next departure, never the velocity of a committed jump.
struct Decision
{
    double QuietUntil=-1.,Last=-1.;
    bool Alarm=false;

    bool Listen(uint32_t Key,double Now,bool PerceivedNow)
    {
        if (!std::isfinite(Now) || Now<0. || Now<Last) return false;
        Last=Now;
        if (Alarm && !PerceivedNow) QuietUntil=Bark::WatchUntil(Key,Now);
        Alarm=PerceivedNow;
        return true;
    }

    bool Wary() const {return Alarm || Last<QuietUntil;}
    bool MayLeave(double Rain,bool Open) const
    {
        return Last>=0. && !Wary() && Rain>=0. && Rain<.12 && Open;
    }
};
}
