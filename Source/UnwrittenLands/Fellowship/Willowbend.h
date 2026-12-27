#pragma once
#include "Channel.h"
#include "Quartermaster/BeamDelivery.h"
#include "Continuum/Generation.h"

namespace Fellowship
{
namespace Q=Quartermaster;
namespace C=Continuum;

inline Q::BeamBay Address(const C::Bay& B)
{
    return {B.World,B.Rules,B.Site,B.SiteVersion,B.Assembly,B.Slot,B.Neighbor,B.StockTile,
            B.SiteTile,B.Stack,B.StockOwner,B.Owner,B.Material,B.DefinitionVersion};
}

// Recreate at each RPC from the bound controller, current policy and live
// island. No grant, builder identity or reach result comes from the wire.
struct Participant
{
    const Visit& Session;
    Link From;
    const Grant& Current;
    Guid Builder;
    bool Ready=false;
    bool May(const Descriptor& Live,const Q::BeamBay& B,Right Action) const
    {
        return Ready && Live.World==B.World && Live.Rules==B.Rules &&
            Session.Allows(From,Live,Current,Action,B.Site);
    }
};

// Core resolves both Link and Grant from the actual controller at invocation.
// No cached ClientReady bit can admit a different island after travel.
template<class Controller,class World>
Participant AtController(const Visit& Session,Link Connection,const Grant& Policy,Guid Builder,
                         const Controller& Peer,const World& Land,const Descriptor& Live)
{
    return {Session,Connection,Policy,Builder,CompanionReady(Peer,Land,Live.Land)};
}

// Only transient offer state. Both endpoints must still be the same visits
// when the receiver explicitly accepts this exact piece.
class Exchange
{
    Link Sender{},Recipient{};
    Q::BeamOffer Pending{};
    Key Deadline=0;
public:
    void Cancel(Link Who)
    {
        if (Who==Sender || Who==Recipient) *this={};
    }

    Q::Result Offer(const Descriptor& Live,const Participant& Giver,const Participant& Receiver,
                    const Q::BeamBay& Site,const Q::BeamOffer& Request,Key Now,Key Until)
    {
        if (Request.Bay!=Site || !Request.Operation || !Request.Prepared.Item || !Request.Prepared.History ||
            Now>=Until || Giver.From.Actor!=Site.StockOwner || Receiver.From.Actor!=Site.Owner ||
            Giver.From.Actor==Receiver.From.Actor || Giver.From.Incarnation!=Receiver.From.Incarnation ||
            !Giver.May(Live,Site,Right::Supply) || !Receiver.May(Live,Site,Right::Receive))
            return Q::Result::Denied;
        if (Now<Deadline)
            return Sender==Giver.From && Recipient==Receiver.From && Pending==Request ?
                Q::Result::Replay : Q::Result::Conflict;
        Sender=Giver.From;
        Recipient=Receiver.From;
        Pending=Request;
        Deadline=Until;
        return Q::Result::Applied;
    }

