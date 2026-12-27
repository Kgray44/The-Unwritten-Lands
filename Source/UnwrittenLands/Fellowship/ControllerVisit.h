#pragma once

#include "../Horizon.h"
#include "../Character/ExplorerExpression.h"
#include "Engine/NetConnection.h"
#include "GameFramework/Character.h"
#include "Channel.h"

namespace Fellowship
{
// Borrowed on the game thread only. Resolve against the same authenticated
// controller at entry and again immediately before disclosing a result.
struct FLiveVisit
{
    const AIsland* Land=nullptr;
    Descriptor World{};
    Grant Rights{};
    Key Now=0;
};

class IVisitHost
{
public:
    virtual ~IVisitHost()=default;
    virtual bool Resolve(const AHorizonController& PC,Link Owner,FLiveVisit& Out) const=0;
    // Re-enter AHorizonMode::Admit after the island and visit gates agree.
    virtual void Admit(AHorizonController& PC,Link Owner)=0;
    // Match the exact issued operation and current role. Only the named
    // actor may withdraw a pending action. Check Continuum for an existing
    // receipt before any new staging, including on a fresh connection.
    virtual Answer Execute(AHorizonController& PC,Link Owner,const Request& R)=0;
    virtual Answer Read(const AHorizonController& PC,Link Owner,const Request& R) const=0;
    // Drop offers, Touchstone tickets, controls and the exact temporary
    // Quartermaster claim. Reconcile a failed release through the owner.
    virtual void Depart(Link Owner)=0;
};

// One per controller channel. Core retains the Visit across reconnects for
// the same principal and assigns a new incarnation on each host startup.
class FControllerVisit
{
    TWeakObjectPtr<AHorizonController> Controller;
    TWeakObjectPtr<UNetConnection> Connection;
    TSharedPtr<IVisitHost> Host;
    TSharedPtr<Visit> Session;
    Link Owner{};
    Inbox Messages;
    bool Local=false;

    bool Resolve(FLiveVisit& Live) const
    {
        const auto* PC=Controller.Get();
        return Host && Session && PC && PC->HasAuthority() && PC->GetNetMode()==NM_ListenServer &&
            PC->IsLocalController()==Local && (Local || (Connection.IsValid() &&
                PC->GetNetConnection()==Connection.Get())) && Host->Resolve(*PC,Owner,Live) &&
            Live.Land && CompanionReady(*PC,*Live.Land,Live.World.Land);
    }

public:
    Stamp Id() const { return AddressOf(Owner); }

    Admission Start(AHorizonController& PC,Link Assigned,TSharedPtr<Visit> Principal,
                    TSharedPtr<IVisitHost> Authority,Key Expires)
    {
        if (!IsInGameThread() || !Principal || !Authority || Host || !PC.HasAuthority() ||
            PC.GetNetMode()!=NM_ListenServer || (!PC.IsLocalController() && !PC.GetNetConnection()))
            return Admission::Denied;
        FLiveVisit Live;
        if (!Authority->Resolve(PC,Assigned,Live)) return Admission::Denied;
        const auto Status=Principal->Begin(Assigned,Live.World,Live.Rights,Live.Now,Expires);
        if (Status==Admission::Waiting)
        {
            Controller=&PC;
            Connection=PC.GetNetConnection();
            Local=PC.IsLocalController();
            Owner=Assigned;
            Host=MoveTemp(Authority);
            Session=MoveTemp(Principal);
            Messages={};
        }
        return Status;
    }

    Admission Present(Stamp Source,const Descriptor& Seen)
    {
        if (!Session || Source!=Id()) return Admission::Stale;
        FLiveVisit Live;
        const bool Ready=Resolve(Live);
        if (!Ready && !Live.Land) return Admission::Denied;
        return Session->Finish(Owner,Seen,Live.World,Live.Rights,Live.Now,Ready);
    }

    // Core calls this from the ordinary admission gate, and for any
    // previously admitted controller retained through travel.
    bool MaySpawn() const
    {
        FLiveVisit Live;
        return Resolve(Live) && Session->Allows(Owner,Live.World,Live.Rights,Right::Visit);
    }

    void Admit()
    {
        const auto Authority=Host;
        if (MaySpawn()) Authority->Admit(*Controller.Get(),Owner);
    }

    Answer Submit(Stamp Source,const Request& R)
    {
        FLiveVisit Live;
        if (!Resolve(Live)) return {};
        const auto Route=Messages.Route(*Session,Owner,Source,Live.World,Live.Rights,R);
        if (Route==Path::Refuse) return {};
        if (Route==Path::Conflict) return {Outcome::Conflict};
        if (Route==Path::Refresh) return {Outcome::Refresh};
        const auto AtEntry=Owner;
        const auto Authority=Host;
        const auto Result=Route==Path::Execute ? Authority->Execute(*Controller.Get(),AtEntry,R) :
            Authority->Read(*Controller.Get(),AtEntry,R);
        FLiveVisit Latest;
        if (AtEntry!=Owner || !Resolve(Latest)) return {};
        return ProjectAnswer(*Session,Owner,Latest.World,Latest.Rights,R,Result);
    }

    void Close()
    {
        if (!Session) return;
        const auto Departing=Owner;
        const auto Principal=MoveTemp(Session);
        const auto Authority=MoveTemp(Host);
        auto* PC=Controller.Get();
        Owner={};
        Controller.Reset();
        Connection.Reset();
        Principal->End(Departing,[&](Link Was)
        {
            // Call before unpossessing when possible. The host also clears
            // outstanding owner records when the pawn has already gone.
            if (PC && PC->HasAuthority())
                if (auto* Walker=PC->GetCharacter())
                    if (auto* Gestures=Walker->FindComponentByClass<UExplorerExpression>())
                        if (Gestures->Expression.Ticket.IsValid())
                            Gestures->CancelExpression(PC,Gestures->Expression.Ticket);
            Authority->Depart(Was);
        });
    }
};
}
