#pragma once
#include "FirstDelivery.h"
#include "InstallationReceipt.h"
#include "MaterialClaims.h"

namespace Quartermaster
{
// Projection of Echoes' bay and Keystone's definition. Core also binds the
// actual anchors, builder and piece identity in the accepted world edit.
struct BeamBay
{
    std::uint64_t World=0,Rules=0,Site=0,SiteVersion=0,Assembly=0,Slot=0,Neighbor=0;
    std::uint64_t StockTile=0,SiteTile=0,Stack=0,StockOwner=0,Owner=0,Material=0,DefinitionVersion=0;
    bool operator==(const BeamBay&) const = default;
};
struct BeamOffer
{
    BeamBay Bay{};
    std::uint64_t Operation=0,Rack=0,RackRevision=0,StockRevision=0;
    ItemRef Prepared{};
    bool operator==(const BeamOffer&) const = default;
};
struct BeamConsent
{
    std::uint64_t Giver=0,Receiver=0;
    bool Authorized=false,InReach=false,Accepted=false,Capacity=false,FreshIds=false;
};
// A transferred history alone has no bay or recipient. Resolve this pair
// from Core's accepted operation before offering the delivered piece.
struct BeamArrival : ItemHistory
{
    BeamOffer Accepted{};
};
struct BeamDelivery
{
    MemberStack Rack{},Stock{};
    BeamArrival Delivered{};
};
namespace BeamDetail
{
inline bool ValidTarget(const BeamBay& B)
{
    return B.World && B.Rules && B.Site && B.SiteVersion && B.Assembly && B.Slot && B.Neighbor &&
        B.Slot!=B.Neighbor && B.StockTile && B.SiteTile && B.Stack && B.StockOwner && B.Owner &&
        B.Material && B.DefinitionVersion;
}
inline bool Present(const MemberStack& S,std::uint64_t Item,std::uint64_t History)
{
    for (std::size_t I=0; I<S.Count; ++I)
        if (S.Members[I].Ref.Item==Item || S.Members[I].Ref.History==History) return true;
    return false;
}
inline bool Separate(const MemberStack& Rack,const MemberStack& Stock,const InstalledSet& Frame)
{
    if (!ValidMemberStack(Rack) || !ValidMemberStack(Stock) || !ValidInstalledSet(Frame) ||
        Rack.Id==Stock.Id || Rack.World!=Stock.World || Frame.World!=Stock.World) return false;
    for (std::size_t I=0; I<Rack.Count; ++I)
    {
        const auto R=Rack.Members[I].Ref;
        if (Present(Stock,R.Item,R.History)) return false;
    }
    for (std::size_t I=0; I<Frame.Count; ++I)
    {
        const auto R=Frame.Members[I].Ref;
        if (Present(Stock,R.Item,R.History) || Present(Rack,R.Item,R.History)) return false;
    }
    return true;
}
inline bool Open(const BeamBay& Bay,const InstalledSet& Frame)
{
    if (!ValidTarget(Bay) || !ValidInstalledSet(Frame) ||
        Frame.World!=Bay.World || Frame.Assembly!=Bay.Assembly) return false;
    for (std::size_t I=0; I<Frame.Count; ++I)
        if (Frame.Members[I].Slot==Bay.Slot || Frame.Members[I].Slot==Bay.Neighbor) return false;
    return true;
}
}

// Only Offer is an intent. The host supplies live access, identities and
// snapshots. Discard an uncommitted output on disconnect.
inline Result StageBeamDelivery(const BeamBay& Target,const MemberStack& Rack,const MemberStack& Stock,
    const InstalledSet& Frame,const ItemHistory& Prepared,const BeamOffer& Offer,BeamConsent Consent,
    std::uint64_t Event,std::uint64_t Sequence,BeamDelivery& Out)
{
    using namespace BeamDetail;
    if (!Consent.Authorized || !Consent.Accepted || !Consent.InReach || !Consent.FreshIds ||
        Consent.Giver!=Target.StockOwner || Consent.Receiver!=Target.Owner) return Result::Denied;
    if (!Consent.Capacity) return Result::Blocked;
    if (Target!=Offer.Bay || Rack.Id!=Offer.Rack || Stock.Id!=Target.Stack ||
        Rack.Revision!=Offer.RackRevision || Stock.Revision!=Offer.StockRevision ||
        Offer.Prepared!=ItemRef{Prepared.Item,Prepared.History}) return Result::Stale;
    if (!Open(Target,Frame) || !Separate(Rack,Stock,Frame) || !Offer.Operation ||
        !ValidItemHistory(Prepared) || Prepared.Kind!=HistoryKind::Crafted ||
        Prepared.World!=Target.World || Prepared.Material!=Target.Material ||
        Stock.Material!=Target.Material || Sequence<=Prepared.Sequence ||
        Present(Rack,0,Event) || Present(Stock,0,Event)) return Result::Invalid;
    for (std::size_t I=0; I<Frame.Count; ++I)
        if (Frame.Members[I].Ref.History==Event) return Result::Conflict;
    const auto Choice=PickMembers(Rack,{&Prepared.Item,1},true);
    if (Choice.Items[0]!=Offer.Prepared) return Result::Denied;
    auto Move=MoveMembers(Rack,Stock,Choice,Stock.Revision,true,true,true);
    if (Move.Status!=PackResult::Ready) return Result::Blocked;
    ItemHistory H{Target.World,Event,Prepared.Item,Target.Material,Sequence,Target.StockTile,
                  0,Consent.Giver,HistoryKind::Transferred,1};
    H.Parents[0]=Offer.Prepared;
    H.Context=Offer.Operation;
    if (!ValidItemHistory(H)) return Result::Invalid;
    for (std::size_t I=0; I<Move.Destination.Count; ++I)
        if (Move.Destination.Members[I].Ref==Offer.Prepared)
            Move.Destination.Members[I].Ref.History=Event;
    Out={Move.Source,Move.Destination,{H,Offer}};
    return Result::Applied;
}

struct BeamFit
{
    BeamBay Bay{};
    std::uint64_t Operation=0,Actor=0,StockRevision=0,AssemblyRevision=0,ClaimRevision=0;
    ItemRef Member{};
    bool operator==(const BeamFit&) const = default;
};
struct BeamHold
{
    BeamFit Intent{};
    Segment Whole{};
    std::uint64_t Expires=0;
    bool operator==(const BeamHold&) const = default;
};

namespace BeamDetail
{
inline bool Matches(const BeamFit& Fit,const ItemHistory& H)
{
    const auto& B=Fit.Bay;
    return ValidTarget(B) && Fit.Actor==B.Owner && Fit.Operation && Fit.Operation!=H.Context &&
        H.Context && ValidItemHistory(H) && H.Kind==HistoryKind::Transferred && H.World==B.World &&
        H.Actor==B.StockOwner && H.Place==B.StockTile && H.Material==B.Material &&
        Fit.Member==ItemRef{H.Item,H.History};
}
inline bool Bound(const BeamFit& Fit,const BeamArrival& Arrival)
{
    const auto& Offer=Arrival.Accepted;
    return Offer.Bay==Fit.Bay && Offer.Operation==Arrival.Context &&
           Offer.Prepared==Arrival.Parents[0] && Offer.Rack && Offer.RackRevision &&
           Offer.StockRevision && Offer.StockRevision<Fit.StockRevision && Matches(Fit,Arrival);
}
inline bool Held(const MaterialClaims& Claims,const BeamHold& Hold,ClaimStatus Status)
{
    const auto& I=Hold.Intent;
    if (!ValidClaims(Claims) || Claims.World!=I.Bay.World || !Hold.Expires ||
        !HasLength(Hold.Whole) || Hold.Whole.Begin || Claims.Revision<=I.ClaimRevision) return false;
    for (const auto& C : Claims.Entries)
        if (C.Id==I.Operation)
            return C.Project==I.Bay.Site && C.Piece==I.Member.Item && C.Part==Hold.Whole && C.Status==Status;
    return false;
}
inline ClaimResult Advance(MaterialClaims& Claims,const BeamFit& I,ClaimStep Step,const StockPiece& Piece)
{
    if (Claims.Last.Sequence==UINT64_MAX) return ClaimResult::Invalid;
    ClaimOrder O{I.Bay.World,Claims.Last.Sequence+1,Claims.Revision,I.Bay.Site,I.Operation,Step};
    if (Step==ClaimStep::Reserve) { O.Piece=Piece.Id; O.Part={0,Piece.LengthMm}; }
    return UpdateClaims(Claims,O,{&Piece,1},true);
}
}

// Hold is the host's binding of an operation to its actor and bay. Claims
// own exclusivity across projects. No reservation changes the loose stock.
inline Result ReserveBeam(MaterialClaims& Claims,BeamHold& Hold,const BeamBay& Target,
    const BeamFit& I,const MemberStack& Stock,const InstalledSet& Frame,
    const BeamArrival& Delivered,const StockPiece& Piece,std::uint64_t Actor,
    std::uint64_t Now,std::uint64_t Expires,bool Authorized)
{
    using namespace BeamDetail;
    if (!Authorized || Actor!=I.Actor || Actor!=Target.Owner || !Piece.LocalAndAllowed ||
        Piece.Protected) return Result::Denied;
    if (Target!=I.Bay || I.StockRevision!=Stock.Revision || I.AssemblyRevision!=Frame.Revision ||
        Stock.Id!=Target.Stack || Stock.World!=Target.World || Stock.Material!=Target.Material)
        return Result::Stale;
    if (!Bound(I,Delivered)) return Result::Conflict;
    if (Piece.Id!=I.Member.Item || Piece.LengthMm<=0 ||
        !Open(Target,Frame) || !ValidMemberStack(Stock)) return Result::Invalid;
    if (Hold.Intent.Operation)
    {
        if (Hold.Intent!=I) return Result::Conflict;
        return Held(Claims,Hold,ClaimStatus::Reserved) && Now<Hold.Expires ?
            Result::Replay : Result::Stale;
    }
    if (Claims.Revision!=I.ClaimRevision || Expires<=Now) return Result::Stale;
    if (PickMembers(Stock,{&Piece.Id,1},true).Items[0]!=I.Member) return Result::Denied;
    if (Advance(Claims,I,ClaimStep::Reserve,Piece)!=ClaimResult::Applied) return Result::Blocked;
    Hold={I,{0,Piece.LengthMm},Expires};
    return Result::Applied;
}

// Release the exact retained hold on cancel, failed fit, disconnect or expiry.
inline Result ReleaseBeam(MaterialClaims& Claims,BeamHold& Hold,const BeamFit& I,bool Authorized)
{
    if (!Authorized) return Result::Denied;
    if (I!=Hold.Intent || !BeamDetail::Held(Claims,Hold,ClaimStatus::Reserved)) return Result::Stale;
    if (BeamDetail::Advance(Claims,I,ClaimStep::Release,{})!=ClaimResult::Applied) return Result::Invalid;
    Hold={};
    return Result::Applied;
}

struct BeamInstallation
{
    InstallationReceipt Receipt{};
    MaterialClaims Claims{};
};

// Core publishes this receipt, consumed claim and matching admitted HomeData
// together, clearing the transient hold. InstallMember owns the sole debit.
inline Result StageBeamInstall(const BeamBay& Target,const BeamHold& Hold,const BeamFit& I,
    const MaterialClaims& Claims,const StockPiece& Piece,const MemberStack& Rack,const MemberStack& Stock,
    const InstalledSet& Frame,const BeamArrival& Delivered,const InstallationOrder& Order,
    InstallationAccess Access,std::uint64_t Now,BeamInstallation& Out)
{
    using namespace BeamDetail;
    if (!Access.Authorized || !Access.Compatible || !Access.Local || !Access.HistoryFresh ||
        Order.Actor!=I.Actor || Piece.Protected || !Piece.LocalAndAllowed) return Result::Denied;
    if (I!=Hold.Intent || I.Bay!=Target || Order.Slot!=Target.Slot || Order.Place!=Target.SiteTile ||
        Order.World!=Target.World || Order.Assembly!=Target.Assembly || Stock.Id!=Target.Stack ||
        Order.StackRevision!=I.StockRevision || Order.AssemblyRevision!=I.AssemblyRevision ||
        Stock.Revision!=I.StockRevision || Frame.Revision!=I.AssemblyRevision ||
        Now>=Hold.Expires || !Held(Claims,Hold,ClaimStatus::Reserved)) return Result::Stale;
    if (!Bound(I,Delivered) || Rack.Id!=Delivered.Accepted.Rack ||
        Rack.Revision<=Delivered.Accepted.RackRevision || Rack.Material!=Target.Material ||
        Piece.Id!=I.Member.Item || Piece.LengthMm!=Hold.Whole.End ||
        !Separate(Rack,Stock,Frame) || !Open(Target,Frame) || Present(Rack,0,Order.History))
        return Result::Conflict;
    const auto Choice=PickMembers(Stock,{&I.Member.Item,1},true);
    if (Choice.Items[0]!=I.Member) return Result::Denied;
    const auto Plan=InstallMember(Stock,Frame,Choice,Delivered,Order,Access);
    if (Plan.Status!=PackResult::Ready) return Result::Blocked;
    const auto Receipt=MakeInstallationReceipt(Plan,Order,I.Operation,true);
    auto Staged=Claims;
    if (!ValidInstallationReceipt(Receipt) ||
        Advance(Staged,I,ClaimStep::Stage,Piece)!=ClaimResult::Applied ||
        Advance(Staged,I,ClaimStep::Consume,Piece)!=ClaimResult::Applied) return Result::Invalid;
    Out={Receipt,Staged};
    return Result::Applied;
}

// If Artisan supplied a physical pack graph, stage its same-ID support
// change in the same transaction. Rack and stock IDs identify member views,
// while From and To identify the actual local supports in that graph.
inline PackPlan StageBeamLoad(const PackGraph& G,const BeamDelivery& D,const ItemHistory& Prepared,
    std::uint64_t Revision,std::uint64_t From,std::uint64_t To,BeamConsent Consent)
{
    const auto& E=D.Delivered;
    const auto& B=E.Accepted.Bay;
    if (!Consent.Authorized || !Consent.Accepted || !Consent.InReach || !Consent.Capacity ||
        E.Actor!=Consent.Giver || Consent.Giver!=B.StockOwner || Consent.Receiver!=B.Owner)
        return {PackResult::Denied,G};
    if (!BeamDetail::ValidTarget(B) || E.World!=B.World || E.Material!=B.Material ||
        E.Accepted.Operation!=E.Context || E.Accepted.Prepared!=E.Parents[0] ||
        From!=B.StockTile || To!=B.SiteTile || D.Stock.Id!=B.Stack || D.Rack.Id!=E.Accepted.Rack ||
        D.Stock.Revision!=E.Accepted.StockRevision+1 || D.Rack.Revision!=E.Accepted.RackRevision+1)
        return {PackResult::Stale,G};
    if (ValidateGraph(G)!=PackResult::Ready || !ValidItemHistory(E) || !ValidItemHistory(Prepared) ||
        E.Kind!=HistoryKind::Transferred || Prepared.Kind!=HistoryKind::Crafted ||
        E.World!=Prepared.World || E.World!=G.World || E.Material!=Prepared.Material ||
        E.Parents[0]!=ItemRef{Prepared.Item,Prepared.History} ||
        !ValidMemberStack(D.Stock) || !ValidMemberStack(D.Rack) ||
        D.Stock.World!=G.World || D.Rack.World!=G.World ||
        BeamDetail::Present(D.Rack,E.Item,E.History) ||
        PickMembers(D.Stock,{&E.Item,1},true).Items[0]!=ItemRef{E.Item,E.History})
        return {PackResult::Invalid,G};
    const auto At=FindPack(G,E.Item);
    if (At==MaxPackNodes || G.Nodes[At].Parent!=From || G.Nodes[At].Container ||
        Prepared.Facts.MassGrams!=std::uint64_t(G.Nodes[At].Shell.MassGrams))
        return {PackResult::Stale,G};
    return MovePack(G,{G.World,Revision,E.Item,To,true,true,true});
}

// Remove precisely one leaf from the loose load when its installed parent
// takes over. The installation event retains its identity and provenance.
inline PackPlan StageFittedLoad(const PackGraph& G,const BeamInstallation& Plan,
    std::uint64_t Revision,std::uint64_t SupportId,bool Authorized)
{
    if (!Authorized) return {PackResult::Denied,G};
    const auto& R=Plan.Receipt;
    if (!ValidInstallationReceipt(R) || R.Event.Kind!=HistoryKind::Installed ||
        G.World!=R.World || ValidateGraph(G)!=PackResult::Ready || G.Revision==UINT64_MAX ||
        !ValidClaims(Plan.Claims) || Plan.Claims.World!=G.World ||
        Plan.Claims.Last.Step!=ClaimStep::Consume || Plan.Claims.Last.Id!=R.Transaction)
        return {PackResult::Invalid,G};
    if (std::none_of(Plan.Claims.Entries.begin(),Plan.Claims.Entries.end(),[&](const auto& C){
        return C.Id==R.Transaction && C.Piece==R.Event.Item && C.Status==ClaimStatus::Consumed;
    })) return {PackResult::Invalid,G};
    const auto At=FindPack(G,R.Event.Item);
    if (Revision!=G.Revision || SupportId!=R.Event.Place ||
        At==MaxPackNodes || G.Nodes[At].Parent!=SupportId)
        return {PackResult::Stale,G};
    if (G.Nodes[At].Container || G.Nodes[At].Pinned || SealedAncestor(G,SupportId))
        return {PackResult::Denied,G};
    auto Next=G;
    for (auto I=At+1; I<G.Count; ++I) Next.Nodes[I-1]=G.Nodes[I];
    Next.Nodes[--Next.Count]={};
    ++Next.Revision;
    return {PackResult::Ready,Next};
}

// A replay is a read, never a new grant. Only answer from Core's durable
// command binding and current authoritative, co-restored snapshots.
inline Result ReadBeamDelivery(const BeamOffer& Accepted,const BeamOffer& Request,
    const ItemHistory& Delivered,const MemberStack& Rack,const MemberStack& Stock,
    const InstalledSet& Frame,bool Durable,bool Authorized)
{
    if (!Durable || !Authorized) return Result::Denied;
    if (Accepted.Operation!=Request.Operation) return Result::Stale;
    const auto& B=Accepted.Bay;
    if (Accepted!=Request || !BeamDetail::ValidTarget(B) || !Accepted.Operation ||
        !ValidItemHistory(Delivered) || Delivered.Kind!=HistoryKind::Transferred ||
        Delivered.Context!=Accepted.Operation || Delivered.Parents[0]!=Accepted.Prepared ||
        Delivered.Actor!=B.StockOwner || Delivered.World!=B.World ||
        Delivered.Material!=B.Material || Delivered.Place!=B.StockTile ||
        !BeamDetail::Separate(Rack,Stock,Frame) || Frame.Assembly!=B.Assembly ||
        Stock.Id!=B.Stack || Stock.World!=B.World || Stock.Material!=B.Material ||
        Rack.Id!=Accepted.Rack || Rack.Material!=B.Material || Rack.Revision<=Accepted.RackRevision ||
        Stock.Revision<=Accepted.StockRevision ||
        BeamDetail::Present(Rack,Delivered.Item,Delivered.History)) return Result::Conflict;
    for (std::size_t J=0; J<Stock.Count; ++J)
        if (Stock.Members[J].Ref==ItemRef{Delivered.Item,Delivered.History}) return Result::Replay;
    return Result::Stale; // after installation read the successor receipt
}

inline Result ReadBeamInstall(const BeamOffer& Offer,const BeamFit& Accepted,const BeamFit& Request,
    const ItemHistory& Delivered,
    const InstallationReceipt& Receipt,const MemberStack& Rack,const MemberStack& Stock,
    const InstalledSet& Frame,bool Durable,bool Authorized)
{
    if (!Durable || !Authorized) return Result::Denied;
    if (Accepted.Operation!=Request.Operation) return Result::Stale;
    const auto& E=Receipt.Event;
    const auto& B=Accepted.Bay;
    if (Accepted!=Request || !BeamDetail::Matches(Accepted,Delivered) ||
        Offer.Bay!=B || Offer.Operation!=Delivered.Context || Offer.Prepared!=Delivered.Parents[0] ||
        Offer.Rack!=Rack.Id || Rack.Material!=B.Material || Rack.Revision<=Offer.RackRevision ||
        Accepted.StockRevision<=Offer.StockRevision ||
        Receipt.Transaction!=Accepted.Operation || Receipt.World!=B.World ||
        Receipt.BeforeStack!=Accepted.StockRevision || Receipt.BeforeAssembly!=Accepted.AssemblyRevision ||
        Receipt.Slot!=B.Slot || Frame.Assembly!=B.Assembly || Stock.Id!=B.Stack ||
        E.Kind!=HistoryKind::Installed || E.Actor!=Accepted.Actor || E.Place!=B.SiteTile ||
        E.Material!=B.Material || E.Parents[0]!=Accepted.Member || E.Sequence<=Delivered.Sequence ||
        !BeamDetail::Separate(Rack,Stock,Frame) ||
        ReadInstallationReceipt(Receipt,Stock,Frame,true,true)!=InstallationReadback::Exact)
        return Result::Conflict;
    for (std::size_t J=0; J<Frame.Count; ++J)
        if (Frame.Members[J].Slot==B.Neighbor) return Result::Conflict;
    return Result::Replay;
}

// Report the current parent, including for a lost delivery acknowledgement
// arriving after the repair. Missing or mixed records never authorize recovery.
enum class BeamHome { Unknown,GiverRack,StagingStack,Installed };
inline BeamHome LocateBeam(const BeamOffer& Offer,const MemberStack& Rack,const MemberStack& Stock,
    const InstalledSet& Frame,bool Authorized,const ItemHistory* Delivered=nullptr,
    const BeamFit* Accepted=nullptr,const InstallationReceipt* Receipt=nullptr)
{
    if (!Authorized) return BeamHome::Unknown;
    if (Accepted || Receipt)
    {
        if (Delivered && Accepted && Receipt &&
            ReadBeamInstall(Offer,*Accepted,*Accepted,*Delivered,*Receipt,Rack,Stock,Frame,true,true)==Result::Replay)
            return BeamHome::Installed;
        return BeamHome::Unknown;
    }
    if (Delivered)
        return ReadBeamDelivery(Offer,Offer,*Delivered,Rack,Stock,Frame,true,true)==Result::Replay ?
            BeamHome::StagingStack : BeamHome::Unknown;
    if (!BeamDetail::Separate(Rack,Stock,Frame) || !BeamDetail::Open(Offer.Bay,Frame) ||
        Rack.Id!=Offer.Rack || Rack.Material!=Offer.Bay.Material || Stock.Id!=Offer.Bay.Stack ||
        Rack.Revision!=Offer.RackRevision || Stock.Revision!=Offer.StockRevision)
        return BeamHome::Unknown;
    for (std::size_t J=0; J<Rack.Count; ++J)
        if (Rack.Members[J].Ref==Offer.Prepared) return BeamHome::GiverRack;
    return BeamHome::Unknown;
}
}