    // One-shot. Core stages and publishes through Quartermaster or discards
    // everything. A retry after acceptance reads the durable result below.
    Q::BeamConsent Accept(const Descriptor& Live,const Participant& Giver,const Participant& Receiver,
                          const Q::BeamBay& Site,const Q::BeamOffer& Request,Key Now,
                          bool InReach,bool Capacity,bool FreshIds)
    {
        if (!Deadline || Sender!=Giver.From || Recipient!=Receiver.From || Request!=Pending) return {};
        const bool Allowed=Now<Deadline && Pending.Bay==Site && Giver.May(Live,Site,Right::Supply) &&
                           Receiver.May(Live,Site,Right::Receive);
        *this={};
        if (!Allowed) return {};
        return {Giver.From.Actor,Receiver.From.Actor,true,InReach,true,Capacity,FreshIds};
    }
};

inline bool MayFit(const Participant& P,const Descriptor& Live,const C::Bay& Site,
                   const C::Intent& Request,const Q::BeamFit& Fit)
{
    return Request.Actor==P.From.Actor && P.Builder!=Guid{} && P.Builder==Request.Builder &&
        Request.Actor==Site.Owner && Fit.Bay==Address(Site) && Request.Operation &&
        Request.Operation==Fit.Operation && Request.Actor==Fit.Actor &&
        Request.StockRevision==Fit.StockRevision && Request.SiteRevision==Fit.AssemblyRevision &&
        Fit.Member==Q::ItemRef{Request.Item,Request.History} && P.May(Live,Fit.Bay,Right::Fit);
}

// Binding only. The actual hold and exclusivity stay with Quartermaster.
// Keep the binding if release fails so Core can reconcile the exact claim.
class Reservation
{
    Link Owner{};
    C::Intent Bound{};
    Q::BeamOffer Original{};
    Q::BeamHold Hold{};
public:
    Q::Result Reserve(const Participant& P,const Descriptor& Live,const C::Repair& Mill,
                      const Q::BeamOffer& Accepted,const C::Intent& Request,const Q::BeamFit& Fit,
                      Q::MaterialClaims& Claims,
                      const Q::StockPiece& Piece,Key Now,Key Until)
    {
        if (!MayFit(P,Live,Mill.Site,Request,Fit)) return Q::Result::Denied;
        if (Owner.Serial && (Owner!=P.From || Bound!=Request || Original!=Accepted)) return Q::Result::Conflict;
        if (Mill.Accepted.Operation || !C::Consistent(Mill)) return Q::Result::Stale;
        auto Status=Q::ReserveBeam(Claims,Hold,Address(Mill.Site),Fit,Mill.Stock,Mill.Installed,
                                  Q::BeamArrival{Mill.Delivered,Accepted},Piece,P.From.Actor,Now,Until,true);
        if (Status==Q::Result::Applied) { Owner=P.From; Bound=Request; Original=Accepted; }
        return Status;
    }

    const Q::BeamHold* Confirm(const Participant& P,const Descriptor& Live,const C::Bay& Site,
                               const Q::BeamOffer& Accepted,const C::Intent& Request,
                               const Q::BeamFit& Fit,Key Now) const
    {
        return Owner==P.From && Accepted==Original && Request==Bound && Now<Hold.Expires && Hold.Intent==Fit &&
            MayFit(P,Live,Site,Request,Fit) ? &Hold : nullptr;
    }

    Q::Result Expire(Key Now,Q::MaterialClaims& Claims)
    {
        if (!Owner.Serial || Now<Hold.Expires) return Q::Result::Stale;
        return Release(Owner,Claims);
    }

    Q::Result Release(Link Departing,Q::MaterialClaims& Claims)
    {
        if (!Owner.Serial || Owner!=Departing) return Q::Result::Stale;
        auto Status=Q::ReleaseBeam(Claims,Hold,Hold.Intent,true);
        if (Status==Q::Result::Applied) *this={};
        return Status;
    }
};

struct Readback
{
    C::Result Status=C::Result::Denied;
    Observation View{};
};

// Guest-side display cursor for one bay. Full projections can skip generations
// (independent exploration). Delayed packets cannot roll back a newer repair.
// Discard this cursor on departure or access loss. It never carries rights.
class RepairView
{
    Link Connection;
    Key Site,Slot,Neighbor,Floor;
    Observation Last{};
public:
    RepairView(Link Peer,Key SiteId,Key Bay,Key Adjacent,Key Minimum)
        : Connection(Peer),Site(SiteId),Slot(Bay),Neighbor(Adjacent),Floor(Minimum) {}

    const Observation* Current() const { return Last.Generation ? &Last : nullptr; }

