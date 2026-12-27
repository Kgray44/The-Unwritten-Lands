#pragma once

#include "WaymarkView.h"
#include "../Quartermaster/InstallationReceipt.h"

namespace Continuum
{
namespace QM = Quartermaster;

// Echoes and Homestead pin the surviving base, two columns and both openings.
// StockTile and SiteTile are stable host region keys. StockOwner keeps the remainder.
struct Bay
{
    Key World=0, Rules=0, Site=0, SiteVersion=0, Assembly=0, Slot=0, Neighbor=0;
    Key StockTile=0, SiteTile=0, Stack=0, StockOwner=0, Owner=0, Material=0, DefinitionVersion=0;
    Guid Masonry{},Left{},Right{};
    Byte Socket=0,OpenSocket=0;
    bool operator==(const Bay&) const = default;
};

struct Intent
{
    Key Operation=0, SiteRevision=0, StockRevision=0, Item=0, History=0, Actor=0;
    Guid PieceId{},Builder{};
    bool operator==(const Intent&) const = default;
};

// V1 follows one cut and one accepted handoff to the staging stack.
// Neither the practice bank nor an arbitrary client can supply a grant.
struct Repair
{
    Bay Site;
    QM::ItemHistory Source,Shaped,Offcut,Delivered;
    Key LossGrams=0;
    // When Quartermaster moves a member between distinct stacks, both
    // revisions must survive. An empty Rack means one stock location (v1).
    QM::MemberStack Stock,Rack;
    QM::InstalledSet Installed;
    Intent Accepted;
    QM::ItemHistory Event;
    bool operator==(const Repair&) const = default;

