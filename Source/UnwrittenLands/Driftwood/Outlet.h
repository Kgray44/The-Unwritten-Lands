#pragma once
#include "Hydrostatics.h"

// Single landing, looking down the last stretch of the fitted channel.
// A bend, shoal or dry bank can rule out the site. Never estimate a
// navigable course just from the existence of a stream.
namespace Driftwood::Outlet
{
struct Station
{
    V axis{},current{};
    int wet=0,flow=0;
    bool sample(const Water& water,const V* transport)
    {
        if (!water.wet || water.surface-water.bed<.14) return false;
        ++wet;
        if (transport)
        {
            current=current+*transport;
            ++flow;
        }
        return true;
    }
    bool usable() const
    {
        return wet==Contacts && flow==wet && current.dot(axis)>.08*wet;
    }
};
struct Run
{
    V axis{};
    double seconds=0.,observed=0.,transport=0.,particle=0.;
    int steps=0;
    void record(double dt,V average,V combined,int measured)
    {
        if (!(dt>0. && dt<=.25)) return;
        ++steps;
        seconds+=dt;
        particle+=combined.dot(axis)*dt;
        if (measured==Contacts)
        {
            observed+=dt;
            transport+=average.dot(axis)*dt;
        }
    }
    bool pass(V separation) const
    {
        return seconds>=7. && observed>=.90*seconds && transport>=.35 &&
            separation.dot(axis)>.20 && steps>=42;
    }
};
}
