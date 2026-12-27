#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace Keystone
{
using Key = std::uint64_t;

// Permanent names and semantic revisions. Never persist an enum ordinal,
// a translated name, a mesh index or an unqualified inventory code.
struct Pin
{
    std::string_view Id;
    Key Revision;
    bool operator==(const Pin&) const = default;
};
inline constexpr Pin Oak{"material.wood.oak",1}, Stone{"material.stone.unclassified",1};
inline constexpr Pin Twig{"object.natural.twig",1}, Tiller{"component.model.tiller",1};
inline constexpr Pin Timber{"stock.timber",1}, Beam{"stock.timber.sawn",3}, Rock{"object.natural.stone",1};
inline constexpr std::array Definitions{Oak,Stone,Twig,Tiller,Timber,Beam,Rock};

enum class Domain { Unknown, NaturalGather, Practice, Model, Willowbend };
struct Legacy
{
    Domain Owner{};
    Key Schema=0, Code=0, Revision=0;
    bool operator==(const Legacy&) const = default;
};
struct Alias
{
    Legacy From;
    Pin Form;
};
inline constexpr Legacy NaturalTwig{Domain::NaturalGather,1,20,21};
inline constexpr Legacy PracticeTwig{Domain::Practice,1,70,1};
inline constexpr Legacy ModelTiller{Domain::Model,1,81,1};
inline constexpr Legacy MillLog{Domain::Willowbend,1,69,3};
inline constexpr Legacy MillStock{Domain::Willowbend,1,70,3};
inline constexpr Legacy MillStone{Domain::Willowbend,1,64,1};
inline constexpr std::array Aliases{
    Alias{NaturalTwig,Twig}, Alias{PracticeTwig,Twig}, Alias{ModelTiller,Tiller},
    Alias{MillLog,Timber}, Alias{MillStock,Beam}, Alias{MillStone,Rock}
};

enum class Resolution { Ready, MissingRevision, Unknown, Duplicate, BadTarget, Review };

// A new key for an existing physical form needs review even when both
// proposals are independently well formed. Never merge by similar spelling.
constexpr Resolution ReviewProposal(Pin proposal, Pin sameForm)
{
    if (!proposal.Revision) return Resolution::MissingRevision;
    if (proposal.Id.empty()) return Resolution::Unknown;
    for (auto pin : Definitions)
        if (proposal.Id==pin.Id) return Resolution::Duplicate;
    for (auto pin : Definitions)
        if (sameForm==pin) return Resolution::Review;
    return Resolution::Unknown;
}

constexpr Resolution Validate(std::span<const Pin> definitions, std::span<const Alias> aliases)
{
    for (std::size_t i=0; i<definitions.size(); ++i)
    {
        const auto pin=definitions[i];
        if (!pin.Revision) return Resolution::MissingRevision;
        if (pin.Id.empty()) return Resolution::Unknown;
        for (const auto& other : definitions.first(i))
            if (pin.Id==other.Id) return Resolution::Duplicate;
    }
    for (std::size_t i=0; i<aliases.size(); ++i)
    {
        const auto& entry=aliases[i];
        if (!entry.From.Schema || !entry.From.Revision) return Resolution::MissingRevision;
        if (!entry.From.Code || entry.From.Owner<=Domain::Unknown || entry.From.Owner>Domain::Willowbend)
            return Resolution::Unknown;
        for (const auto& other : aliases.first(i))
            if (entry.From==other.From) return Resolution::Duplicate;
        bool found=false;
        for (auto pin : definitions) if (pin==entry.Form) found=true;
        if (!found || entry.Form==Oak || entry.Form==Stone) return Resolution::BadTarget;
    }
    return Resolution::Ready;
}
static_assert(Validate(Definitions,Aliases)==Resolution::Ready);

struct Lookup
{
    Resolution Status;
    Legacy Original;
    Pin Form{};
};

// Stage only. Unknown and ambiguous keys keep the complete original record
// with the caller. Even a valid form mapping says nothing about species.
constexpr Lookup Resolve(Legacy key, std::span<const Alias> table=Aliases)
{
    if (!key.Revision || !key.Schema) return {Resolution::MissingRevision,key};
    if (table.data()!=Aliases.data() || table.size()!=Aliases.size())
    {
        if (auto status=Validate(Definitions,table); status!=Resolution::Ready) return {status,key};
        for (const auto& candidate : table)
            for (const auto& fixed : Aliases)
                if (candidate.From==fixed.From && candidate.Form!=fixed.Form)
                    return {Resolution::BadTarget,key};
    }
    for (const auto& entry : table)
        if (entry.From==key) return {Resolution::Ready,key,entry.Form};
    return {Resolution::Unknown,key};
}
}
