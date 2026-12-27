#pragma once
#include "Sight.h"
#if __has_include("../Fellowship/Visit.h")
#include "../Fellowship/Visit.h"

namespace Echoes
{
// Optional paired leaf. On the host, resolve the current visit at the time
// of recognition. Core owns any event transaction. Never accept a guest's
// asserted line of sight, actor key or profile path as a server grant.
struct Observer
{
    const Fellowship::Visit& Connection;
    Fellowship::Link From;
    const Fellowship::Descriptor& Live;
    const Fellowship::Grant& Policy;
    const Audience& Who;

    bool Allows(const Site& S) const
    {
        const auto& B=S.Past.Bay;
        return S.Past.Valid() && S.Terrain==Who.Digest && Live.World==B.World && Live.Land.Id==Who.Land && Live.Land.Terrain==Who.Digest &&
            Live.Land.Authored>0 && unsigned(Live.Land.Authored)==Who.Authored &&
            From.Actor==Who.Actor && Connection.Allows(From,Live,Policy,Fellowship::Right::Observe,B.Site);
    }

    // Read the physical evidence *after* checking rights. The callback
    // supplies an authoritative result for this exact, currently mounted site.
    template<class Look>
    std::optional<Sighting> Inspect(const Site& S,const Look& Read) const
    {
        if (!Allows(S)) return {};
        const auto Seen=Read(S);
        if (!Seen || !Allows(S)) return {};
        return Witness(S,Who,*Seen);
    }

    // Re-check the original subject and visit after admission, including a
    // late result or redelivery. Headway alone deduplicates by observer/site.
    bool MayDeliver(const Site& S,const Sighting& Fact) const
    {
        const auto Expected=Witness(S,Who,Fact.Seen);
        return Expected && Allows(S) && Fact.Visible && Fact.Committed && Fact.Sequence &&
            Fact.EventId.size()==32 && Fact.EventId.find_first_not_of("0123456789abcdef")==std::string::npos &&
            Fact.EventId.find_first_not_of('0')!=std::string::npos &&
            Fact.World==Expected->World && Fact.Site==Expected->Site && Fact.Version==Expected->Version &&
            Fact.WorldId==Expected->WorldId && Fact.Observer==Expected->Observer &&
            Fact.Generation==Expected->Generation && Fact.Authored==Expected->Authored;
    }
};
}
#endif
