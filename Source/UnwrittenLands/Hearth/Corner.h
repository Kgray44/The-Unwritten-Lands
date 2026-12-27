#pragma once

#include "../Homestead/HomeIntent.h"
#include "../Homestead/HomePhysics.h"

namespace Hearth
{
using Box = HomePhysics::FBox2;
struct Point
{
    double X{}, Y{};
    bool operator==(const Point&) const = default;
};
inline bool Valid(Point P) { return std::isfinite(P.X) && std::isfinite(P.Y); }
inline bool Valid(Box B)
{
    return Valid(Point{B.X,B.Y}) && B.HalfX > 0 && B.HalfY > 0 &&
        std::isfinite(B.HalfX+B.HalfY) && std::abs(B.Cos*B.Cos+B.Sin*B.Sin-1.) < 1.e-6;
}
inline Point Offset(Box B,double X,double Y)
{
    return {B.X+X*B.Cos-Y*B.Sin,B.Y+X*B.Sin+Y*B.Cos};
}
inline Point Local(Box B,Point P)
{
    return {(P.X-B.X)*B.Cos+(P.Y-B.Y)*B.Sin,(P.Y-B.Y)*B.Cos-(P.X-B.X)*B.Sin};
}
inline double Distance(Point A,Point B) { return std::hypot(A.X-B.X,A.Y-B.Y); }

// Test the whole segment against an expanded oriented footprint. Corners
// deliberately err on the side of keeping more space for the capsule.
inline bool Crosses(Box B,Point From,Point To,double Radius)
{
    const Point A=Local(B,From), Z=Local(B,To);
    double Enter=0., Leave=1.;
    auto Clip=[&](double Start,double End,double Half)
    {
        Half+=Radius;
        if (Start==End) return std::abs(Start)<=Half;
        double Low=(-Half-Start)/(End-Start), High=(Half-Start)/(End-Start);
        if (Low>High) std::swap(Low,High);
        Enter=std::max(Enter,Low);
        Leave=std::min(Leave,High);
        return Enter<=Leave;
    };
    return Clip(A.X,Z.X,B.HalfX) && Clip(A.Y,Z.Y,B.HalfY);
}

enum class Obstacle { None, Changed, Occupied, Door, Seat, Table, Exit };
inline const char* Guidance(Obstacle Why)
{
    switch (Why)
    {
    case Obstacle::None: return "Place here";
    case Obstacle::Occupied: return "Wait for the seat to clear";
    case Obstacle::Door: return "Leave the doorway clear";
    case Obstacle::Seat: return "Leave room to stand";
    case Obstacle::Table: return "Bring the table within reach";
    case Obstacle::Exit: return "Keep a path to the door";
    default: return "Check the room again";
    }
}

struct Corner
{
    // Island-local centimetres on one level. +X points out of the door.
    Box Door{}, Table{}, Fire{};
    std::array<Box,2> Chairs{};
    // Use the real standing position for an existing claim, even during
    // approach. Never silently substitute another exit for an occupant.
    struct Claim { bool Held{}; Point Stand{}; };
    std::array<Claim,2> Claims{};
    double Radius{}, HandReach{};
    bool DoorOpen{};
};
struct Access
{
    Obstacle Why=Obstacle::Changed;
    std::array<Point,2> Stand{}, Place{};
    bool Ready() const { return Why==Obstacle::None; }
};

// Call after Homestead support/overlap validation, including at contact.
// Walk checks floor, slopes, overhead and actual sweeps against the rest
// of the proposed scene. Hand checks seated reach to the tabletop edge.
// Try a direct passage, doglegs and the outer lanes. Reject uncertain edits and leave
// the previous layout intact. This is no substitute for Traverse pathing.
template<class Sweep,class Reach>
Access Inspect(const Corner& C,Sweep&& Walk,Reach&& Hand)
{
    if (!Valid(C.Door) || !Valid(C.Table) || !Valid(C.Fire) ||
        !Valid(C.Chairs[0]) || !Valid(C.Chairs[1]) ||
        !(C.Radius>0. && C.Radius<HomePhysics::DoorHalf && C.HandReach>0. &&
          C.HandReach<=HomeIntent::UseCm)) return {};
    const Box Pieces[]={C.Table,C.Fire,C.Chairs[0],C.Chairs[1]};
    for (int I=0;I<4;++I)
    {
        if (HomePhysics::Intersect(Pieces[I],C.Door)) return {Obstacle::Door};
        for (int J=0;J<I;++J)
            if (HomePhysics::Intersect(Pieces[I],Pieces[J])) return {Obstacle::Seat};
    }
    auto Passage=[&](Point A,Point B)
    {
        if (!Valid(A) || !Valid(B)) return false;
        for (auto Part:Pieces) if (Crosses(Part,A,B,C.Radius)) return false;
        return Walk(A,B);
    };
    const auto Inside=Offset(C.Door,-80.,0.), Outside=Offset(C.Door,80.,0.);
    if (!C.DoorOpen || !Passage(Inside,Outside)) return {Obstacle::Door};

    Access Result{Obstacle::None};
    for (int I=0;I<2;++I)
    {
        const auto Chair=C.Chairs[I];
        const Point Centre{Chair.X,Chair.Y}, P=Local(C.Table,Centre);
        const Point Edge=Offset(C.Table,std::clamp(P.X,-C.Table.HalfX,C.Table.HalfX),
                                        std::clamp(P.Y,-C.Table.HalfY,C.Table.HalfY));
        if (Distance(Centre,Edge)>C.HandReach || !Hand(I,Edge)) return {Obstacle::Table};
        Result.Place[I]=Edge;
        Result.Stand[I]=C.Claims[I].Held ? C.Claims[I].Stand : Offset(Chair,78.,0.);
        const auto LocalStand=Local(Chair,Result.Stand[I]);
        if (!HomePhysics::AtSeat(LocalStand.X,LocalStand.Y,92.,1.) ||
            !Passage(Result.Stand[I],Result.Stand[I])) return {Obstacle::Seat};
    }
    if (Distance(Result.Stand[0],Result.Stand[1])<=2.*C.Radius) return {Obstacle::Seat};
    for (int I=0;I<2;++I)
    {
        const Point Stand=Result.Stand[I], Other=Result.Stand[1-I];
        // Either person can leave first, even when both places are taken.
        const Box Neighbour{Other.X,Other.Y,C.Radius,C.Radius,1.,0.};
        auto Lane=[&](Point A,Point B)
        {
            return !Crosses(Neighbour,A,B,C.Radius) && Passage(A,B);
        };
        if (Crosses(Neighbour,Inside,Outside,C.Radius)) return {Obstacle::Door};
        if (Lane(Stand,Inside)) continue;
        const auto S=Local(C.Door,Stand);
        if (Lane(Stand,Offset(C.Door,-80.,S.Y)) && Lane(Offset(C.Door,-80.,S.Y),Inside)) continue;
        if (Lane(Stand,Offset(C.Door,S.X,0.)) && Lane(Offset(C.Door,S.X,0.),Inside)) continue;
        // The hearth often sits in the middle of the two sightlines.
        // Follow the near side of its keepout, preserving both stand spots.
        const auto Fire=Local(C.Door,{C.Fire.X,C.Fire.Y});
        // A recessed hearth may sit beside an L-shaped floor. Try the
        // aisle between the two pieces without cutting across missing
        // boards. Every leg must pass both the volume and floor checks.
        const auto Centre=Local(C.Door,{C.Table.X,C.Table.Y});
        const double Near=Centre.X+C.Table.Project(C.Door.Cos,C.Door.Sin);
        const double Far=Fire.X-C.Fire.Project(C.Door.Cos,C.Door.Sin);
        if (Far-Near>2.*C.Radius)
        {
            const double Mid=.5*(Near+Far);
            const auto Entry=Offset(C.Door,Mid,S.Y), Turn=Offset(C.Door,Mid,0.);
            if (Lane(Stand,Entry) && Lane(Entry,Turn) && Lane(Turn,Inside)) continue;
        }
        const double Half=C.Fire.Project(-C.Door.Sin,C.Door.Cos)+C.Radius+5.;
        const double Side=Fire.Y+(S.Y<Fire.Y ? -Half : Half);
        const auto Bend=Offset(C.Door,S.X,Side), End=Offset(C.Door,-80.,Side);
        if (Lane(Stand,Bend) && Lane(Bend,End) && Lane(End,Inside)) continue;
        return {Obstacle::Exit};
    }
    return Result;
}

template<class Sweep,class Reach>
Access Preview(Corner C,unsigned Index,Box Ghost,Sweep&& Walk,Reach&& Hand)
{
    if (Index>=C.Chairs.size()) return {};
    if (C.Claims[Index].Held) return {Obstacle::Occupied};
    C.Chairs[Index]=Ghost;
    return Inspect(C,Walk,Hand);
}

// Optional first placement, never applied over a saved room. Keep the
// table between the chairs, with room for shoulders and an aisle along
// each outer edge. Orient relative to the placed table, not world north.
struct PairPreview
{
    std::array<Box,2> Chairs{};
    std::array<unsigned,2> Turns{};
};
inline bool ByTheFire(Box Table,Box Fire,unsigned TableTurn,double HalfX,double HalfY,PairPreview& Out)
{
    if (!Valid(Table) || !Valid(Fire) || TableTurn>=24 || !(HalfX>0. && HalfY>0.)) return false;
    const auto Flame=Local(Table,{Fire.X,Fire.Y});
    if (std::abs(Flame.X)<=Table.HalfX || std::abs(Flame.Y)>std::abs(Flame.X)) return false;
    const unsigned Facing=(TableTurn+(Flame.X<0. ? 12 : 0))%24;
    const double Sign=Flame.X<0. ? -1. : 1.;
    PairPreview Result;
    for (int I=0;I<2;++I)
    {
        const auto At=Offset(Table,-Sign*(Table.HalfX+HalfX+21.),
                             Sign*(I ? 1. : -1.)*(Table.HalfY+HalfY+8.));
        const unsigned Turn=(Facing+(I ? 1 : 23))%24;
        const double Angle=Turn*std::acos(-1.)/12.;
        Result.Turns[I]=Turn;
        Result.Chairs[I]={At.X,At.Y,HalfX,HalfY,std::cos(Angle),std::sin(Angle)};
        if (!Valid(Result.Chairs[I]) || HomePhysics::Intersect(Table,Result.Chairs[I]) ||
            HomePhysics::Intersect(Fire,Result.Chairs[I])) return false;
    }
    if (HomePhysics::Intersect(Result.Chairs[0],Result.Chairs[1])) return false;
    Out=Result;
    return true;
}

// Decorate the existing Homestead witness for Touchstone. The original
// access failure always wins and a refusal cannot fall through to Use.
// Stand still belongs to the seated player if a different route is blocked.
template<class Target>
Target SeatChoice(Target T,const Access& Room)
{
    if (T.Verb==EHomeVerb::Sit && T.UseBlock==EHomeBlock::None && !Room.Ready())
        T.UseBlock=Room.Why==Obstacle::Occupied ? EHomeBlock::Occupied : EHomeBlock::Unavailable;
    return T;
}

enum class Activity { Sit, Stand, Recline, Read, Serve, Light, DrawCurtain };
struct Support
{
    bool OwnSeat{}, BackRest{}, BodyFits{}, HandFree{}, PlaceInReach{};
    bool Offers(Activity A) const
    {
        switch (A)
        {
        case Activity::Stand: return OwnSeat;
        case Activity::Sit: return !OwnSeat && BodyFits;
        case Activity::Recline: return OwnSeat && BackRest && BodyFits;
        case Activity::Read:
        case Activity::Serve: return OwnSeat && HandFree && PlaceInReach;
        case Activity::Light:
        case Activity::DrawCurtain: return HandFree && PlaceInReach;
        }
        return false;
    }
};
}
