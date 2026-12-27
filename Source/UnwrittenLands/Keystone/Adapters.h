#pragma once
#include "Stock.h"
#include "../Artisan/FirstPaddle.h"

namespace Keystone
{
// Inputs come from the same owner snapshot. The tree's species must be
// independently identified. A practice twig or mesh is insufficient.
struct TwigSurvey
{
    Key World=0, Tree=0, Source=0, Item=0, ShapeRevision=0, MoistureRevision=0;
    Pin Species{};
    Shape Measured{};
    Legacy Definition{};
    Grade Assessed{};
};

inline std::optional<Specimen> ReadTwig(const TwigSurvey& tree, const QM::MoistureState& state)
{
    if (tree.Definition!=NaturalTwig || tree.Species!=Oak || tree.World!=state.World || !tree.MoistureRevision ||
        tree.Item!=state.Item || tree.MoistureRevision!=state.Revision) return {};
    const auto mass=Weigh(state);
    if (!mass) return {};
    Specimen s{tree.World,tree.Tree,tree.Source,tree.Item,tree.ShapeRevision,
        tree.Definition,Oak,tree.Assessed,tree.Measured,*mass};
    if (Inspect(s)!=Check::Ready) return {};
    return s;
}

// Authoritative membership and history remain Quartermaster's. Require the
// exact gathered reference and the independently observed physical sample.
inline Check MatchGather(const Specimen& s, const QM::MemberStack& stack,
                         QM::ItemRef selected, const QM::ItemHistory& h)
{
    if (!QM::ValidMemberStack(stack) || stack.World!=s.World || stack.Material!=s.Binding.Code ||
        selected!=QM::ItemRef{h.Item,h.History} || h.Kind!=QM::HistoryKind::Gathered)
        return Check::InconsistentHistory;
    if (s.Binding==NaturalTwig)
    {
        constexpr auto required=QM::KnownLength|QM::KnownMoisture|QM::KnownCondition;
        if ((h.Facts.Known&required)!=required ||
            (!(h.Facts.Known&QM::KnownMass) && s.Weight.TotalMg()%1000==0))
            return Check::InconsistentHistory;
    }
    for (std::size_t i=0; i<stack.Count; ++i)
        if (stack.Members[i].Ref==selected) return CheckInventory(s,h);
    return Check::Stale;
}

// For Quartermaster's optional WorldGatherCommittedEvidence. The whole-gram
// history cannot represent a 29.4 g member. Require the exact event as well.
// The owner resolves authorization and replays its own receipt before this read.
template<class Evidence>
Check MatchReceipt(const Specimen& s, const QM::MemberStack& stack,
                   const Evidence& evidence, Key transaction)
{
    const auto& k=evidence.Key;
    if (evidence.Status!=decltype(evidence.Status)::Ready || !evidence.DomainSourceRetired ||
        !transaction || k.Transaction!=transaction || k.World!=s.World || k.Source!=s.Source ||
        k.Stack!=stack.Id || k.Actor!=evidence.History.Actor || s.Binding!=NaturalTwig ||
        !evidence.StackBefore || evidence.StackAfter<=evidence.StackBefore ||
        evidence.StackAfter-evidence.StackBefore!=1 || evidence.StackAfter>stack.Revision ||
        evidence.CurrentMembers!=stack.Count)
        return Check::Stale;
    if (evidence.DryMilligrams!=s.Weight.DryMg || evidence.WaterMilligrams!=s.Weight.WaterMg)
        return Check::BadMass;
    if (evidence.LengthMillimetres!=evidence.History.Facts.LengthMm ||
        evidence.ConditionPpm!=evidence.History.Facts.ConditionPpm)
        return Check::InconsistentHistory;
    return MatchGather(s,stack,evidence.Ref,evidence.History);
}

// Consume a real, inspected Artisan billet. Do not recalculate its measured
// water, assign a species from the stock number, or promote unknown grades.
inline std::optional<Specimen> ReadTimber(const Artisan::Billet& b, const QM::ItemHistory& origin,
                                         Legacy binding, Pin species, Grade grade)
{
    if (binding!=MillLog || species!=Oak || !Artisan::ValidBillet(b) || !b.InteriorKnown ||
        origin.Kind!=QM::HistoryKind::Gathered || !(origin.Facts.Known&QM::KnownMass)) return {};
    const Shape shape{b.LengthMm*1000LL,b.WidthMm*1000LL,b.DepthMm*1000LL,0,0};
    Specimen s{b.World,0,origin.NaturalSource,b.Id,b.Revision,binding,Oak,grade,shape,
        {static_cast<Key>(b.DryGrams)*1000,static_cast<Key>(Artisan::WaterGrams(b))*1000,
         static_cast<Key>(b.MoisturePpm)}};
    if (CheckInventory(s,origin)!=Check::Ready) return {};
    return s;
}

struct Removed
{
    Key DryMg, WaterMg;
};

// Check a proposed Artisan result, including the exact parent and recipe.
// Never manufacture an output, spend a claim or commit the cut here.
inline Check CheckProduct(const Specimen& in, const QM::ItemHistory& parent,
                          const Specimen& out, const QM::ItemHistory& product,
                          Key recipe, Removed removed)
{
    if (CheckInventory(in,parent)!=Check::Ready || CheckInventory(out,product)!=Check::Ready)
        return Check::InconsistentHistory;
    if (parent.Kind!=QM::HistoryKind::Gathered || product.Kind!=QM::HistoryKind::Crafted ||
        product.Count!=1 || product.Parents[0]!=QM::ItemRef{parent.Item,parent.History} ||
        product.Sequence<=parent.Sequence || !recipe || product.Context!=recipe ||
        in.World!=out.World || in.Source!=out.Source || in.ParentTree!=out.ParentTree ||
        in.Material!=out.Material || in.Class!=out.Class ||
        !((in.Binding==NaturalTwig && out.Binding==ModelTiller) ||
          (in.Binding==MillLog && out.Binding==MillStock))) return Check::WrongParent;
    const auto& a=in.Dimensions;
    const auto& b=out.Dimensions;
    if (b.Length>a.Length || b.Width>a.Width || b.Depth>a.Depth || b.Bend>a.Bend)
        return Check::BadGeometry;
    const auto& before=in.Weight;
    const auto& after=out.Weight;
    if (after.DryMg>before.DryMg || after.WaterMg>before.WaterMg ||
        before.DryMg-after.DryMg!=removed.DryMg || before.WaterMg-after.WaterMg!=removed.WaterMg)
        return Check::Unbalanced;
    return Check::Ready;
}
}
