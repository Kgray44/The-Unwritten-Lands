#pragma once

#include "Corner.h"

namespace Hearth
{
// Persistent references, not a copy of the pieces. Native callers use FGuid.
template<class Id>
struct Links
{
    Id World{}, Site{}, Door{}, Table{}, Window{}, Fire{};
    std::array<Id,2> Chairs{};
    bool operator==(const Links&) const = default;

    int Seat(Id Object) const { return Object==Chairs[0] ? 0 : Object==Chairs[1] ? 1 : -1; }
    bool Valid() const
    {
        const Id All[]={World,Site,Door,Table,Window,Fire,Chairs[0],Chairs[1]};
        for (int I=0;I<8;++I)
        {
            if (All[I]==Id{}) return false;
            for (int J=0;J<I;++J) if (All[I]==All[J]) return false;
        }
        return true;
    }
};

// Borrow only for one game-thread action. Resolve all links against the
// current Homestead ledger, never against component order or mesh identity.
// The owner supplies K, Bounds and Uses. Fixture types exercise this same code.
template<class K,class Home,class Id,class Vector,class Bounds>
bool Read(const Home& H,const Links<Id>& L,Vector Origin,Bounds Size,Corner& Out)
{
    const auto& State=H.State();
    if (!L.Valid() || State.World!=L.World || State.Serial<=0 || !H.CollisionReady()) return false;
    const auto* Door=State.Find(L.Door);
    if (!Door || Door->Kind!=K::Door || !std::isfinite(Door->At.Z)) return false;
    auto Resolve=[&](Id Key,K Kind,Box& B)
    {
        const auto* P=State.Find(Key);
        if (!P || P->Kind!=Kind || P->Turn>=24 || !P->Builder.IsValid()) return false;
        const auto Extent=Size(Kind);
        // Homestead fire rests on grade, not on the raised floor. Keep
        // the footprint while the stones intersect the walking volume.
        const double Rise=P->At.Z-Door->At.Z;
        if (Kind==K::Fire ? !(Rise<=4. && Rise+Extent.High>0.) : !(std::abs(Rise)<=4.)) return false;
        const auto Forward=P->Facing().Vector();
        B={P->At.X,P->At.Y,Extent.X,Extent.Y,Forward.X,Forward.Y};
        return Valid(B);
    };
    Corner C{};
    Box Window{};
    if (!Resolve(L.Door,K::Door,C.Door) || !Resolve(L.Table,K::Table,C.Table) ||
        !Resolve(L.Window,K::Window,Window) || !Resolve(L.Fire,K::Fire,C.Fire) ||
        !Resolve(L.Chairs[0],K::Chair,C.Chairs[0]) || !Resolve(L.Chairs[1],K::Chair,C.Chairs[1])) return false;
    C.DoorOpen=Door->Active;
    for (const auto& Use:H.Uses)
    {
        const int I=L.Seat(Use.Id);
        if (I<0) continue;
        if (C.Claims[I].Held || Use.Action!=1 || !Use.Player) return false;
        const auto Start=Use.StartPosition-Origin;
        const auto* Seat=State.Find(Use.Id);
        const auto V=Seat->Local(Start);
        if (!HomePhysics::AtSeat(V.X,V.Y,V.Z,Use.StartForward|Seat->Facing().Vector())) return false;
        C.Claims[I]={true,{Start.X,Start.Y}};
    }
    Out=C;
    return true;
}

// Wayfinder keeps the normal BeginMove, Adjust, Cancel and ghost. Resolve
// the same ghost again on confirmation, immediately before ConfirmPlacement.
template<class K,class Home,class Id,class Draft,class Vector,class Bounds,class Checks>
Access Moving(const Home& H,const Links<Id>& L,const Draft& D,Vector Origin,Bounds Size,Checks& Live)
{
    Corner Room;
    const int I=L.Seat(D.Moving);
    if (I<0 || D.Kind!=K::Chair || D.Block!=EHomeBlock::None || !D.HasGhost ||
        D.World!=L.World || D.Serial!=H.State().Serial || D.Turn>=24 ||
        !Read<K>(H,L,Origin,Size,Room)) return {};
    const auto Location=D.Transform.GetLocation()-Origin;
    const auto Forward=D.Transform.GetRotation().GetForwardVector();
    if (!(std::abs(Location.Z-H.State().Find(L.Door)->At.Z)<=4.)) return {};
    Room.Radius=Live.RadiusCm();
    Room.HandReach=Live.ReachCm();
    Box Ghost{Location.X,Location.Y,Room.Chairs[I].HalfX,Room.Chairs[I].HalfY,Forward.X,Forward.Y};
    return Preview(Room,I,Ghost,[&](Point A,Point B){ return Live.Walk(A,B,D.Moving); },
        [&](int Seat,Point Edge){ return Live.Hand(Seat,Seat==I ? Ghost : Room.Chairs[Seat],Edge); });
}

template<class K,class Builder,class Home,class Id,class Draft,class Vector,class Bounds,class Checks>
Obstacle Confirm(Builder& Owner,const Home& H,const Links<Id>& L,const Draft& Seen,
                 Vector Origin,Bounds Size,Checks& Live)
{
    const auto Fresh=Owner.Placement();
    if (!HomeIntent::SamePreview(Seen,Fresh)) return Obstacle::Changed;
    const auto Plan=Moving<K>(H,L,Fresh,Origin,Size,Live);
    if (!Plan.Ready()) return Plan.Why;
    return Owner.ConfirmPlacement(Fresh).Outcome==EHomeOutcome::Accepted ? Obstacle::None : Obstacle::Changed;
}

// Use the actual capsule centre. A convenient nominal point for a ghost
// must never stand in for the returning walker.
template<class K,class Home,class Id,class Vector,class Bounds,class Checks,class Target>
Access Approach(const Home& H,const Links<Id>& L,const Target& T,Vector Origin,
                Bounds Size,Checks& Live)
{
    Corner Room;
    const int I=L.Seat(T.Id);
    if (I<0 || !T.Walker.IsValid() || T.World!=L.World || T.Serial!=H.State().Serial ||
        T.Kind!=K::Chair || T.Verb!=EHomeVerb::Sit || T.UseBlock!=EHomeBlock::None ||
        !Read<K>(H,L,Origin,Size,Room)) return {};
    if (Room.Claims[I].Held) return {Obstacle::Occupied};
    const auto* Seat=H.State().Find(T.Id);
    const auto At=T.Walker->GetActorLocation()-Origin;
    const auto P=Seat->Local(At);
    if (!HomePhysics::AtSeat(P.X,P.Y,P.Z,T.Walker->GetActorForwardVector()|Seat->Facing().Vector()))
        return {Obstacle::Seat};
    Room.Claims[I]={true,{At.X,At.Y}};
    Room.Radius=Live.RadiusCm();
    Room.HandReach=Live.ReachCm();
    return Inspect(Room,[&](Point A,Point B){ return Live.Walk(A,B,Id{}); },
        [&](int SeatIndex,Point Edge){ return Live.Hand(SeatIndex,Room.Chairs[SeatIndex],Edge); });
}

// Pass this borrowed adapter to Touchstone's HomeChoice/SubmitHome for a
// bound chair. Touchstone still owns focus, cancellation and the input edge.
// Live.CheckSeat must include the real standing point and fresh approach.
template<class Builder,class Id,class Checks>
struct Seats
{
    Builder& Owner;
    Links<Id> Room;
    Checks& Live;

    // Wayfinder passes a reason slot for the focused field prompt. Keep
    // this display-only. Submission always rechecks the real body and door.
    auto Inspect(Obstacle* Reason=nullptr) const
    {
        auto T=Owner.Inspect();
        if (Reason) *Reason=Obstacle::None;
        if (T.Verb==EHomeVerb::Sit && T.UseBlock==EHomeBlock::None && Room.Seat(T.Id)>=0)
        {
            const auto Path=T.World==Room.World ? Live.CheckSeat(Room,T) : Access{};
            if (Reason) *Reason=Path.Why;
            return SeatChoice(T,Path);
        }
        return T;
    }
    auto Interact(const auto& Seen) const
    {
        const auto Fresh=Inspect();
        if (Seen.UseBlock!=EHomeBlock::None || Fresh.UseBlock!=EHomeBlock::None ||
            !HomeIntent::SameTarget(Seen,Fresh)) return decltype(Owner.Interact(Seen)){};
        return Owner.Interact(Seen);
    }
};
}
