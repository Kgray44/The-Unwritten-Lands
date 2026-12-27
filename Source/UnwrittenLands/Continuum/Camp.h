#pragma once

#include "Generation.h"

namespace Continuum
{
// The mill owner supplies accepted work, in whole log equivalents. This is
// an interval receipt, not a production-rate, time or water simulator.
// Work operation IDs are increasing host sequence numbers for this mill.
enum class Policy : Byte { Paused, Living, Hosted };
struct Interval
{
    Key Operation=0,From=0,Until=0,WorkingSeconds=0,Processed=0;
    bool operator==(const Interval&) const = default;
};
struct Work
{
    Key Through=0,WorkingSeconds=0,Logs=0,Rack=0,Capacity=0,FirstLoad=0;
    Interval Last;
    bool operator==(const Work&) const = default;
};

inline bool Balanced(const Work& W)
{
    const auto& I=W.Last;
    if (!W.Capacity || W.Rack>W.Capacity || W.WorkingSeconds>W.Through ||
        W.Logs>UINT64_MAX-W.Rack || bool(W.WorkingSeconds)!=bool(W.FirstLoad)) return false;
    if (!I.Operation) return I==Interval{} && !W.FirstLoad;
    return I.From<I.Until && I.Until==W.Through && I.WorkingSeconds<=I.Until-I.From &&
           I.WorkingSeconds<=W.WorkingSeconds && I.Processed<=W.Rack && W.FirstLoad<=I.Operation &&
           (!I.Processed || I.WorkingSeconds);
}

inline Result Settle(const Work& Before,Interval I,Policy Rules,bool HostAdmitted,Work& Out)
{
    if (!HostAdmitted || Rules!=Policy::Living) return Result::Denied;
    if (!Balanced(Before) || !I.Operation) return Result::Conflict;
    if (I.Operation==Before.Last.Operation) return I==Before.Last ? Result::Replay : Result::Conflict;
    if (I.Operation<Before.Last.Operation || I.From!=Before.Through || I.Until<=I.From) return Result::Stale;
    if (I.Processed>Before.Logs || I.Processed>Before.Capacity-Before.Rack ||
        I.WorkingSeconds>I.Until-I.From || (I.WorkingSeconds && (!Before.Logs || Before.Rack==Before.Capacity)))
        return Result::Conflict;
    auto Next=Before;
    Next.Through=I.Until;
    Next.WorkingSeconds+=I.WorkingSeconds;
    Next.Logs-=I.Processed;
    Next.Rack+=I.Processed;
    Next.Last=I;
    if (I.WorkingSeconds && !Next.FirstLoad) Next.FirstLoad=I.Operation;
    if (!Balanced(Next)) return Result::Conflict;
    Out=Next;
    return Result::Ready;
}

struct Camp
{
    Guid Tent{},Fire{},Mount{},Craft{},Mooring{};
    Key CraftRevision=0,Hold=0,Ticket=0;
    Policy Rules=Policy::Paused;
    Work Mill;
    QM::PackGraph Inventory;
    QM::CargoJourney Delivery;
    Buffer Machine;
    bool operator==(const Camp&) const = default;
};

inline bool Linked(const Camp& C,const Repair& R,std::span<const Piece> Homes)
{
    if (!R.Accepted.Operation || !Consistent(R) || C.Mount!=R.Site.Masonry || !C.Ticket || !C.CraftRevision ||
        C.Craft==Guid{} || C.Mooring==Guid{} || C.Craft==C.Mooring || C.Tent==C.Fire ||
        C.Inventory.World!=R.Site.World || C.Delivery.Destination!=C.Hold ||
        C.Delivery.Phase!=QM::CargoPhase::Arrived || !QM::ValidCargo(C.Delivery,C.Inventory) ||
        !Balanced(C.Mill) || C.Rules>Policy::Hosted || C.Machine.empty() || C.Machine.size()>6144) return false;
    bool Tent=false,Fire=false;
    for (const auto& P : Homes)
    {
        if (P.Id==C.Craft || P.Id==C.Mooring) return false;
        Tent|=P.Id==C.Tent && P.Kind==2;
        Fire|=P.Id==C.Fire && P.Kind==1;
    }
    // A sealed load cannot also hold the fitted beam, spent timber or remaining loose members.
    for (std::size_t I=0; I<C.Inventory.Count; ++I)
    {
        const Key Item=C.Inventory.Nodes[I].Id;
        if (Item==R.Source.Item || Item==R.Delivered.Item || Item==R.Offcut.Item) return false;
        for (std::size_t J=0; J<R.Rack.Count; ++J)
            if (Item==R.Rack.Members[J].Ref.Item) return false;
        for (std::size_t J=0; J<R.Stock.Count; ++J)
            if (Item==R.Stock.Members[J].Ref.Item) return false;
    }
    return Tent && Fire;
}

inline Result PackCamp(const Camp& C,const Repair& R,std::span<const Piece> Homes,Buffer& Out)
{
    if (!Linked(C,R,Homes)) return Result::Conflict;
    Writer W;
    W.Put(1,4);
    for (auto Id : {C.Tent,C.Fire,C.Mount,C.Craft,C.Mooring}) W.Id(Id);
    W.Put(C.CraftRevision); W.Put(C.Hold); W.Put(C.Ticket); W.Put(static_cast<Byte>(C.Rules),1);
    const auto& M=C.Mill;
    const auto& I=M.Last;
    for (Key V : {M.Through,M.WorkingSeconds,M.Logs,M.Rack,M.Capacity,M.FirstLoad,
                  I.Operation,I.From,I.Until,I.WorkingSeconds,I.Processed}) W.Put(V);
    W.Add(QM::EncodePackGraph(C.Inventory));
    W.Add(QM::EncodeCargoJourney(C.Delivery,C.Inventory));
    W.Add(C.Machine);
    Out=std::move(W.Data);
    return Result::Ready;
}

// Validate the owner's exact machine ticket, mooring and available content
// against a scratch station. Live activation is a separate Core operation.
template<class Inspect>
Result OpenCamp(Bytes Data,const Repair& R,std::span<const Piece> Homes,Inspect Check,Camp& Out)
{
    if (Data.size()<4 || Data.size()>MaxBytes) return Result::Damaged;
    Reader In{Data};
    if (In.U32()!=1) return Result::Future;
    Camp C;
    C.Tent=In.Id(); C.Fire=In.Id(); C.Mount=In.Id(); C.Craft=In.Id(); C.Mooring=In.Id();
    C.CraftRevision=In.Get(); C.Hold=In.Get(); C.Ticket=In.Get(); C.Rules=static_cast<Policy>(In.Get(1));
    C.Mill={In.Get(),In.Get(),In.Get(),In.Get(),In.Get(),In.Get(),
            {In.Get(),In.Get(),In.Get(),In.Get(),In.Get()}};
    if (!QM::DecodePackGraph(In.Take(QM::PackGraphRecordSize),R.Site.World,C.Inventory) ||
        !QM::DecodeCargoJourney(In.Take(QM::CargoRecordSize),C.Inventory,C.Delivery) ||
        !In.Good || In.Left.size()>6144) return Result::Damaged;
    C.Machine.assign(In.Left.begin(),In.Left.end());
    if (!Linked(C,R,Homes)) return Result::Damaged;
    if (auto Code=Check(C); Code!=Result::Ready) return Code;
    Out=std::move(C);
    return Result::Ready;
}

// Shared history is derived once from committed facts. No journal, names,
// author, free text, photographs, paths or media references cross this seam.
struct Milestones
{
    Key Site=0,RepairOperation=0,FirstUsefulLoad=0;
    bool operator==(const Milestones&) const = default;
};
inline Milestones SharedHistory(const Repair& R,const Work& W,bool Visible)
{
    if (!Visible || !R.Accepted.Operation || !Consistent(R) || !Balanced(W)) return {};
    return {R.Site.Site,R.Accepted.Operation,W.FirstLoad};
}
}
