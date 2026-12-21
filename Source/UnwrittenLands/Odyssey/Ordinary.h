#pragma once
#include "Approach.h"

namespace Odyssey
{
// Core alone constructs a fresh ordinary session and starts its existing
// character. This adapter only offers an initial transform once current
// registration, body, discovery and save policies permit it. Never use
// this to position a pawn on Continue or to recover missing coverage.
struct Admission
{
    Snapshot Draft{};
    Land::Upper::Key Live{};
    bool Fresh{},Standalone{},Ordinary{},Installed{},OccupancyComplete{};
    bool Matches(const Route& r) const
    {
        return Fresh && Standalone && Ordinary && Installed && OccupancyComplete && r.Ready() && Draft==r.Id &&
            Live.Layout==Draft.Source.Layout && Live.Terrain==Draft.Source.Terrain &&
            Live.Surface && Live.Water;
    }
};
// Native caller supplies registered rows, all-source upper bounds,
// and directional pawn + first/third camera sweeps against current edits.
// Evaluate just the requested edge, never scan the route on Tick.
template<class Read,class Bound,class Sweep,class Current>
bool Verify(const Ground& g,const Route& r,int edge,const Admission& admission,
            const Read& read,const Bound& bound,const Sweep& sweep,const Current& current)
{
    const auto live=admission.Live;
    if(!admission.Matches(r) || edge<0 || edge>=int(r.Feet.size())-1 || !live.Matches(g) ||
       r.Id.Source.Layout!=live.Layout || r.Id.Source.Terrain!=live.Terrain) return false;
    const auto now=[&](auto k){return k==live && current(r.Id,k)==true;};
    const Point a=r.Feet[edge],b=r.Feet[edge+1];
    return Path::CheckChord(g,a,b,live,read,bound,now,sweep) &&
           Path::CheckChord(g,b,a,live,read,bound,now,sweep) && now(live);
}

// Directional contact sampling shared by the UE wrapper and its portable
// control. A two metre rise is not a single step. Preserve zero-length
// overlaps and the actual movement step limit at each stance.
template<class Visit>
bool WalkStances(Point from,Point to,const Visit& visit)
{
    const double length=Path::Range(from,to);
    if(!(length<=3.)) return false;
    const int steps=std::max(1,int(std::ceil(length*4.-1.e-9)));
    Point a=from;
    for(int i=1;i<=steps;++i)
    {
        const Point b=i==steps?to:Mix(from,to,double(i)/steps);
        if(visit(a,b)!=true) return false;
        a=b;
    }
    return true;
}

struct Arrival
{
    Point Feet{};
    double FloorM{};
    Land::Upper::Key Live{};
};

template<class Contact,class Sweep,class Current>
std::optional<Arrival> Offer(const Chart& c,const Ground& g,const Route& r,const Admission& a,
                            const Contact& contact,const Sweep& clear,const Current& current)
{
    if(!a.Matches(r) || !r.Id.Valid(g,c) || !a.Live.Matches(g) || c.Start!=r.Feet.front() ||
       current(r.Id,a.Live)!=true) return {};
    const auto f=g.Face(c.Start.X,c.Start.Y);
    if(!f || !Path::CheckChord(g,c.Start,c.Start,a.Live,
        [&](auto k,auto face){return contact.Read(k,face);},
        [&](auto k,auto t){return contact.Bound(k,t);},
        [&](auto k){return k==a.Live && contact.Current(k)==true && current(r.Id,k)==true;},clear) ||
        current(r.Id,a.Live)!=true) return {};
    return Arrival{c.Start,f->Height(c.Start.X,c.Start.Y),a.Live};
}

// Call from the existing local player update after the camera resolves.
// Ask the existing Foam.Draw to keep the sheet alive even when the old
// survey camera is nowhere near the player. Roar.Update still checks a
// real, wet, visible, registered impact and local listener. No second
// emitter, survey flag, marker, camera command or gameplay dependency.
struct Effects {bool Draw{},Listen{};};
inline Effects AtListener(const Snapshot& loaded,const Snapshot& now,bool ordinary,
                          bool local,bool sheetCurrent,double lipDistanceM,double impactDistanceM)
{
    if(!ordinary || !local || !sheetCurrent || !loaded.World || !loaded.Generation ||
       loaded!=now || !std::isfinite(lipDistanceM) || !std::isfinite(impactDistanceM) ||
       lipDistanceM<0. || impactDistanceM<0.) return {};
    const bool hear=impactDistanceM<95.;
    return {lipDistanceM<150. || hear,hear};
}
}
