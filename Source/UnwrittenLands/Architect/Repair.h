#pragma once
#include "Beam.h"

namespace Architect
{
// Continuum's read-only projection of a Homestead v1 piece, or the equivalent
// native view. Socket bits alone cannot prove the same two supports survived.
template<class Piece>
Point Position(const Piece& P) { return {P.At[0],P.At[1],P.At[2]}; }

template<class Pieces>
Block Anchors(const Survey& S,const Pieces& Homes,Id Installed={},int AcrossMm=0)
{
    if (S.Socket>=4 || S.OpenSocket>=4 || S.OpenSocket==S.Socket) return Block::Stale;
    unsigned Posts=0;
    bool Found=false,Beam=false;
    for (const auto& P : Homes)
    {
        if (P.Id==S.Masonry)
        {
            if (Found || P.Kind!=6 || P.Turn>=24 || (P.Turn+6*S.Socket)%24!=unsigned(S.Datum.Turn) ||
                !Same(Position(P),S.Datum.Base)) return Block::Stale;
            Found=true;
        }
        if (P.Id==S.Left || P.Id==S.Right)
        {
            const bool Positive=P.Id==S.Left;
            const auto Socket=Positive ? S.Socket : (S.Socket+3)%4;
            if (P.Kind!=15 || P.Base!=S.Masonry || P.Socket!=Socket || (Posts&(1u<<Socket)) ||
                P.Turn!=(S.Datum.Turn+(Positive ? 0 : 18))%24 ||
                !Same(Position(P),S.Datum.Local(Edge,Positive ? Edge : -Edge,0))) return Block::Stale;
            Posts|=1u<<Socket;
        }
        if (P.Kind!=16 || P.Base!=S.Masonry) continue;
        if (P.Socket==S.OpenSocket) return Block::Stale;
        if (P.Socket!=S.Socket) continue;
        if (Beam || Installed==Id{} || P.Id!=Installed) return Block::Collision;
        if (P.Turn!=S.Datum.Turn || P.Active || !Same(Position(P),S.Datum.Member({S.Stock,AcrossMm},S.Seats.Left.Top)))
            return Block::Stale;
        Beam=true;
    }
    if (!Found || Beam!=(Installed!=Id{})) return Block::Stale;
    return HomePhysics::BeamBearing(Posts,S.Socket) ? Block::Clear : Block::Post;
}

// Homestead's transient, measured view. HomeSave v1 carries the pose but
// omits these dimensions. Check the live geometry before encoding it and
// the rehydrated geometry before realizing a restored ledger.
struct MeasuredPiece
{
    Architect::Id Id,Base;
    std::array<double,3> At;
    int Kind,Turn;
    unsigned Socket;
    bool Active;
    Timber Member{};
    int AcrossMm=0,SeatDropMm=0,CurbMm=0;
};

template<class Pieces>
bool MatchesInstalled(const Survey& S,const Pieces& Homes,Id Installed,int AcrossMm)
{
    if (Installed==Id{} || !Valid(S.Seats.Left) || S.Seats.Right.Top!=S.Seats.Left.Top ||
        S.Stock.Depth<=0 || S.Stock.Depth>200 || S.Datum.Turn<0 || S.Datum.Turn>=24 ||
        Anchors(S,Homes,Installed,AcrossMm)!=Block::Clear) return false;
    const int Drop=BearingHeight-S.Seats.Left.Top;
    const int Curb=S.Stock.Depth-Drop;
    if (Curb<=0) return false;
    unsigned Posts=0;
    bool Roof=false;
    for (const auto& P : Homes)
    {
        if (P.Id==Installed && (P.Member!=S.Stock || P.AcrossMm!=AcrossMm || P.SeatDropMm!=Drop))
            return false;
        if (P.Base!=S.Masonry) continue;
        if (P.Kind==10)
        {
            if (Roof || P.Active || P.CurbMm!=Curb || P.Socket!=S.Socket || P.Turn!=S.Datum.Turn ||
                !Same(Position(P),S.Datum.Local(0,0,BearingHeight))) return false;
            Roof=true;
        }
        if (P.Kind==15)
        {
            if (P.Active || P.Socket>=4 || (Posts&(1u<<P.Socket))) return false;
            auto Corner=S.Datum;
            Corner.Turn=(S.Datum.Turn+6*int((P.Socket+4-S.Socket)%4))%24;
            if (P.Turn!=Corner.Turn || !Same(Position(P),Corner.Local(Edge,Edge,0))) return false;
            Posts|=1u<<P.Socket;
        }
    }
    return !Roof || RoofHolds(0,Posts,Curb);
}

// Called on fresh, authenticated snapshots before Core takes a claim. Does
// not issue a grant, debit anything or publish HomeData. An accepted operation
// must be resolved via Continuum::Rejoin before taking this path.
template<class Repair,class Command,class Pieces,class Clearance>
Block Review(const Intent& I,const Survey& Live,const Repair& R,const Command& A,
             const Pieces& Homes,bool Allowed,Clearance&& Test)
{
    if (!Allowed) return Block::Rights;
    const auto& D=R.Delivered;
    if (Live!=I.Seen || !SameBay(Live,R.Site) || R.Accepted.Operation ||
        !A.Operation || A.Operation==D.Context || !A.Actor || A.Actor!=Live.Owner ||
        A.PieceId==Id{} || A.Builder==Id{} ||
        A.StockRevision!=R.Stock.Revision || A.StockRevision!=Live.StockRevision ||
        A.SiteRevision!=R.Installed.Revision || A.SiteRevision!=Live.SiteRevision ||
        D.World!=Live.World || D.Place!=Live.StockTile || D.Actor!=Live.StockOwner ||
        D.Material!=Live.Material || D.Kind!=QM::HistoryKind::Transferred ||
        A.Item!=D.Item || A.History!=D.History || Live.Delivered!=QM::ItemRef{A.Item,A.History} ||
        R.Stock.Id!=Live.Stack || R.Stock.World!=Live.World || R.Stock.Material!=Live.Material ||
        R.Installed.Assembly!=Live.Assembly || R.Installed.World!=Live.World ||
        !QM::ValidItemHistory(D) || !QM::ValidInstalledSet(R.Installed) ||
        !QM::ValidMemberStack(R.Stock) || !QM::ValidItemHistory(R.Shaped) ||
        R.Shaped.Item!=A.Item || R.Shaped.Material!=Live.Material || R.Shaped.World!=Live.World ||
        D.Parents[0]!=QM::ItemRef{A.Item,R.Shaped.History} ||
        !(R.Shaped.Facts.Known&QM::KnownLength) || Live.Stock.Length<=0 ||
        R.Shaped.Facts.LengthMm!=Key(Live.Stock.Length) ||
        QM::PickMembers(R.Stock,{&A.Item,1},true).Items[0]!=Live.Delivered) return Block::Stale;
    for (std::size_t J=0; J<R.Installed.Count; ++J)
    {
        const auto& M=R.Installed.Members[J];
        if (M.Ref.Item==A.Item || M.Slot==Live.Slot || M.Slot==Live.Neighbor) return Block::Collision;
    }
    for (const auto& P : Homes) if (P.Id==A.PieceId) return Block::Stale;
    if (auto B=Anchors(Live,Homes); B!=Block::Clear) return B;
    return Inspect(I,Live,(1u<<Live.Socket)|(1u<<((Live.Socket+3)%4)),Test).Fit.Reason;
}

// Validate the exact staged bytes after Homestead has accepted the proposal.
// Only an append is permitted, including across a retry or a lost acknowledgement.
template<class Pieces,class Command>
bool Appended(const Survey& S,const Command& A,const Pieces& Before,const Pieces& After,int AcrossMm=0)
{
    const Pose Actual{S.Stock,AcrossMm};
    return Inspect({S,Actual},S,15,[](Pose){return Block::Clear;}).Fit.Ready() &&
        A.PieceId!=Id{} && A.Builder!=Id{} && Anchors(S,Before)==Block::Clear &&
        After.size()==Before.size()+1 && std::equal(Before.begin(),Before.end(),After.begin()) &&
        After.back().Id==A.PieceId && After.back().Builder==A.Builder &&
        Anchors(S,After,A.PieceId,AcrossMm)==Block::Clear;
}
}
