#pragma once
#include "Willowbend.h"
#include "../Quartermaster/InstallationReceipt.h"
#include <charconv>
#include <optional>
#include <string>

namespace Echoes
{
// IDs are local to a pinned site, never array indices, mesh names or tile order.
// The cottage is an independent building, not a child of the drive or the bay.
enum class Trace : unsigned
{
    Paving=1, Parapet, Bridge, SideCut, Wall, Timber, Wheel, Gate, Shaft, Stones,
    FirstSpan=11, SecondSpan=12, Coupling=13, Gear, Cottage, Chimney, Page, Saw,
    Bearing, Roof, Orchard
};
enum class Event { Crossing, Grindhouse, Extension, Flood, Salvage, Abandonment };
enum class Remains { Sound, Weathered, Fractured, Missing, Blocked };
struct Evidence
{
    Trace Part;
    Event Built, Last;
    Remains Condition;
};
inline constexpr std::array<Evidence,21> Record{{
    {Trace::Paving,Event::Crossing,Event::Abandonment,Remains::Weathered},
    {Trace::Parapet,Event::Crossing,Event::Flood,Remains::Fractured},
    {Trace::Bridge,Event::Crossing,Event::Flood,Remains::Fractured},
    {Trace::SideCut,Event::Grindhouse,Event::Flood,Remains::Blocked},
    {Trace::Wall,Event::Grindhouse,Event::Flood,Remains::Weathered},
    {Trace::Timber,Event::Grindhouse,Event::Extension,Remains::Weathered},
    {Trace::Wheel,Event::Grindhouse,Event::Extension,Remains::Sound},
    {Trace::Gate,Event::Grindhouse,Event::Extension,Remains::Sound},
    {Trace::Shaft,Event::Grindhouse,Event::Extension,Remains::Sound},
    {Trace::Stones,Event::Grindhouse,Event::Grindhouse,Remains::Sound},
    {Trace::FirstSpan,Event::Grindhouse,Event::Salvage,Remains::Missing},
    {Trace::SecondSpan,Event::Extension,Event::Flood,Remains::Fractured},
    {Trace::Coupling,Event::Extension,Event::Salvage,Remains::Missing},
    {Trace::Gear,Event::Extension,Event::Extension,Remains::Sound},
    {Trace::Cottage,Event::Crossing,Event::Abandonment,Remains::Fractured},
    {Trace::Chimney,Event::Crossing,Event::Abandonment,Remains::Weathered},
    {Trace::Page,Event::Extension,Event::Extension,Remains::Weathered},
    {Trace::Saw,Event::Extension,Event::Extension,Remains::Sound},
    {Trace::Bearing,Event::Grindhouse,Event::Extension,Remains::Sound},
    {Trace::Roof,Event::Grindhouse,Event::Flood,Remains::Fractured},
    {Trace::Orchard,Event::Crossing,Event::Abandonment,Remains::Weathered}
}};
constexpr const Evidence* Original(Trace Part)
{
    for (const auto& E : Record) if (E.Part==Part) return &E;
    return nullptr;
}

struct History
{
    BayRef Bay;
    Key Machinery, Cottage, CouplingSlot;
    bool Valid() const
    {
        return Bay.Valid() && Machinery && Cottage && CouplingSlot &&
            Machinery!=Bay.Assembly && Cottage!=Bay.Assembly && Cottage!=Machinery;
    }
    bool operator==(const History&) const = default;
};
inline constexpr History Mill{Willowbend,502,503,13};

// A read projection, not an edit command. The host resolves the *current*
// complete receipt and piece, including explicit removal, before presentation.
enum class Origin { Original, Installed, Removed };
struct Change
{
    Origin State=Origin::Original;
    Key Operation=0, Item=0, HistoryId=0;
    bool operator==(const Change&) const = default;
};
struct Visit
{
    Change Beam, Coupling;
    Key World=0, Site=0, DriveAssembly=0;
    bool operator==(const Visit&) const = default;
};

using Receipt=Quartermaster::InstallationReceipt;
inline std::optional<Change> ReadChange(const History& H, Key Assembly, Key Slot, const Receipt& R)
{
    if (R==Receipt{}) return Change{};
    if (!Quartermaster::ValidInstallationReceipt(R) || R.World!=H.Bay.World ||
        R.Assembly.Assembly!=Assembly || R.Slot!=Slot || R.Event.Place!=H.Bay.SiteTile) return {};
    const bool Installed=R.Event.Kind==Quartermaster::HistoryKind::Installed;
    return Change{Installed ? Origin::Installed : Origin::Removed,R.Transaction,R.Event.Item,R.Event.History};
}

// Never substitute a rolled recipe for a missing or incompatible existing pin.
// Caller supplies both snapshots from ONE validated Continuum generation.
template<class Repair>
std::optional<Visit> Revisit(const History& H,const Repair& R,const Receipt& Drive)
{
    if (!H.Valid() || !H.Bay.Matches(R.Site) || !Consistent(R)) return {};
    const auto Beam=ReadChange(H,H.Bay.Assembly,H.Bay.Slot,R.Accepted.Operation ? R.Receipt() : Receipt{});
    const auto Coupling=ReadChange(H,H.Machinery,H.CouplingSlot,Drive);
    if (!Beam || !Coupling || Beam->Operation!=R.Accepted.Operation) return {};
    if (Beam->Operation && Coupling->Operation &&
        (Beam->Operation==Coupling->Operation || Beam->Item==Coupling->Item ||
         Beam->HistoryId==Coupling->HistoryId)) return {};
    if (Coupling->Operation)
    {
        for (std::size_t I=0;I<R.Stock.Count;++I)
            if (R.Stock.Members[I].Ref.Item==Coupling->Item) return {};
        if (Coupling->Item==R.Source.Item || Coupling->Item==R.Offcut.Item ||
            Coupling->Operation==R.Delivered.Context) return {};
    }
    return Visit{*Beam,*Coupling,H.Bay.World,H.Bay.Site,H.Machinery};
}

inline std::string JournalKey(Key Value)
{
    char Hex[16]{};
    const auto Count=std::to_chars(Hex,Hex+16,Value,16).ptr-Hex;
    return std::string(32-Count,'0')+std::string(Hex,Count);
}

// Host sightline witness for Headway::Book::Observe. No speculative map or
// journal entry on approach, a report, a page read or another player's visit.
struct Sighting
{
    Key World=0, Site=0, Version=0, Sequence=0;
    std::string EventId, WorldId, Observer;
    unsigned Generation=0, Authored=0;
    Trace Seen{};
    bool Visible=false, Committed=false;
};
template<class Fact, class Scope>
std::optional<Fact> Observation(const History& H,const Sighting& E,const std::string& Id,const Scope& Who)
{
    if (!H.Valid() || !Who.Valid() || !E.Visible || !E.Committed || !E.Sequence ||
        (E.Seen!=Trace::Wheel && E.Seen!=Trace::Wall && E.Seen!=Trace::Stones) ||
        E.World!=H.Bay.World || E.Site!=H.Bay.Site || E.Version!=H.Bay.SiteVersion ||
        E.EventId!=Id || E.WorldId!=Who.World || E.Observer!=Who.Observer ||
        E.Generation!=Who.Generation || E.Authored!=Who.Authored) return {};
    using Source=decltype(Fact{}.Kind);
    return Fact{1,Source::ObservedSite,E.WorldId,E.Observer,Id,JournalKey(E.Site),
                E.Generation,E.Authored,E.Sequence,true};
}
}