    C::Result Receive(Link Destination,const Readback& Message)
    {
        if (!Connection.Serial || Destination!=Connection) return C::Result::Stale;
        if (Message.Status==C::Result::Denied)
        {
            Last={};
            Connection={};
            return C::Result::Denied;
        }
        if (Message.Status!=C::Result::Ready && Message.Status!=C::Result::Replay) return Message.Status;
        const auto& V=Message.View;
        if (V.Generation<Floor) return C::Result::Stale;
        if (!WellFormed(V) || V.Site!=Site || V.Slot!=Slot || V.Neighbor!=Neighbor)
            return C::Result::Conflict;
        if (V.Generation==Last.Generation)
            return V==Last ? C::Result::Replay : C::Result::Conflict;
        Last=V;
        Floor=V.Generation;
        return C::Result::Ready;
    }
};

// Core supplies a validated published generation and the original offer,
// rack and fit binding from that same generation. No mutator on this path.
// Delivery retries after a fit project the successor, never the old stack.
template<class Adapter>
Readback Inspect(const Participant& P,const Descriptor& Live,const C::Identity& Land,
                 const C::Generation& G,const C::Bay& Site,const Adapter& Host,
                 const Q::MemberStack& Rack,const Q::BeamOffer& Original,const Q::BeamFit& Accepted,
                 const Q::BeamOffer* DeliveryRetry=nullptr,const C::Intent* FitRetry=nullptr)
{
    const auto& R=G.Mill;
    const auto B=Address(Site);
    if (!P.May(Live,B,Right::Observe)) return {};
    if (Live.Land!=Island{Land.World,Land.Authored,Land.Terrain} || G.Number!=Live.Generation ||
        Original.Bay!=B || (DeliveryRetry && FitRetry)) return {C::Result::Conflict};
    if (auto Status=C::Validate(G,Land,Site,Host); Status!=C::Result::Ready) return {Status};
    if (DeliveryRetry && *DeliveryRetry!=Original) return {C::Result::Conflict};
    const bool Installed=R.Accepted.Operation!=0;
    if (!Installed && FitRetry) return {C::Result::Stale};
    if (Installed)
    {
        const auto Reply=C::Rejoin(R,Site,FitRetry ? *FitRetry : R.Accepted,true);
        if (Reply.Status!=C::Result::Replay) return {Reply.Status};
        if (Accepted.Operation!=Reply.Operation || Accepted.Bay!=B || Accepted.Actor!=R.Accepted.Actor ||
            Accepted.Member!=Q::ItemRef{R.Accepted.Item,R.Accepted.History} ||
            Q::ReadBeamInstall(Original,Accepted,Accepted,R.Delivered,R.Receipt(),Rack,
                               R.Stock,R.Installed,true,true)!=Q::Result::Replay)
            return {C::Result::Conflict};
    }
    else if (Accepted!=Q::BeamFit{} ||
        Q::ReadBeamDelivery(Original,Original,R.Delivered,Rack,R.Stock,R.Installed,true,true)!=Q::Result::Replay)
        return {C::Result::Conflict};
    return {DeliveryRetry || FitRetry ? C::Result::Replay : C::Result::Ready,
            {G.Number,B.Site,B.Slot,B.Neighbor,Original.Operation,R.Accepted.Operation,R.Delivered.Item,
             R.Source.Item,R.Shaped.History,R.Delivered.History,R.Event.History,R.Stock.Revision,
             R.Installed.Revision,R.Accepted.PieceId}};
}

// IVisitHost::Read adapter. Resolve a compact wire reference against the
// same published owner records. Never reconstruct an intent from the client
// or pass a previous inventory snapshot back to the gameplay writer.
template<class Adapter>
Answer ReadMessage(const Participant& P,const Descriptor& Live,const C::Identity& Land,
                   const C::Generation& G,const C::Bay& Site,const Adapter& Host,
                   const Q::MemberStack& Rack,const Q::BeamOffer& Original,const Q::BeamFit& Accepted,
                   const Request& Message)
{
    if (!P.May(Live,Address(Site),Right::Observe) || Message.Site!=Site.Site || Message.Slot!=Site.Slot)
        return {};
    const bool Look=Message.What==Action::Observe;
    const bool Delivery=!Look && Original.Operation==Message.Operation;
    const auto& Installed=G.Mill.Accepted;
    if (!Look && !Delivery && (!Installed.Operation || Message.Operation!=Installed.Operation))
        return {Outcome::Refresh};
    const auto Checked=Inspect(P,Live,Land,G,Site,Host,Rack,Original,Accepted,
                               Delivery ? &Original : nullptr,Look || Delivery ? nullptr : &Installed);
    if (Checked.Status==C::Result::Denied) return {};
    if (Checked.Status!=C::Result::Ready && Checked.Status!=C::Result::Replay)
        return {Outcome::Conflict};
    return ProjectAnswer(P.Session,P.From,Live,P.Current,Message,{Outcome::Committed,Checked.View});
}
}
