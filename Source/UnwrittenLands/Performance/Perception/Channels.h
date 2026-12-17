#pragma once
#include "Relevance.h"
#include "../Streaming/ChunkWork.h"
#include "../Observatory/ViewJournal.h"
#include <span>

namespace Unwritten::Perception
{
using FMask=std::uint32_t;
enum class EChannel : unsigned
{
    Canonical, Abstract, Prepared, Asset, Cpu, Gpu, Component, Visual, Shadow, Reflection,
    Indirect, Sky, DistanceField, RayScene, Light, Audio, Collision, Authority, Interaction,
    Cosmetic, Replication, Predict, Count
};
constexpr FMask Bit(EChannel C) { return FMask{1}<<static_cast<unsigned>(C); }
constexpr auto Lighting=Bit(EChannel::Shadow)|Bit(EChannel::Reflection)|Bit(EChannel::Indirect)|
    Bit(EChannel::Sky)|Bit(EChannel::DistanceField)|Bit(EChannel::RayScene)|Bit(EChannel::Light);
constexpr auto PhysicalChannels=Bit(EChannel::Collision)|Bit(EChannel::Authority)|Bit(EChannel::Interaction);
constexpr auto Count=static_cast<unsigned>(EChannel::Count);
static_assert(Count<32);
enum EReason : FMask
{
    World=1, Direct=2, Horizon=4, Turning=8, Approaching=16, Recent=32, Contributes=64,
    Audible=128, Safety=256, Causal=512, Connection=1024, Dependency=2048, Uncertain=4096,
    OcclusionHint=8192, Ridge=16384
};

struct FRegion
{
    // O02 recipe fields preserve override and asset revisions. Region ID
    // works beyond its 16x16 queue without pretending v5 can use v3 terrain.
    Streaming::FRecipe Recipe;
    std::int64_t X{},Y{};
    std::uint64_t LocalId{};
    bool operator==(const FRegion&) const = default;

    std::optional<Streaming::FIdentity> LegacyChunk(Streaming::ELayer Layer) const
    {
        if (!Recipe.Valid() || LocalId || X < -8 || X>=8 || Y < -8 || Y>=8) return {};
        Streaming::FChunk Chunk{int(X),int(Y),Layer};
        if (!Chunk.Valid()) return {};
        return Streaming::FIdentity{Recipe,Chunk};
    }
};

struct FToken
{
    FRegion Id{};
    std::uint64_t Epoch{}, Serial{};
    EChannel Channel{EChannel::Count};
    bool operator==(const FToken&) const = default;
};

struct FView
{
    FProjection Projection;
    FPoint Eye;
    FForecast Forecast;
    std::uint64_t CutEpoch{};
    bool Cut{};
};

struct FObservation
{
    std::uint64_t Epoch{}, CutEpoch{}, Frame{};
    bool Hidden{};
    bool CanDeferDetail(std::uint64_t WorldEpoch, const FView& V, std::uint64_t Now) const
    {
        return Hidden && Epoch && Epoch==WorldEpoch && V.CutEpoch && V.CutEpoch==CutEpoch &&
               !V.Cut && V.Projection.Valid && Frame && Frame<=Now && Now-Frame<=2;
    }
};

struct FPlayer
{
    FPoint Position;
    double Radius; // include motion, stopping, jump, landing and interaction allowance
};

struct FDemand
{
    FMask Required{}, Optional{};
    std::array<FMask,Count> Reasons{};
    std::uint32_t DirectViews{}, PredictedViews{}, PlayerUnion{}, Connections{};
    bool Overflow{};

    void Need(FMask Mask, FMask Reason, bool Hard=true)
    {
        if (Hard) Required|=Mask;
        else Optional|=Mask;
        Optional&=~Required;
        for (unsigned I=0;I<Count;++I) if (Mask & (FMask{1}<<I)) Reasons[I]|=Reason;
    }

