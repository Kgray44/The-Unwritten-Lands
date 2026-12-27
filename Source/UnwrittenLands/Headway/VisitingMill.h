#pragma once
#include "ObservedMill.h"
#include "UnwrittenLands/Fellowship/Visit.h"

namespace Headway
{
// Optional owner-side filter before Echoes addresses a committed event.
// Public fields only. Neither the reader's private profile nor their book
// enters the host. Use only with the Echoes JournalKey(actor) binding.
struct VisitAddress
{
    std::string World, Observer;
    Word Generation{}, Authored{};

    bool Valid() const { return Key(World) && Key(Observer) && Generation && Authored; }
    bool Matches(const Scope& Local) const
    {
        return Valid() && World==Local.World && Observer==Local.Observer &&
            Generation==Local.Generation && Authored==Local.Authored;
    }
};

inline VisitAddress AddressOf(const Fellowship::Island& Land,Fellowship::Key Actor)
{
    if (Land.Authored<=0 || !Land.Terrain || !Actor) return {};
    std::string World;
    for (auto Part : Land.Id) World+=Echoes::JournalKey(Part).substr(24);
    return {World,Echoes::JournalKey(Actor),Land.Terrain,Word(Land.Authored)};
}

// Resolve From, Current and Live again at dispatch from the ready controller.
// Target is the connection captured when Echoes addressed this delivery.
// Never readdress a queued message to a replacement connection. A replay
// needs a fresh owner lookup. The recipient still uses ObservedMill locally.
inline bool MayDeliverMill(const Echoes::History& Pinned,const Echoes::Sighting& Committed,
                           Fellowship::Link Target,const Fellowship::Visit& Session,
                           Fellowship::Link From,const Fellowship::Descriptor& Live,
                           const Fellowship::Grant& Current)
{
    if (From!=Target || Live.World!=Pinned.Bay.World ||
        !Session.Allows(From,Live,Current,Fellowship::Right::Observe,Pinned.Bay.Site) ||
        !Key(Committed.EventId)) return false;
    return Echoes::Observation<Observation>(Pinned,Committed,Committed.EventId,
        AddressOf(Live.Land,From.Actor)).has_value();
}
}
