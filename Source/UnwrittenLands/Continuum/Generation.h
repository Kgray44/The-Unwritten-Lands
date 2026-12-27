#pragma once

#include "Repair.h"

namespace Continuum
{
// V1 is one immutable Core generation. Keep the original SaveGameToMemory
// bytes together with the two regional changes. No loose stock side file,
// practice bank import, filesystem access, world mutation or client writer.
constexpr std::size_t MaxBytes=65536;
constexpr Word Magic=0x47434c55u; // ULCG
constexpr Word SingleStack=1, RackAndSite=2;

struct Generation
{
    Key Number=0;
    Buffer Waymark;
    Repair Mill;
    Buffer Camp; // optional bounded record, validated by its owning adapters
    bool operator==(const Generation&) const = default;
};

inline void PutBay(Writer& W,const Bay& B)
{
    for (Key V : {B.World,B.Rules,B.Site,B.SiteVersion,B.Assembly,B.Slot,B.Neighbor,B.StockTile,
                  B.SiteTile,B.Stack,B.StockOwner,B.Owner,B.Material,B.DefinitionVersion}) W.Put(V);
    W.Id(B.Masonry); W.Id(B.Left); W.Id(B.Right);
    W.Put(B.Socket,1); W.Put(B.OpenSocket,1);
}
inline Bay GetBay(Reader& R)
{
    return {R.Get(),R.Get(),R.Get(),R.Get(),R.Get(),R.Get(),R.Get(),R.Get(),
            R.Get(),R.Get(),R.Get(),R.Get(),R.Get(),R.Get(),R.Id(),R.Id(),R.Id(),Byte(R.Get(1)),Byte(R.Get(1))};
}

inline void PutRepair(Writer& W,const Repair& R)
{
    PutBay(W,R.Site);
    const bool PreparedOnly=R.Delivered.Kind==QM::HistoryKind::Gathered;
    if (R.Rack.Id)
    {
        W.Add(QM::EncodeMemberStack(R.Rack));
        W.Put(PreparedOnly,1);
    }
    if (!PreparedOnly)
        for (auto* H : {&R.Source,&R.Shaped,&R.Offcut}) W.Add(QM::EncodeItemHistory(*H));
    W.Add(QM::EncodeItemHistory(R.Delivered));
    W.Put(R.LossGrams);
    const auto& A=R.Accepted;
    W.Put(A.Operation);
    if (A.Operation)
    {
        W.Id(A.PieceId); W.Id(A.Builder);
        W.Add(QM::EncodeInstallationReceipt(R.Receipt()));
    }
    else
    {
        W.Add(QM::EncodeMemberStack(R.Stock));
        W.Add(QM::EncodeInstalledSet(R.Installed));
    }
}

inline Result GetRepair(Reader& In,Word Format,const Bay& Target,Repair& R)
{
    R.Site=GetBay(In);
    if (!In.Good) return Result::Damaged;
    if (R.Site!=Target) return Result::DifferentWorld;
    bool PreparedOnly=false;
    if (Format==RackAndSite)
    {
        if (!QM::DecodeMemberStack(In.Take(QM::MemberStackBytes),Target.World,R.Rack)) return Result::Damaged;
        const auto Mode=In.Get(1);
        if (Mode>1) return Result::Future;
        PreparedOnly=Mode==1;
    }
    if (!PreparedOnly)
        for (auto* H : {&R.Source,&R.Shaped,&R.Offcut})
            if (!QM::DecodeItemHistory(In.Take(QM::ItemHistoryBytes),Target.World,*H)) return Result::Damaged;
    if (!QM::DecodeItemHistory(In.Take(QM::ItemHistoryBytes),Target.World,R.Delivered)) return Result::Damaged;
    R.LossGrams=In.Get();
    auto& A=R.Accepted;
    A.Operation=In.Get();
    if (A.Operation)
    {
        A.PieceId=In.Id(); A.Builder=In.Id();
        QM::InstallationReceipt Saved;
        if (!QM::DecodeInstallationReceipt(In.Take(QM::InstallationReceiptBytes),Target.World,Saved) ||
            Saved.Transaction!=A.Operation || Saved.Slot!=Target.Slot) return Result::Damaged;
        R.Stock=Saved.Stack; R.Installed=Saved.Assembly; R.Event=Saved.Event;
        A.SiteRevision=Saved.BeforeAssembly; A.StockRevision=Saved.BeforeStack;
        A.Item=Saved.Event.Item; A.History=Saved.Event.Parents[0].History; A.Actor=Saved.Event.Actor;
    }
    else if (!QM::DecodeMemberStack(In.Take(QM::MemberStackBytes),Target.World,R.Stock) ||
             !QM::DecodeInstalledSet(In.Take(QM::InstalledSetBytes),Target.World,R.Installed))
        return Result::Damaged;
    return In.Good && Consistent(R) ? Result::Ready : Result::Damaged;
}

// Host.ReadMark must decode the actual supplied bytes (LoadGameFromMemory,
// Cast<UWaymark>, Project), never project the live island. ValidateCamp is a
// read-only preflight, including content availability. No live ticket spend.
template<class Adapter>
Result Validate(const Generation& G,const Identity& Expected,const Bay& Target,const Adapter& Host)
{
    if (!G.Number || G.Waymark.empty() || G.Waymark.size()>MaxBytes || G.Camp.size()>MaxBytes)
        return Result::Damaged;
    Mark Staged;
    if (auto Code=Host.ReadMark(Bytes(G.Waymark),Staged); Code!=Result::Ready) return Code;
    if (auto Code=CheckLand(Staged.Land,Expected); Code!=Result::Ready) return Code;
    if (G.Mill.Site!=Target) return Result::DifferentWorld;
    std::vector<Piece> Homes;
    if (auto Code=ReadHomes(Staged,Homes); Code!=Result::Ready) return Code;
    if (!Consistent(G.Mill) || !MatchesBay(G.Mill,Homes)) return Result::Damaged;
    return Host.ValidateCamp(Bytes(G.Camp),G.Mill,Homes);
}

template<class Adapter>
Result Seal(const Generation& G,const Identity& Expected,const Bay& Target,const Adapter& Host,Buffer& Out)
{
    if (G.Waymark.size()>MaxBytes || G.Camp.size()>MaxBytes) return Result::Full;
    if (auto Code=Validate(G,Expected,Target,Host); Code!=Result::Ready) return Code;
    Writer W;
    W.Put(Magic,4); W.Put(G.Mill.Rack.Id ? RackAndSite : SingleStack,4); W.Put(G.Number);
    W.Put(G.Waymark.size(),4); W.Put(G.Camp.size(),4);
    PutRepair(W,G.Mill);
    if (W.Data.size()+G.Waymark.size()+G.Camp.size()+4>MaxBytes) return Result::Full;
    W.Add(G.Waymark); W.Add(G.Camp);
    W.Put(Checksum(W.Data),4);
    Out=std::move(W.Data);
    return Result::Ready;
}

template<class Adapter>
Result Open(Bytes Data,Key Number,const Identity& Expected,const Bay& Target,const Adapter& Host,Generation& Out)
{
    if (Data.size()<28 || Data.size()>MaxBytes) return Result::Damaged;
    Reader In{Data.first(Data.size()-4)};
    if (In.U32()!=Magic) return Result::Damaged;
    const Word Format=In.U32();
    if (Format!=SingleStack && Format!=RackAndSite) return Result::Future;
    if (Reader{Data.last(4)}.U32()!=Checksum(Data.first(Data.size()-4))) return Result::Damaged;
    Generation G;
    G.Number=In.Get();
    if (!Number || Number!=G.Number) return Result::Conflict;
    const Word MarkSize=In.U32(), CampSize=In.U32();
    if (auto Code=GetRepair(In,Format,Target,G.Mill); Code!=Result::Ready) return Code;
    const Bytes Native=In.Take(MarkSize), Extra=In.Take(CampSize);
    if (!In.End()) return Result::Damaged;
    G.Waymark.assign(Native.begin(),Native.end());
    G.Camp.assign(Extra.begin(),Extra.end());
    if (auto Code=Validate(G,Expected,Target,Host); Code!=Result::Ready) return Code;
    Out=std::move(G);
    return Result::Ready;
}

// Called under Core's exclusive save authority. The store owns an unpublished
// temporary file, flush and readback. Promote must atomically expose it only
// if Previous is still current. A failed attempt cannot replace any slot.
template<class Adapter,class Store>
Result Publish(const Generation& Candidate,Key Previous,const Identity& Expected,
               const Bay& Target,const Adapter& Host,Store& Storage)
{
    if (!Candidate.Number || Candidate.Number-1!=Previous) return Result::Stale;
    Buffer Image,Readback;
    if (auto Code=Seal(Candidate,Expected,Target,Host,Image); Code!=Result::Ready) return Code;
    if (!Storage.StageAndFlush(Image)) return Result::Full;
    if (!Storage.ReadStaged(Readback) || Readback!=Image) return Result::Damaged;
    Generation Verified;
    if (auto Code=Open(Readback,Candidate.Number,Expected,Target,Host,Verified); Code!=Result::Ready) return Code;
    if (Verified!=Candidate) return Result::Damaged;
    return Storage.Promote(Previous,Candidate.Number);
}

// On the host after AHorizonController::ServerReady_Implementation.
// Recheck the live island against the durable bytes at reply time. A blueprint,
// another PIE world, a pre-travel ClientReady or a revoked grant cannot replay.
template<class Controller,class Island,class Adapter>
Reply CompanionReceipt(const Controller& Peer,const Island& Live,const Generation& Durable,
                       const Bay& Target,const Intent& Request,bool MayInspect,const Adapter& Host)
{
    if (!MayInspect || !Peer.HasAuthority() || !Live.HasAuthority() || !Peer.ClientReady ||
        !Live.Ready || !Peer.GetWorld() || Peer.GetWorld()!=Live.GetWorld()) return {};
    Mark Saved;
    if (!Durable.Number || Host.ReadMark(Bytes(Durable.Waymark),Saved)!=Result::Ready)
        return {Result::Damaged};
    const auto& Id=Live.WorldId;
    if (Saved.Land.World!=Guid{Id.A,Id.B,Id.C,Id.D} ||
        Live.AuthoredRevision!=Saved.Land.Authored || Live.Digest!=Saved.Land.Terrain ||
        Live.Recipe.ForestVersion!=Saved.Land.Forest || Live.Recipe.BankEdition!=Saved.Land.Bank ||
        Live.Recipe.Seed!=Saved.Land.Seed || Live.Recipe.Version!=Saved.Land.Version ||
        Live.Recipe.Radius!=Saved.Land.Radius || Live.Recipe.Relief!=Saved.Land.Relief)
        return {Result::DifferentWorld};
    return Rejoin(Durable.Mill,Target,Request,true);
}

// Core passes published immutable names only. A damaged newest generation
// permits an explicit last-good preview. Never commit over either source.
struct Published { Key Number; Bytes Data; };
template<class Adapter>
Result Recover(Published Newest,Published Earlier,bool AllowEarlier,const Identity& Expected,
               const Bay& Target,const Adapter& Host,Generation& Out)
{
    auto Code=Open(Newest.Data,Newest.Number,Expected,Target,Host,Out);
    if (Code!=Result::Damaged || !AllowEarlier || !Earlier.Number || Earlier.Number>=Newest.Number)
        return Code;
    return Open(Earlier.Data,Earlier.Number,Expected,Target,Host,Out);
}
}