    void CloseDependencies()
    {
        // Explicit realization edges. A shadow proxy need not be a visual
        // mesh. Logical collision and voice residency never imply GPU demand.
        for (bool Hard:{true,false})
        {
            const auto Has=[&](FMask M){return ((Hard ? Required : Optional)&M)!=0;};
            if (Has(Bit(EChannel::Visual)|Lighting))
                Need(Bit(EChannel::Gpu)|Bit(EChannel::Component),Dependency,Hard);
            if (Has(Bit(EChannel::Collision)|Bit(EChannel::Interaction)))
                Need(Bit(EChannel::Component)|Bit(EChannel::Authority),Dependency,Hard);
            if (Has(Bit(EChannel::Component)|Bit(EChannel::Gpu)|Bit(EChannel::Audio)))
                Need(Bit(EChannel::Asset)|Bit(EChannel::Cpu),Dependency,Hard);
            if (Has(Bit(EChannel::Cpu)|Bit(EChannel::Predict)|Bit(EChannel::Cosmetic)))
                Need(Bit(EChannel::Prepared),Dependency,Hard);
        }
    }
};

struct FInputs
{
    // Only local reference views, never a remote camera or detached inspector.
    std::span<const FView> Views;
    std::span<const FPlayer> AuthorityPlayers;
    FMask IndirectMask{}; // union supplied separately from direct view tests
    std::uint32_t InterestedConnections{}; // supplied by authority only
    bool IndirectKnown{}, CoarseHorizon{}, AudibleSource{}, CausalEntity{}, RecentlySeen{}, RevealSoon{};
};

inline FDemand Evaluate(const FBounds& Bounds, const FInputs& In)
{
    FDemand D;
    D.Need(Bit(EChannel::Canonical)|Bit(EChannel::Abstract),World);
    if (In.CausalEntity) D.Need(PhysicalChannels,Causal);
    if (In.InterestedConnections)
    {
        D.Connections=In.InterestedConnections;
        D.Need(Bit(EChannel::Replication)|Bit(EChannel::Authority),Connection);
    }
    if (In.AuthorityPlayers.size()>32)
    {
        D.Overflow=true;
        D.Need(PhysicalChannels,Uncertain);
    }
    else for (unsigned I=0; I<In.AuthorityPlayers.size(); ++I)
    {
        const auto& P=In.AuthorityPlayers[I];
        if (!Bounds.Touches(P.Position,P.Radius)) continue;
        D.PlayerUnion|=FMask{1}<<I;
        D.Need(PhysicalChannels,Safety);
    }
    if (In.AudibleSource) D.Need(Bit(EChannel::Audio),Audible);
    if (!In.Views.empty())
    {
        if (!In.IndirectKnown) D.Need(Lighting,Uncertain);
        else D.Need(In.IndirectMask&Lighting,Contributes);
        if (In.CoarseHorizon) D.Need(Bit(EChannel::Visual),Horizon);
        if (In.RecentlySeen) D.Need(Bit(EChannel::Prepared),Recent,false);
        if (In.RevealSoon) D.Need(Bit(EChannel::Predict),Ridge,false);
    }
    if (In.Views.size()>32)
    {
        D.Overflow=true;
        D.Need(Bit(EChannel::Visual)|Lighting,Uncertain);
    }
    else for (unsigned I=0; I<In.Views.size(); ++I)
    {
        const auto& V=In.Views[I];
        if (V.Projection.Potential(Bounds))
        {
            D.DirectViews|=FMask{1}<<I;
            D.Need(Bit(EChannel::Visual),V.Projection.Valid && Bounds.Valid() ? Direct : Uncertain);
        }
        else if (!V.Cut && V.Forecast.Potential(V.Projection,V.Eye,Bounds))
        {
            D.PredictedViews|=FMask{1}<<I;
            D.Need(Bit(EChannel::Predict),Turning|Approaching,false);
        }
    }
    D.CloseDependencies();
    return D;
}

// Companion ledger, never an alternative work queue. O02 owns worker slots,
// cancellation, bytes and physical readiness. Only reported completions count.
struct FChannelState
{
    FToken Ticket{};
    std::uint64_t RequestedAt{}, ReadyAt{}, KeepUntil{};
    FMask Reasons{};
    bool Requested{}, Ready{}, Active{}, Retiring{};
    bool Begin(FToken New, std::uint64_t At, FMask Why)
    {
        if (!New.Epoch || !New.Serial || static_cast<unsigned>(New.Channel)>=Count ||
            !Why || Active || Retiring || Requested ||
            New.Epoch<Ticket.Epoch || (New.Epoch==Ticket.Epoch && New.Serial<=Ticket.Serial)) return false;
        *this={New,At,0,0,Why,true,false,false,false};
        return true;
    }
    bool Confirm(const FToken& T, std::uint64_t At, bool Proven)
    {
        if (!Requested || Ready || Retiring || !Proven || T!=Ticket || At<RequestedAt) return false;
        Ready=true;
        ReadyAt=At;
        return true;
    }
    bool Activate(const FToken& T, std::uint64_t HoldUntil, bool DependenciesReady)
    {
        if (!Ready || Active || Retiring || !DependenciesReady || T!=Ticket || HoldUntil<ReadyAt) return false;
        Active=true;
        KeepUntil=HoldUntil;
        return true;
    }
    bool Cancel(const FToken& T)
    {
        if (T!=Ticket || !Requested || Active || Retiring) return false;
        Requested=Ready=false;
        Retiring=true;
        return true;
    }
    bool Retire(std::uint64_t Now, bool Required, const FChannelState* Replacement=nullptr)
    {
        if (!Active || Retiring || Now<KeepUntil) return false;
        if (Required && (!Replacement || Replacement==this || !Replacement->Active || Replacement->Retiring ||
            Replacement->Ticket.Id!=Ticket.Id || Replacement->Ticket.Channel!=Ticket.Channel ||
            Replacement->Ticket.Epoch!=Ticket.Epoch ||
            Replacement->Ticket.Serial<=Ticket.Serial || Replacement->ReadyAt>Now)) return false;
        Active=Requested=false;
        Retiring=true;
        return true;
    }
    bool Release(const FToken& T, bool WorkerDrained, bool FenceComplete, unsigned OtherOwners)
    {
        if (T!=Ticket || !Retiring || !WorkerDrained || !FenceComplete || OtherOwners) return false;
        Ready=Retiring=false;
        return true;
    }
};

struct FSnapshot
{
    // The O00 frame key belongs to the reference view, never to the inspector.
    std::optional<Observatory::FViewSample> Reference;
    std::uint64_t SampleFrame{}, Considered{}, Outside{}, Potential{}, Unknown{};
    std::optional<std::uint64_t> Defined, Prepared, CpuResident, GpuResident, Components,
        Simulating, Colliding, Submitted, Visible, Indirect, Replicated;
    std::optional<double> TraversalUs, PredictionUs, OcclusionUs;
    bool Complete{}, Photograph{};
    bool MayDisplay(bool OptedIn) const { return OptedIn && !Photograph && Complete; }
};
}
