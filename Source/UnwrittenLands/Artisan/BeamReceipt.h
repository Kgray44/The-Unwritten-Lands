#pragma once
#include "BeamCut.h"
#include "ArtisanRecords.h"
#include "../Quartermaster/LedgerQuery.h"

namespace Artisan
{
// This is a history record inside Core's publication. Reading an old cut never
// returns a graph to install over current ownership, even after transfer.
inline bool ValidBeamReceipt(const BeamReceipt& R)
{
    using namespace Quartermaster;
    const auto& I=R.Intent;
    const auto& B=R.Survey.Wood;
    const auto& P=R.Pattern;
    const auto& C=R.Cut;
    const auto& Y=R.Yield;
    if (!I.Operation || !I.Rules || !I.Assembly || !I.Neighbor || I.Bay==I.Neighbor || !I.Site || !I.SiteRevision || !I.Bay || !I.GraphRevision ||
        I.World!=B.World || I.Source!=ItemRef{B.Id,R.Survey.Origin.History} || I.SourceRevision!=B.Revision ||
        I.Recipe!=P.Recipe || I.PatternRevision!=P.Revision || Y.Fit!=TimberFit::Ready ||
        Y!=MeasureBeam(R.Survey,P,I.Mark) || !ValidCutReceipt(C) || C.Claims.World!=I.World ||
        C.Order.Consume.Project!=I.Site || C.Order.SourceId!=B.Id || C.Order.SourceMm!=B.LengthMm || C.Order.FinishedMm!=I.Mark.Length ||
        C.Order.KerfMm!=Y.Kerf+R.Survey.HeadLoss+R.Survey.TailLoss ||
        C.Offcut.LengthMm!=Y.Offcut.End-Y.Offcut.Begin) return false;
    const auto Match=[&](const ItemHistory& H,const CutOutput& O,std::uint64_t Material,TimberMass M) {
        auto Facts=BeamFacts(std::uint64_t(O.LengthMm),M,R.Survey.ConditionPpm);
        Facts.Known|=KnownMass;
        Facts.MassGrams=std::uint64_t(M.Total());
        return ValidItemHistory(H) && H.World==I.World && H.Kind==HistoryKind::Crafted && H.Item==O.Id &&
            H.Sequence==R.Product.Sequence && H.Sequence>R.Survey.Origin.Sequence && H.Place==I.Support &&
            H.Actor==I.Actor && H.Material==Material && H.Context==P.Recipe && H.Count==1 &&
            H.Parents[0]==I.Source && H.Facts==Facts;
    };
    return Match(R.Product,C.Piece,P.Output,Y.Product) && (C.Offcut.Id ?
        (R.Spare.History!=R.Product.History && Match(R.Spare,C.Offcut,P.Remnant,Y.Spare)) :
        R.Spare==ItemHistory{});
}

// Read-only view of the original offcut still on its support. The owner
// supplies the current rack, permissions, stock exclusions and claims.
// A historical receipt alone cannot make a missing or transferred piece
// claimable. Requery under the owner's transaction before reserving the
// exact returned range with UpdateClaims.
inline Quartermaster::LedgerRun FindRackOffcut(const BeamReceipt& R,const Quartermaster::MemberStack& Rack,
    const Quartermaster::PackGraph& Graph,const Quartermaster::StockPiece& Live,
    const MaterialClaims& Claims,std::uint64_t ClaimRevision,std::int64_t NeedMm)
{
    using namespace Quartermaster;
    const auto& I=R.Intent;
    const auto& H=R.Spare;
    if (!Live.LocalAndAllowed || Live.Protected || !H.Item || Live.Id!=H.Item ||
        !ValidBeamReceipt(R) || I.World!=Rack.World || Rack.Material!=H.Material ||
        I.World!=Graph.World || Graph.Revision<=I.GraphRevision || ValidateGraph(Graph)!=PackResult::Ready ||
        Live.LengthMm!=R.Cut.Offcut.LengthMm) return {};
    const auto Choice=PickMembers(Rack,{&H.Item,1},true);
    if (Choice.Count!=1 || Choice.Items[0]!=ItemRef{H.Item,H.History}) return {};
    const auto N=FindPack(Graph,H.Item);
    const auto& B=R.Survey.Wood;
    if (N==MaxPackNodes || Graph.Nodes[N]!=Artisan::Detail::Physical(H.Item,I.Support,R.Yield.Spare.Total(),
        Live.LengthMm*B.WidthMm*B.DepthMm,{std::int32_t(Live.LengthMm),B.WidthMm,B.DepthMm}) ||
        SealedAncestor(Graph,I.Support)) return {};
    const auto Layout=LayOutOffcut(R.Survey,R.Yield,Live.Held);
    if (!Layout.Valid) return {{Selection::Invalid}};
    auto Piece=Live;
    Piece.Held={Layout.Blocked.data(),Layout.Count};
    return FindClaimableRun(Claims,I.World,ClaimRevision,{&Piece,1},NeedMm);
}

// Recipe and original observations travel with the receipt so a changed
// catalog cannot rewrite a historical cut. Derived yields are recomputed.
constexpr std::size_t BeamBytes=4+1+8*(11+4+13)+Detail::BilletSize+
    Quartermaster::CutRecordSize+3*Quartermaster::ItemHistoryBytes;
using BeamRecord=std::array<std::uint8_t,BeamBytes>;
inline BeamRecord EncodeBeam(const BeamReceipt& R)
{
    using namespace Quartermaster;
    if (!ValidBeamReceipt(R)) return {};
    RecordDetail::Writer<BeamBytes> W;
    W.Put(0x31425441,4);
    const auto& I=R.Intent;
    W.Put(I.Operation); W.Put(I.Actor); W.Put(I.Support); W.Put(I.GraphRevision);
    W.Put(I.Rules); W.Put(I.Assembly); W.Put(I.Neighbor);
    W.Put(I.Site); W.Put(I.SiteRevision); W.Put(I.Bay); W.Put(I.Mark.Length); W.Put(I.Mark.FromTail,1);
    const auto& S=R.Survey;
    Artisan::Detail::PutBillet(W,S.Wood);
    W.Put(S.DefinitionRevision); W.Put(S.ConditionPpm); W.Put(S.HeadLoss); W.Put(S.TailLoss);
    const auto& P=R.Pattern;
    W.Put(P.Recipe); W.Put(P.Revision); W.Put(P.Input); W.Put(P.Output); W.Put(P.Remnant); W.Put(P.DefinitionRevision);
    W.Put(P.Length); W.Put(P.Width); W.Put(P.Depth); W.Put(P.Kerf); W.Put(P.MaxMoisturePpm); W.Put(P.MinimumConditionPpm); W.Put(P.ScribeAllowance);
    for (auto X:EncodeCut(R.Cut)) W.Put(X,1);
    for (const auto* H:{&S.Origin,&R.Product,&R.Spare})
        for (auto X:EncodeItemHistory(*H)) W.Put(X,1);
    return W.Finish();
}

inline bool DecodeBeam(std::span<const std::uint8_t> Data,std::uint64_t World,BeamReceipt& Out)
{
    using namespace Quartermaster;
    if (Data.size()!=BeamBytes || !World) return false;
    RecordDetail::Reader Q{Data};
    if (Q.Get(4)!=0x31425441) return false;
    BeamReceipt R;
    auto& I=R.Intent;
    I.World=World; I.Operation=Q.Get(); I.Actor=Q.Get(); I.Support=Q.Get(); I.GraphRevision=Q.Get();
    I.Rules=Q.Get(); I.Assembly=Q.Get(); I.Neighbor=Q.Get();
    I.Site=Q.Get(); I.SiteRevision=Q.Get(); I.Bay=Q.Get(); I.Mark.Length=Q.Nonnegative<std::int32_t>();
    I.Mark.FromTail=Q.Bit();
    auto& S=R.Survey;
    S.Wood=Artisan::Detail::GetBillet(Q);
    S.DefinitionRevision=Q.Get(); S.ConditionPpm=Q.Get();
    S.HeadLoss=Q.Nonnegative<std::int32_t>(); S.TailLoss=Q.Nonnegative<std::int32_t>();
    auto& P=R.Pattern;
    P.Recipe=Q.Get(); P.Revision=Q.Get(); P.Input=Q.Get(); P.Output=Q.Get(); P.Remnant=Q.Get(); P.DefinitionRevision=Q.Get();
    P.Length=Q.Nonnegative<std::int32_t>(); P.Width=Q.Nonnegative<std::int32_t>();
    P.Depth=Q.Nonnegative<std::int32_t>(); P.Kerf=Q.Nonnegative<std::int32_t>();
    P.MaxMoisturePpm=Q.Nonnegative<std::int64_t>(); P.MinimumConditionPpm=Q.Get(); P.ScribeAllowance=Q.Nonnegative<std::int32_t>();
    if (!Q.Valid || !DecodeCut(Data.subspan(Q.At,CutRecordSize),World,R.Cut)) return false;
    Q.At+=CutRecordSize;
    for (auto* H:{&S.Origin,&R.Product,&R.Spare})
    {
        const auto Bytes=Data.subspan(Q.At,ItemHistoryBytes);
        if (H==&R.Spare && !R.Cut.Offcut.Id)
        {
            for (auto X:Bytes) if (X) return false;
        }
        else if (!DecodeItemHistory(Bytes,World,*H)) return false;
        Q.At+=ItemHistoryBytes;
    }
    I.Source={S.Wood.Id,S.Origin.History}; I.SourceRevision=S.Wood.Revision;
    I.Recipe=P.Recipe; I.PatternRevision=P.Revision;
    R.Yield=MeasureBeam(S,P,I.Mark);
    if (!Q.Finish() || !ValidBeamReceipt(R)) return false;
    Out=R;
    return true;
}

enum class BeamResult { Accepted, Replay, Conflict, Denied, Refused, PublicationFailed };

// The host resolves Prior by world + operation, checks read access even on
// retries, and serializes the publication with its revision/operation fence.
// Publish must atomically compare and commit graph, claims, events and receipt.
template<class Publisher>
BeamResult ConfirmBeam(const BeamAuthority& A,const BeamIntent& I,const MaterialClaims& Claims,
    const Quartermaster::PackGraph& Graph,std::span<const Quartermaster::StockPiece> Stock,
    std::span<const std::uint64_t> Live,const BeamReceipt* Prior,Publisher Publish,BeamReceipt& Out)
{
    if (!A.Focus.Access.Authorized || A.Focus.Actor!=I.Actor || Graph.World!=I.World) return BeamResult::Denied;
    if (Prior)
    {
        if (Prior->Intent!=I || !ValidBeamReceipt(*Prior)) return BeamResult::Conflict;
        Out=*Prior;
        return BeamResult::Replay;
    }
    const auto Plan=PrepareBeam(A,I,Claims,Graph,Stock,Live);
    if (Plan.Status!=CutStatus::Ready || !ValidBeamReceipt(Plan.Receipt)) return BeamResult::Refused;
    if (!Publish(Plan)) return BeamResult::PublicationFailed;
    Out=Plan.Receipt;
    return BeamResult::Accepted;
}
}
