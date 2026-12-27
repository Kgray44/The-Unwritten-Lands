#pragma once
#include "MaterialChoice.h"
#include "../Quartermaster/IndividualHistory.h"

namespace Artisan
{
// A loose, already registered world item on a specific ground support.
// World owns generation, retirement and the source key. Never interpret a
// scenery mesh or a disappeared pack node as a new item or a tombstone.
struct LooseSource
{
    std::uint64_t World=0,Natural=0,Revision=0,Ground=0,Item=0,Material=0;
    Family Kind=Family::Timber;
    bool Retired=false;
    bool operator==(const LooseSource&) const = default;
};
struct GatherFocus
{
    std::uint64_t Actor=0,Destination=0;
    bool Visible=false,Allowed=false,InReach=false,HandsFree=false,Supported=false;
};
enum class GatherCue { Hidden, Taken, Protected, Closer, Hands, Space, Timber, Stone };
inline const char* GatherLabel(GatherCue Cue)
{
    switch (Cue)
    {
    case GatherCue::Timber: return "Collect fallen timber";
    case GatherCue::Stone: return "Pick up loose stone";
    case GatherCue::Taken: return "Already collected";
    case GatherCue::Protected: return "Leave this piece in place";
    case GatherCue::Closer: return "Move closer for a clear reach";
    case GatherCue::Hands: return "Set down what you are holding";
    case GatherCue::Space: return "Make room for this piece";
    default: return "";
    }
}
inline GatherCue InspectSource(const LooseSource& S,const GatherFocus& F,const Quartermaster::PackGraph& G)
{
    using namespace Quartermaster;
    if (!F.Visible || !F.Actor || !S.Natural || !S.Revision || !S.Item || !S.Material || !S.Ground ||
        !S.World || S.World!=G.World || (S.Kind!=Family::Timber && S.Kind!=Family::Stone)) return GatherCue::Hidden;
    if (S.Retired) return GatherCue::Taken;
    if (!F.Allowed) return GatherCue::Protected;
    if (!F.InReach) return GatherCue::Closer;
    if (!F.HandsFree) return GatherCue::Hands;
    const auto N=FindPack(G,S.Item);
    if (N==MaxPackNodes || G.Nodes[N].Parent!=S.Ground || G.Nodes[N].Container) return GatherCue::Hidden;
    if (!F.Supported || MovePack(G,{S.World,G.Revision,S.Item,F.Destination,true,true,true}).Status!=PackResult::Ready)
        return GatherCue::Space;
    return S.Kind==Family::Timber ? GatherCue::Timber : GatherCue::Stone;
}

// Reconcile a durable world retirement with its accepted gather event on
// return. A missing inventory node alone never authorizes despawn or regrowth.
inline bool MatchesRetirement(const LooseSource& S,const Quartermaster::ItemHistory& Event)
{
    return S.Retired && S.Revision && S.Ground && Quartermaster::ValidItemHistory(Event) &&
        Event.Kind==Quartermaster::HistoryKind::Gathered && Event.World==S.World &&
        Event.NaturalSource==S.Natural && Event.Item==S.Item && Event.Material==S.Material &&
        (Event.Facts.Known&Quartermaster::KnownMass);
}

struct GatherIntent
{
    LooseSource Seen{};
    std::uint64_t Revision=0,Operation=0,Actor=0,Destination=0;
};

// The existing world owner compares the source and graph revisions and
// publishes retirement, custody and the immutable event in one transaction.
template<class Publisher>
bool CollectLoose(const GatherIntent& I,const LooseSource& S,const GatherFocus& F,
    const Quartermaster::PackGraph& G,const Quartermaster::ItemHistory& H,Publisher Publish)
{
    using namespace Quartermaster;
    if (!I.Operation || I.Seen!=S || G.Revision!=I.Revision || I.Actor!=F.Actor || I.Destination!=F.Destination ||
        !ValidItemHistory(H) || H.World!=S.World || H.Kind!=HistoryKind::Gathered || H.Item!=S.Item ||
        H.Material!=S.Material || H.Actor!=I.Actor || H.NaturalSource!=S.Natural || !(H.Facts.Known&KnownMass)) return false;
    const auto Cue=InspectSource(S,F,G);
    if (Cue!=GatherCue::Timber && Cue!=GatherCue::Stone) return false;
    const auto& Form=G.Nodes[FindPack(G,S.Item)].Shell;
    if (H.Facts.MassGrams!=std::uint64_t(Form.MassGrams) ||
        ((H.Facts.Known&KnownLength) && H.Facts.LengthMm!=std::uint64_t(Form.EnvelopeMm[0]))) return false;
    const auto Move=MovePack(G,{I.Seen.World,I.Revision,S.Item,I.Destination,F.Allowed,F.Supported,F.InReach});
    return Move.Status==PackResult::Ready && Publish(I,Move.Graph,H);
}
}
