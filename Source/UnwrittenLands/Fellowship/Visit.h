#pragma once
#include <array>
#include <cstdint>

namespace Fellowship
{
using Key = std::uint64_t;
using Guid = std::array<std::uint32_t,4>;

// Core supplies the authenticated principal and a fresh connection serial
// within a unique host incarnation. One Visit per principal on the game thread.
struct Link
{
    Key Incarnation=0, Serial=0, Actor=0;
    bool operator==(const Link&) const = default;
};

struct Island
{
    Guid Id{};
    std::int32_t Authored=0;
    std::uint32_t Terrain=0;
    bool operator==(const Island&) const = default;
};

// Hook after AHorizonController::ServerReady_Implementation on the host.
// Local listen controllers bypass ClientReady in AHorizonMode::Admit.
template<class Controller,class World>
bool CompanionReady(const Controller& Peer,const World& Land,const Island& Expected)
{
    const auto& Id=Land.WorldId;
    return Peer.HasAuthority() && Land.HasAuthority() && Peer.GetWorld() &&
        Peer.GetWorld()==Land.GetWorld() && Land.Ready && (Peer.IsLocalController() || Peer.ClientReady) &&
        Expected.Id!=Guid{} && Expected.Id==Guid{Id.A,Id.B,Id.C,Id.D} &&
        Expected.Authored>0 && Expected.Authored==Land.AuthoredRevision &&
        Expected.Terrain && Expected.Terrain==Land.Digest;
}

struct Descriptor
{
    Island Land;
    Key World=0, Protocol=0, Content=0, Rules=0, Generation=0;
    bool operator==(const Descriptor&) const = default;
};

enum class Right { Visit, Observe, Supply, Receive, Fit };

// Host-resolved at execution. No implied invite, dismantle or personal rights.
struct Grant
{
    Key World=0, Actor=0, Rules=0, Site=0;
    bool Enter=false, Observe=false, Supply=false, Receive=false, Fit=false;
};

enum class Admission { Waiting, Ready, Busy, Stale, Denied, Expired, Protocol, Content, IslandMismatch, Rules, Refresh };

class Visit
{
    Link Bound{};
    Descriptor Expected{};
    Key Deadline=0, LastSerial=0;
    const Key Incarnation, Actor;
    bool Active=false;

    bool Invited(const Grant& G) const
    {
        return G.Enter && G.Actor==Actor && G.World==Expected.World && G.Rules==Expected.Rules;
    }

public:
    Visit(Key HostEpoch,Key Principal) : Incarnation(HostEpoch),Actor(Principal) {}
    Visit(const Visit&)=delete;
    Visit& operator=(const Visit&)=delete;

    Admission Begin(Link From,const Descriptor& Live,const Grant& Current,Key Now,Key Expires)
    {
        if (Bound.Serial) return Admission::Busy;
        if (!Actor || !Incarnation || From.Actor!=Actor || From.Incarnation!=Incarnation ||
            From.Serial<=LastSerial) return Admission::Stale;
        LastSerial=From.Serial;
        if (Now>=Expires) return Admission::Expired;
        Expected=Live;
        if (!Invited(Current) || !Live.World || !Live.Protocol || !Live.Content || !Live.Rules ||
            !Live.Generation || Live.Land.Id==Guid{} || Live.Land.Authored<=0 || !Live.Land.Terrain)
            return Admission::Denied;
        Bound=From;
        Deadline=Expires;
        return Admission::Waiting;
    }

    Admission Finish(Link From,const Descriptor& Seen,const Descriptor& Live,
                     const Grant& Current,Key Now,bool TerrainReady)
    {
        if (!Bound.Serial || From!=Bound || Active) return Admission::Stale;
        const auto Reject=[this](Admission Why) { Bound={}; return Why; };
        if (Now>=Deadline) return Reject(Admission::Expired);
        if (!Invited(Current)) return Reject(Admission::Denied);
        if (Seen.Protocol!=Expected.Protocol) return Reject(Admission::Protocol);
        if (Seen.Content!=Expected.Content) return Reject(Admission::Content);
        if (Seen.Land!=Expected.Land || Seen.World!=Expected.World) return Reject(Admission::IslandMismatch);
        if (Seen.Rules!=Expected.Rules) return Reject(Admission::Rules);
        if (Live!=Expected || Seen.Generation!=Expected.Generation) return Reject(Admission::Refresh);
        if (!TerrainReady) return Admission::Waiting;
        Active=true;
        return Admission::Ready;
    }

    // A newer generation can be observed on the same island. Mutation
    // still requires the exact revision checks of each affected owner.
    bool Allows(Link From,const Descriptor& Live,const Grant& Current,Right What,Key Site=0) const
    {
        auto Latest=Expected;
        Latest.Generation=Live.Generation;
        if (!Active || From!=Bound || !Invited(Current) || Latest!=Live ||
            Live.Generation<Expected.Generation) return false;
        if (What==Right::Visit) return true;
        if (!Site || Current.Site!=Site || !Current.Observe) return false;
        switch (What)
        {
        case Right::Observe: return true;
        case Right::Supply: return Current.Supply;
        case Right::Receive: return Current.Receive;
        case Right::Fit: return Current.Fit;
        default: return false;
        }
    }

    // Invalidate before releasing owner-held controls, offers and paired poses.
    // A delayed logout must not tear down the replacement visit.
    template<class Release>
    bool End(Link From,Release&& ReleaseTransient)
    {
        if (!Bound.Serial || From!=Bound) return false;
        Active=false;
        Bound={};
        Expected={};
        ReleaseTransient(From);
        return true;
    }
};
}
