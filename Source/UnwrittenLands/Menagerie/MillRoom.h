#pragma once

#include "Residents.h"
#include "Homestead/HomePhysics.h"
#include "Wildlife/RabbitFlight.h"
#include "Wildlife/WildAwareness.h"
#include "Wildlife/WildQuadrupeds.h"

namespace Menagerie
{
using Wilds::Hare::XY;
using Box=HomePhysics::FBox2;
inline XY operator+(XY A,XY B) { return {A.X+B.X,A.Y+B.Y}; }
inline XY operator-(XY A,XY B) { return {A.X-B.X,A.Y-B.Y}; }
inline double Length(XY V) { return std::sqrt(V.Size2()); }
inline bool Local(XY V) { return std::isfinite(V.Size2()) && V.Size2()<1.e8; }

// All feet and local anchors in metres on the same support. Box dimensions
// are Homestead centimetres. Reserve the entire exit and stand-up lanes.
struct Room
{
    Key Revision{};
    Box Exit{};
    std::span<const Box> Occupied; // furniture, fire, inaccessible floor, other reservations
    std::array<std::array<XY,3>,2> Spots{}; // door side, hearth, fallback
    bool Sheltered{},Disturbed{};
};

struct Visitor
{
    XY Feet{};
    double Speed{},StillFor{};
    unsigned SeenBy{}; // bit per resident, after Wilds sight/height checks
    Guid Player{};
    Key Visit{};
    bool Interested{}; // opt out still leaves a physical obstruction
    Word Target{};
    Guid Ticket{};     // current host-validated Touchstone offer, never a held button
    bool Begin{},ReachClear{};
};

inline bool Valid(const Box& B)
{
    return std::isfinite(B.X+B.Y+B.HalfX+B.HalfY) && B.HalfX>0. && B.HalfY>0. &&
           std::abs(B.Cos*B.Cos+B.Sin*B.Sin-1.)<.0001;
}
inline bool Valid(const Room& R,std::span<const Visitor> People)
{
    if (!R.Revision || !Valid(R.Exit) || R.Occupied.size()>32 || People.size()>4) return false;
    for (const auto& B : R.Occupied) if (!Valid(B)) return false;
    for (const auto& Row : R.Spots) for (XY Spot : Row) if (!Local(Spot)) return false;
    for (std::size_t I=0; I<People.size(); ++I)
    {
        const auto& P=People[I];
        if (!Local(P.Feet) || !std::isfinite(P.Speed+P.StillFor) || P.Speed<0. || P.StillFor<0.)
            return false;
        if (P.Player!=Guid{})
            for (std::size_t J=0; J<I; ++J) if (People[J].Player==P.Player) return false;
    }
    return true;
}

constexpr double Radius=.46; // proxy turning envelope, replace with rig measurement
inline bool Fits(const Room& R,XY A,XY B)
{
    const XY Delta=B-A, Axis=Delta.Size2()>1.e-10 ? Delta.Unit() : XY{1,0};
    const XY Mid=(A+B).Scale(.5);
    // Expand in each obstacle's local axes, then intersect the whole
    // centreline. The same footprint must pass at rest and on a turn.
    const Box Sweep{Mid.X*100,Mid.Y*100,50*Length(Delta),0.,Axis.X,Axis.Y};
    const auto Hits=[&](Box B)
    {
        B.HalfX+=100.*Radius+.2;
        B.HalfY+=100.*Radius+.2;
        return HomePhysics::Intersect(Sweep,B);
    };
    if (Hits(R.Exit)) return false;
    for (const auto& Obstacle : R.Occupied) if (Hits(Obstacle)) return false;
    return true;
}
inline double Separation2(XY A,XY B,XY Point)
{
    const auto V=B-A;
    const double T=V.Size2()>1.e-10 ? std::clamp((Point-A).Dot(V)/V.Size2(),0.,1.) : 0.;
    return (Point-(A+V.Scale(T))).Size2();
}

template<class Probe>
struct Lane
{
    const Room& R;
    std::span<const Visitor> People;
    const XY* Other;
    Probe& Support;
    int& Queries;

    bool Clear(XY A,XY B,bool Yield=false) const
    {
        if (!Local(B) || !Fits(R,A,B) ||
            (Other && Separation2(A,B,*Other)<4.*Radius*Radius)) return false;
        for (const auto& P : People)
        {
            constexpr double Min=.83;
            // When a visitor steps inside the gap allow only outward motion.
            if (Yield && (P.Feet-A).Dot(B-A)<=1.e-7) continue;
            if (Separation2(A,B,P.Feet)<Min*Min) return false;
        }
        return Supported(A,B);
    }

    bool Supported(XY A,XY B) const
    {
        ++Queries;
        // Wilds must validate the full supported corridor against this edit,
        // including the stopping footprint. Unknown ground is never clear.
        const Wilds::Support S=Support(A,B,Radius,R.Revision);
        return S.Valid && S.Clear && std::isfinite(S.Ground) && S.WaterDepth==0.;
    }
};

template<class Path>
Place FindBed(const Room& R,int Slot,Place Favorite,const XY* From,const Path& PathTo,XY& Goal)
{
    const Place Preferred=Favorite!=Place::None ? Favorite : (From ? Place::Hearth : Place::DoorSide);
    for (Place P : {Preferred,Place::Quiet,Place::DoorSide,Place::Hearth})
    {
        if (P==Place::Hearth && (!R.Sheltered || R.Disturbed)) continue;
        const XY Spot=R.Spots[Slot][int(P)-1];
        if (PathTo.Clear(From ? *From : Spot,Spot)) { Goal=Spot; return P; }
    }
    return Place::None;
}
}