    QM::InstallationReceipt Receipt() const
    {
        return {Site.World,Accepted.Operation,Accepted.StockRevision,Accepted.SiteRevision,
                Site.Slot,Stock,Installed,Event};
    }
};

inline bool ValidChain(const Repair& R)
{
    using Kind=QM::HistoryKind;
    const auto& B=R.Site;
    const auto& S=R.Source;
    const auto& M=R.Shaped;
    const auto& O=R.Offcut;
    const auto& D=R.Delivered;
    // A prepared-member handoff may have only a gathered root. Preserve it
    // verbatim and never fabricate a cut, waste, actor or transfer event.
    if (D.Kind==Kind::Gathered)
        return R.Rack.Id && QM::ValidItemHistory(D) && D.World==B.World && D.Material==B.Material &&
            D.Place==B.StockTile && D.Facts.LengthMm && D.Facts.MassGrams && !R.LossGrams &&
            S==QM::ItemHistory{} && M==QM::ItemHistory{} && O==QM::ItemHistory{};
    const std::array History{S,M,O,D};
    for (const auto& H : History)
        if (H.World!=B.World || !QM::ValidItemHistory(H)) return false;
    if (S.Kind!=Kind::Gathered || M.Kind!=Kind::Crafted || O.Kind!=Kind::Crafted ||
        M.Count!=1 || O.Count!=1 || M.Parents[0]!=QM::ItemRef{S.Item,S.History} ||
        M.Parents[0]!=O.Parents[0] || !M.Context || M.Context!=O.Context || M.Item==O.Item ||
        D.Kind!=Kind::Transferred || D.Parents[0]!=QM::ItemRef{M.Item,M.History} ||
        D.Place!=B.StockTile || !D.Context || D.Material!=M.Material || M.Material!=B.Material ||
        !M.Facts.LengthMm || !M.Facts.MassGrams || !O.Facts.MassGrams ||
        R.LossGrams>S.Facts.MassGrams || S.Facts.MassGrams-R.LossGrams!=M.Facts.MassGrams+O.Facts.MassGrams)
        return false;
    return QM::TraceHistory(D,History,true).Status==QM::HistoryStatus::Complete &&
           QM::TraceHistory(O,History,true).Status==QM::HistoryStatus::Complete;
}

inline bool MatchesBay(const Repair& R,std::span<const Piece> Pieces)
{
    const auto& B=R.Site;
    if (!B.World || !B.Rules || !B.Site || !B.SiteVersion || !B.Assembly || !B.Slot ||
        !B.Neighbor || B.Slot==B.Neighbor || !B.StockTile || !B.SiteTile || !B.StockOwner ||
        !B.Owner || !B.DefinitionVersion || B.Socket>=4 || B.OpenSocket>=4 || B.OpenSocket==B.Socket)
        return false;
    const Piece* Base=nullptr;
    const Piece* Fitted=nullptr;
    unsigned Posts=0;
    for (const auto& P : Pieces)
    {
        if (P.Id==B.Masonry && P.Kind==6) Base=&P; // Foundation
        if (P.Base!=B.Masonry) continue;
        if (P.Kind==15 && ((P.Id==B.Left && P.Socket==B.Socket) ||
            (P.Id==B.Right && P.Socket==(B.Socket+3)%4))) Posts|=1u<<P.Socket;
        if (P.Kind!=16) continue; // Beam
        if (P.Socket==B.OpenSocket) return false;
        if (P.Socket==B.Socket)
        {
            if (Fitted) return false;
            Fitted=&P;
        }
    }
    if (!Base || !HomePhysics::BeamBearing(Posts,B.Socket)) return false;
    if (!R.Accepted.Operation) return !Fitted;
    return Fitted && Fitted->Id==R.Accepted.PieceId && Fitted->Builder==R.Accepted.Builder &&
           Fitted->Turn==(Base->Turn+B.Socket*6)%24 && !Fitted->Active;
}

inline bool Consistent(const Repair& R)
{
    const auto& B=R.Site;
    if (!ValidChain(R) || !QM::ValidMemberStack(R.Stock) || !QM::ValidInstalledSet(R.Installed) ||
        R.Stock.World!=B.World || R.Stock.Id!=B.Stack || R.Stock.Material!=B.Material ||
        R.Installed.World!=B.World || R.Installed.Assembly!=B.Assembly) return false;
    if (R.Rack.Id)
    {
        if (!QM::ValidMemberStack(R.Rack) || R.Rack.World!=B.World || R.Rack.Material!=B.Material ||
            R.Rack.Id==R.Stock.Id || R.Rack.Revision<2) return false;
        for (std::size_t I=0; I<R.Rack.Count; ++I)
        {
            const auto Ref=R.Rack.Members[I].Ref;
            if (Ref.Item==R.Delivered.Item || Ref.History==R.Delivered.History ||
                Ref.Item==R.Offcut.Item || Ref.Item==R.Source.Item) return false;
            for (std::size_t J=0; J<R.Stock.Count; ++J)
                if (Ref.Item==R.Stock.Members[J].Ref.Item || Ref.History==R.Stock.Members[J].Ref.History) return false;
            for (std::size_t J=0; J<R.Installed.Count; ++J)
                if (Ref.Item==R.Installed.Members[J].Ref.Item || Ref.History==R.Installed.Members[J].Ref.History)
                    return false;
        }
    }
    else if (R.Rack!=QM::MemberStack{}) return false;
    bool Loose=false;
    for (std::size_t I=0; I<R.Stock.Count; ++I)
    {
        const auto Ref=R.Stock.Members[I].Ref;
        if (Ref.Item==R.Delivered.Item && Ref.History==R.Delivered.History) Loose=true;
        else if (Ref.Item==R.Delivered.Item || Ref.History==R.Delivered.History ||
                 Ref.Item==R.Offcut.Item || Ref.Item==R.Source.Item) return false;
    }
    for (std::size_t I=0; I<R.Installed.Count; ++I)
    {
        const auto& M=R.Installed.Members[I];
        if (M.Slot==B.Neighbor || (!R.Accepted.Operation && (M.Slot==B.Slot || M.Ref.Item==R.Delivered.Item)))
            return false;
        for (std::size_t J=0; J<R.Stock.Count; ++J)
            if (M.Ref.Item==R.Stock.Members[J].Ref.Item || M.Ref.History==R.Stock.Members[J].Ref.History) return false;
    }
    const auto& A=R.Accepted;
    if (!A.Operation) return Loose && A==Intent{} && R.Event==QM::ItemHistory{};
    const auto& E=R.Event;
    const std::array History{R.Source,R.Shaped,R.Offcut,R.Delivered,E};
    return !Loose && A.Operation!=R.Delivered.Context && E.Kind==QM::HistoryKind::Installed &&
        A.Item==E.Item && E.Item==R.Delivered.Item && A.History==R.Delivered.History &&
        E.Parents[0]==QM::ItemRef{A.Item,A.History} && A.Actor==E.Actor && E.Place==B.SiteTile &&
        QM::ValidInstallationReceipt(R.Receipt()) &&
        QM::TraceHistory(E,History,true).Status==QM::HistoryStatus::Complete;
}

// Call after First Companion's world check and a fresh Fellowship permission
// check. The reply is a projection, never an instruction to apply old stock.
struct Reply
{
    Result Status=Result::Denied;
    Key Operation=0,Item=0,Revision=0,Remaining=0,Event=0;
    Guid PieceId{};
};
inline Reply Rejoin(const Repair& Durable,const Bay& Target,const Intent& Request,bool Allowed)
{
    if (!Allowed) return {};
    if (Target!=Durable.Site || !Consistent(Durable)) return {Result::Conflict};
    if (!Request.Operation || Request.Operation!=Durable.Accepted.Operation) return {Result::Stale};
    if (Request!=Durable.Accepted) return {Result::Conflict};
    if (QM::ReadInstallationReceipt(Durable.Receipt(),Durable.Stock,Durable.Installed,true,true)
        !=QM::InstallationReadback::Exact) return {Result::Conflict};
    return {Result::Replay,Request.Operation,Request.Item,Durable.Installed.Revision,
            Durable.Stock.Count+Durable.Rack.Count,Durable.Event.History,Request.PieceId};
}

// Inputs are authoritative snapshots, not client claims. Only Core may publish
// the staged pair. A replay yields no writable candidate.
inline Result StageRepair(const Repair& Old,const Bay& Target,const Intent& Request,
                          const Mark& Before,const Mark& After,QM::InstallationAccess Access,
                          bool HomeAdmitted,Key EventId,Key Sequence,Repair& Out)
{
    if (!Access.Authorized) return Result::Denied;
    if (Target!=Old.Site || Before.Land!=After.Land) return Result::DifferentWorld;
    if (Old.Accepted.Operation) return Rejoin(Old,Target,Request,true).Status;
    if (!HomeAdmitted) return Result::Denied;
    if (Request.StockRevision!=Old.Stock.Revision || Request.SiteRevision!=Old.Installed.Revision ||
        Request.Item!=Old.Delivered.Item || Request.History!=Old.Delivered.History) return Result::Stale;
    std::vector<Piece> Previous,Next;
    if (!Consistent(Old) || !Request.Operation || ReadHomes(Before,Previous)!=Result::Ready ||
        ReadHomes(After,Next)!=Result::Ready || !MatchesBay(Old,Previous) ||
        Next.size()!=Previous.size()+1 ||
        !std::equal(Previous.begin(),Previous.end(),Next.begin()) || Next.back().Id!=Request.PieceId)
        return Result::Conflict;
    QM::InstallationOrder Order{Target.World,Target.Assembly,Request.SiteRevision,Request.StockRevision,
                                Target.Slot,EventId,Sequence,Target.SiteTile,Request.Actor};
    const auto Pick=QM::PickMembers(Old.Stock,{&Request.Item,1},true);
    const auto Plan=QM::InstallMember(Old.Stock,Old.Installed,Pick,Old.Delivered,Order,Access);
    if (Plan.Status==QM::PackResult::Denied) return Result::Denied;
    const auto Receipt=QM::MakeInstallationReceipt(Plan,Order,Request.Operation,true);
    if (!QM::ValidInstallationReceipt(Receipt)) return Result::Conflict;
    Repair Candidate=Old;
    Candidate.Accepted=Request;
    Candidate.Stock=Receipt.Stack;
    Candidate.Installed=Receipt.Assembly;
    Candidate.Event=Receipt.Event;
    if (!Consistent(Candidate) || !MatchesBay(Candidate,Next)) return Result::Conflict;
    Out=Candidate;
    return Result::Ready;
}
}
