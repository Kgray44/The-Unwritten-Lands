#pragma once
#include <cmath>

namespace Driftwood
{
// The authority can accept one seated exit immediately after a stroke,
// even if both requests arrive in one frame. Transitions restart the
// ordinary cooldown, including on a rejected landing.
struct OrderWindow
{
    bool afterPull=false;
    double next=0.;
    bool admit(double now,bool pull,bool seatedExit)
    {
        if (!std::isfinite(now) || (now<next && !(afterPull && seatedExit))) return false;
        next=now+.075;
        afterPull=pull;
        return true;
    }
};

// One local intention in the final part of recovery. No clock advance,
// held-button repeats, force decisions or server-side deferred input.
template<class Key>
struct StrokeBuffer
{
    Key pending{};
    bool armed=false;
    double epoch=0.,lastTime=0.,lastReal=0.,until=0.,expiry=0.;

    void cancel() { armed=false; }

    bool offer(Key action,double start,double now,double real,double left)
    {
        cancel();
        if (!std::isfinite(start+now+real+left) || start>now || left<=0. || left>.16) return false;
        pending=action;
        epoch=start;
        lastTime=now;
        lastReal=real;
        until=now+left+.10;
        expiry=real+left+.10;
        armed=true;
        return true;
    }

    bool release(bool same,double start,double now,double real,bool active,Key& action)
    {
        if (!armed) return false;
        if (!same || !std::isfinite(now+real) || start!=epoch || now<lastTime ||
            now>until || real<lastReal || real>expiry || real-lastReal>.13)
        {
            cancel();
            return false;
        }
        lastTime=now;
        lastReal=real;
        if (active) return false;
        action=pending;
        cancel();
        return true;
    }
};
}
