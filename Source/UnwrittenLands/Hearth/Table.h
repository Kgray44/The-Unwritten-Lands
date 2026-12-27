#pragma once

#include "Curtain.h"

namespace Hearth
{
// Shadow the table for one inspection. Both path validation and decor use
// exactly the same proposed top. Windows, shelves and measured envelopes
// continue to resolve via the current room owner.
template<class Owner,class Probes,class Id>
struct TableView
{
    Owner& Items;
    Probes& Live;
    Id Moving;
    Corner Room;
    Surface Top;

    bool Matches(const Links<Guid>& L) const { return Items.Matches(L) && L.Table==ToGuid(Moving); }
    bool Measure(ItemId Item,Shape& Size) const { return Items.Measure(Item,Size); }
    bool Resolve(Guid Key,Byte Socket,Surface& Out) const
    {
        if (Key!=ToGuid(Moving)) return Items.Resolve(Key,Socket,Out);
        if (Socket!=0) return false;
        Out=Top;
        return true;
    }
    bool Clear(const Setting& P,const Placed& Part) const { return Items.Clear(P,Part); }
    Access Paths(const Links<Guid>&) const
    {
        auto Candidate=Room;
        Candidate.Table=Top.Frame;
        return Inspect(Candidate,[&](Point A,Point B){ return Live.Walk(A,B,Moving); },
            [&](int Seat,Point Edge){ return Live.Hand(Seat,Candidate.Chairs[Seat],Edge); });
    }
};

// Use K=EHomeKind, HomeRules::Bounds and the island origin. A failed edit
// keeps the existing Homestead record and all prior local poses. Approve
// an alternative shelf as its own real transaction, then preview again.
template<class K,class Home,class Id,class Draft,class Vector,class Bounds,class Probes,class Owner>
Result MoveTable(const Home& H,const Links<Id>& L,const Draft& D,Vector Origin,Bounds Size,
                 Probes& Live,Owner& Items,const Arrangement& A,Display& Out)
{
    Corner Room;
    if (D.World!=L.World || D.Serial!=H.State().Serial || D.Moving!=L.Table ||
        D.Kind!=K::Table || D.Block!=EHomeBlock::None || !D.HasGhost || D.Turn>=24 ||
        A.Room!=RecordLinks(L) || !Read<K>(H,L,Origin,Size,Room)) return {};
    const auto At=D.Transform.GetLocation()-Origin;
    const auto Forward=D.Transform.GetRotation().GetForwardVector();
    if (!(std::abs(At.Z-H.State().Find(L.Door)->At.Z)<=4.)) return {};
    const auto Extent=Size(K::Table);
    const Box Frame{At.X,At.Y,Extent.X,Extent.Y,Forward.X,Forward.Y};
    if (!Valid(Frame)) return {};
    Room.Radius=Live.RadiusCm();
    Room.HandReach=Live.ReachCm();
    const double Z=At.Z+Extent.High;
    const Surface Top{Frame,Z,Items.Clearance(Frame,Z)};
    TableView<Owner,Probes,Id> Proposed{Items,Live,D.Moving,Room,Top};
    return Arrange(A,Proposed,Out);
}

template<class K,class Builder,class Home,class Id,class Draft,class Vector,class Bounds,class Probes,class Owner>
Result ConfirmTable(Builder& BuilderOwner,const Home& H,const Links<Id>& L,const Draft& Painted,
                    Vector Origin,Bounds Size,Probes& Live,Owner& Items,const Arrangement& Seen)
{
    const auto Fresh=BuilderOwner.Placement();
    if (!HomeIntent::SamePreview(Painted,Fresh) || Items.Current()!=Seen) return {};
    Display Preview;
    const auto Check=MoveTable<K>(H,L,Fresh,Origin,Size,Live,Items,Seen,Preview);
    if (!Check.Ready()) return Check;
    if (BuilderOwner.ConfirmPlacement(Fresh).Outcome!=EHomeOutcome::Accepted) return {Fit::Protected};
    return Check;
}
}
