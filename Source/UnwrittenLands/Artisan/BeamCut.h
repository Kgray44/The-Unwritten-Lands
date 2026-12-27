#pragma once
#include "PhysicalCraftHistory.h"
#include "BenchOffer.h"

namespace Artisan
{
// Supplied by the stock and fitting owners. All dimensions are in mm.
// Cut a constant section only. A narrower profile would need a ripping plan.
struct BeamPattern
{
    std::uint64_t Recipe=0,Revision=0,Input=0,Output=0,Remnant=0,DefinitionRevision=0;
    std::int32_t Length=0,Width=0,Depth=0,Kerf=0;
    std::int64_t MaxMoisturePpm=0;
    std::uint64_t MinimumConditionPpm=0;
    std::int32_t ScribeAllowance=0; // explicit pattern tolerance, never an inferred shortening
    bool operator==(const BeamPattern&) const = default;
};

struct TimberSurvey
{
    Billet Wood{};
    Quartermaster::ItemHistory Origin{};
    std::uint64_t DefinitionRevision=0,ConditionPpm=0;
    // Measured unusable ends, including any tool clearance for squaring.
    std::int32_t HeadLoss=0,TailLoss=0;
    bool operator==(const TimberSurvey&) const = default;
};

struct CutMark
{
    std::int32_t Length=0;
    bool FromTail=false;
    bool operator==(const CutMark&) const = default;
};

struct TimberMass
{
    std::int64_t Dry=0,Water=0;
    std::int64_t Total() const { return Dry+Water; }
    bool operator==(const TimberMass&) const = default;
};

enum class TimberFit : std::uint8_t { Invalid, Inspect, Condition, Wet, Section, Length, Defect, Ready };
// Preserve the exact dry and water amounts in the receipt. A displayed
// integer ppm is a fact only when that output ratio is exactly representable.
inline Quartermaster::HistoryFacts BeamFacts(std::uint64_t Length,TimberMass M,std::uint64_t Condition)
{
    using namespace Quartermaster;
    HistoryFacts F{KnownLength|KnownCondition,0,Length,0,Condition};
    if (M.Dry>0 && M.Dry<=10000000 && M.Water>=0 && M.Water<=2*M.Dry && M.Water*1000000%M.Dry==0)
    {
        F.Known|=KnownMoisture;
        F.MoisturePpm=std::uint64_t(M.Water*1000000/M.Dry);
    }
    return F;
}

struct BeamYield
{
    TimberFit Fit=TimberFit::Invalid;
    std::int32_t Useful=0,Kerf=0;
    Quartermaster::Segment Beam{},Offcut{}; // original axis, half-open
    TimberMass Product{},Spare{},Waste{};
    bool operator==(const BeamYield&) const = default;
};

inline bool SurveyMatches(const TimberSurvey& S)
{
    using namespace Quartermaster;
    const auto& B=S.Wood;
    const auto& H=S.Origin;
    const auto& F=H.Facts;
    return ValidBillet(B) && S.DefinitionRevision && S.ConditionPpm<=1000000 &&
        S.HeadLoss>=0 && S.HeadLoss<B.LengthMm && S.TailLoss>=0 && S.TailLoss<B.LengthMm-S.HeadLoss &&
        ValidItemHistory(H) && H.World==B.World && H.Item==B.Id && H.Kind==HistoryKind::Gathered &&
        (F.Known&KnownMass) && F.MassGrams==std::uint64_t(B.DryGrams+WaterGrams(B)) &&
        (!(F.Known&KnownLength) || F.LengthMm==std::uint64_t(B.LengthMm)) &&
        (!(F.Known&KnownMoisture) || (F.MoisturePpm==std::uint64_t(B.MoisturePpm) &&
            B.MoisturePpm*B.DryGrams==WaterGrams(B)*1000000)) &&
        (!(F.Known&KnownCondition) || F.ConditionPpm==S.ConditionPpm);
}

inline BeamYield MeasureBeam(const TimberSurvey& S,const BeamPattern& P,CutMark Mark)
{
    using namespace Quartermaster;
    BeamYield Y;
    const auto& B=S.Wood;
    if (!SurveyMatches(S) || !P.Recipe || !P.Revision || !P.Output || !P.Remnant ||
        S.Origin.Material!=P.Input || S.DefinitionRevision!=P.DefinitionRevision ||
        !MoisturePpmValid(P.MaxMoisturePpm) || P.MinimumConditionPpm>1000000 ||
        P.Kerf<=0 || P.Kerf>B.LengthMm || P.Length<=0 || P.Length>5000 || P.ScribeAllowance<0 || P.ScribeAllowance>5000-P.Length) return Y;
    Y.Useful=B.LengthMm-S.HeadLoss-S.TailLoss;
    if (!B.InteriorKnown) Y.Fit=TimberFit::Inspect;
    else if (S.ConditionPpm<P.MinimumConditionPpm) Y.Fit=TimberFit::Condition;
    else if (B.MoisturePpm>P.MaxMoisturePpm) Y.Fit=TimberFit::Wet;
    else if (B.WidthMm!=P.Width || B.DepthMm!=P.Depth) Y.Fit=TimberFit::Section;
    else if (Mark.Length<P.Length || Mark.Length>P.Length+P.ScribeAllowance || Mark.Length>Y.Useful) Y.Fit=TimberFit::Length;
    else
    {
        // The default keeps the requested bearing length. Detail may retain
        // more length for scribing, never silently shorten the member.
        const std::array<std::int64_t,1> Want{Mark.Length};
        const auto Cut=PlanLinearCut(Y.Useful,Want,P.Kerf);
        if (!Cut.Valid) { Y.Fit=TimberFit::Length; return Y; }
        Y.Kerf=std::int32_t(Cut.KerfLoss);
        const auto Begin=S.HeadLoss,End=B.LengthMm-S.TailLoss;
        Y.Beam=Mark.FromTail ? Segment{End-Mark.Length,End} : Segment{Begin,Begin+Mark.Length};
        if (Cut.Offcut)
            Y.Offcut=Mark.FromTail ? Segment{Begin,Begin+Cut.Offcut} : Segment{End-Cut.Offcut,End};
        for (const auto& D : B.Defects)
            if (D!=Defect{} && Overlap(Y.Beam,{D.BeginMm,D.EndMm}))
            { Y.Fit=TimberFit::Defect; return Y; }

        // Homogeneous surveyed section. Round each retained fraction down
        // once, assigning both integer residuals to the measured loss.
        const auto Share=[&](std::int64_t L) {
            return TimberMass{B.DryGrams*L/B.LengthMm,WaterGrams(B)*L/B.LengthMm};
        };
        Y.Product=Share(Mark.Length);
        Y.Spare=Share(Cut.Offcut);
        Y.Waste={B.DryGrams-Y.Product.Dry-Y.Spare.Dry,WaterGrams(B)-Y.Product.Water-Y.Spare.Water};
        if (Y.Product.Dry && (!Cut.Offcut || Y.Spare.Dry)) Y.Fit=TimberFit::Ready;
    }
    return Y;
}

// The remnant keeps the original longitudinal direction even when the
// beam was marked from the tail. Full-section stock cannot bridge a defect.
// Merge clipped defects with the live exclusions before querying the ledger.
struct OffcutLayout
{
    std::array<Quartermaster::Segment,128+8> Blocked{};
    std::size_t Count=0;
    std::int64_t Longest=0;
    bool Valid=false;
};

inline OffcutLayout LayOutOffcut(const TimberSurvey& Survey,const BeamYield& Y,
    std::span<const Quartermaster::Segment> Held={})
{
    using namespace Quartermaster;
    const auto Part=Y.Offcut;
    if (Y.Fit!=TimberFit::Ready || !HasLength(Part) || Part.End>Survey.Wood.LengthMm ||
        !Survey.Wood.InteriorKnown || Held.size()>128) return {};
    const auto Length=Part.End-Part.Begin;
    OffcutLayout L;
    std::int64_t At=0;
    for (const auto H:Held)
    {
        if (!HasLength(H) || H.Begin<At || H.End>Length) return {};
        L.Blocked[L.Count++]=H;
        At=H.End;
    }
    for (const auto& D:Survey.Wood.Defects)
    {
        const auto First=std::max<std::int64_t>(D.BeginMm,Part.Begin);
        const auto Last=std::min<std::int64_t>(D.EndMm,Part.End);
        if (First<Last) L.Blocked[L.Count++]={First-Part.Begin,Last-Part.Begin};
    }
    std::sort(L.Blocked.begin(),L.Blocked.begin()+L.Count,[](Segment A,Segment B){return A.Begin<B.Begin;});
    std::size_t N=0;
    At=0;
    for (std::size_t I=0;I<L.Count;++I)
    {
        const auto H=L.Blocked[I];
        if (N && H.Begin<=At)
            L.Blocked[N-1].End=std::max(At,H.End);
        else
        {
            L.Longest=std::max(L.Longest,H.Begin-At);
            L.Blocked[N++]=H;
        }
        At=L.Blocked[N-1].End;
    }
    if (N>128) return {};
    L.Count=N;
    L.Longest=std::max(L.Longest,Length-At);
    L.Valid=true;
    return L;
}

inline CutMark SuggestBeam(const TimberSurvey& S,const BeamPattern& P)
{
    const CutMark Head{P.Length,false},Tail{P.Length,true};
    const auto First=MeasureBeam(S,P,Head);
    if (First.Fit==TimberFit::Length && First.Useful>P.Length)
    {
        // A sliver thinner than one kerf need not be sawn if the approved
        // tolerance already accepts the entire useful length.
        const CutMark Whole{First.Useful,false};
        if (MeasureBeam(S,P,Whole).Fit==TimberFit::Ready) return Whole;
    }
    return First.Fit==TimberFit::Defect && MeasureBeam(S,P,Tail).Fit==TimberFit::Ready ? Tail : Head;
}

struct BeamIntent
{
    std::uint64_t World=0,Operation=0,Actor=0,Support=0,GraphRevision=0;
    std::uint64_t Site=0,SiteRevision=0,Bay=0,Rules=0,Assembly=0,Neighbor=0;
    Quartermaster::ItemRef Source{};
    std::uint64_t SourceRevision=0,Recipe=0,PatternRevision=0;
    CutMark Mark{};
    bool operator==(const BeamIntent&) const = default;
};

// Resolved under Core's transaction on confirmation. None of these identity,
// permission, measurement or allocation fields are supplied by a client.
struct BeamAuthority
{
    TimberSurvey Survey{};
    BeamPattern Pattern{};
    BenchFocus Focus{};
    std::uint64_t Site=0,SiteRevision=0,Bay=0,Rules=0,Assembly=0,Neighbor=0,EventSequence=0;
    Quartermaster::ClaimOrder Consume{};
    Quartermaster::ItemRef Product{},Spare{};
    bool HandsFree=false,LocalSupport=false,FreshIds=false;
};

struct BeamReceipt
{
    BeamIntent Intent{};
    TimberSurvey Survey{};
    BeamPattern Pattern{};
    BeamYield Yield{};
    Quartermaster::ItemHistory Product{},Spare{};
    Quartermaster::CutPlan Cut{};
    bool operator==(const BeamReceipt&) const = default;
};

struct PreparedBeam
{
    CutStatus Status=CutStatus::Invalid;
    Quartermaster::PackGraph Graph{};
    BeamReceipt Receipt{}; // includes the consumed Quartermaster claim
};

inline BeamIntent MarkBeam(const BeamAuthority& A,std::uint64_t Operation,std::uint64_t Revision,CutMark Mark)
{
    const auto& S=A.Survey;
    return {S.Wood.World,Operation,A.Focus.Actor,A.Focus.Fixture,Revision,A.Site,A.SiteRevision,A.Bay,A.Rules,A.Assembly,A.Neighbor,
        {S.Wood.Id,S.Origin.History},S.Wood.Revision,A.Pattern.Recipe,A.Pattern.Revision,Mark};
}

inline PreparedBeam PrepareBeam(const BeamAuthority& A,const BeamIntent& I,
    const MaterialClaims& Claims,const Quartermaster::PackGraph& Graph,
    std::span<const Quartermaster::StockPiece> Stock,std::span<const std::uint64_t> Live)
{
    using namespace Quartermaster;
    const auto& F=A.Focus;
    if (!F.Reachable || !F.Access.Authorized || !F.Access.OutputReady || !F.Access.ToolReady ||
        !A.HandsFree || !A.LocalSupport || !A.FreshIds) return {CutStatus::Denied};
    if (!I.Operation || !I.Rules || !I.Assembly || !I.Neighbor || I.Neighbor==I.Bay || !I.Site || !I.SiteRevision || !I.Bay || !I.Actor || !I.Support ||
        A.Consume.Project!=I.Site || I!=MarkBeam(A,I.Operation,Graph.Revision,I.Mark)) return {CutStatus::Conflict};
    const auto& B=A.Survey.Wood;
    const auto& P=A.Pattern;
    const auto Y=MeasureBeam(A.Survey,P,I.Mark);
    if (Y.Fit!=TimberFit::Ready || !ValidRef(A.Product) ||
        (Y.Spare.Dry ? !ValidRef(A.Spare) : A.Spare!=ItemRef{})) return {};
    if (!Artisan::Detail::BilletOnBench(Graph,B)) return {CutStatus::Conflict};
    const auto Loss=Y.Kerf+A.Survey.HeadLoss+A.Survey.TailLoss;
    // QM accounts for the full removed length. Keep tool kerf separate
    // from the surveyed end trims in the receipt above.
    const CutRequest Request{A.Consume,B.Id,B.LengthMm,I.Mark.Length,Loss,A.Product.Item,A.Spare.Item};
    const auto Cut=PlanMaterialCut(Claims,Request,Stock,Live,true);
    if (Cut.Status!=CutStatus::Ready) return {Cut.Status};
    const auto Remain=Y.Offcut.End-Y.Offcut.Begin;
    if (Cut.KerfLoss!=Loss || Cut.Offcut.LengthMm!=Remain) return {};

    PackTransform T{B.World,Graph.Revision,B.Id,I.Support,Y.Waste.Total(),Remain ? 2u : 1u};
    std::array<OutputHistorySpec,2> Outputs{};
    const auto Piece=[&](std::size_t Index,ItemRef Ref,std::uint64_t Material,std::int64_t L,TimberMass Mass) {
        T.Outputs[Index]=Artisan::Detail::Physical(Ref.Item,I.Support,Mass.Total(),L*B.WidthMm*B.DepthMm,
            {std::int32_t(L),B.WidthMm,B.DepthMm});
        Outputs[Index]={Ref.Item,Ref.History,Material,BeamFacts(std::uint64_t(L),Mass,A.Survey.ConditionPpm)};
    };
    Piece(0,A.Product,P.Output,I.Mark.Length,Y.Product);
    if (Remain) Piece(1,A.Spare,P.Remnant,Remain,Y.Spare);
    const auto Pack=PlanPackTransform(Graph,T,{true,true,true,true});
    if (Pack.Status!=PackResult::Ready) return {CutStatus::Unavailable};
    const CraftDeliveryPlan<CutPlan> Physical{CutStatus::Ready,Cut.Claims,Pack.Graph,Cut,T};
    const auto Bound=BindPhysicalCraftHistory(Physical,Graph,A.Survey.Origin,
        {I.World,P.Recipe,A.EventSequence,I.Support,I.Actor},{Outputs.data(),T.Count},true,true);
    if (!Bound.Ready) return {};
    return {CutStatus::Ready,Pack.Graph,{I,A.Survey,P,Y,Bound.History.Events[0],Bound.History.Events[1],Cut}};
}
}
