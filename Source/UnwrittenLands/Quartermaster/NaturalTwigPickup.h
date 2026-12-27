#pragma once
#include "NaturalTwigMaterial.h"
#include "WorldGatherInventory.h"

namespace Quartermaster {
// Value-only handoff from a future authoritative native component registry.
// Binding is an owner-issued live registration identity, not an actor pointer,
// HISM index, render asset, arbitrary hit ID, or persistent source identity.
// WorldRevision is the aggregate transaction revision, distinct from the
// individual SourceRevision; both are checked by their respective owners.
struct NaturalTwigTarget {
    NaturalSourceKey Key{};
    std::uint64_t SourceId=0,ItemId=0,SourceRevision=0,ShapeRevision=0,Binding=0,Place=0,WorldRevision=0;
    bool operator==(const NaturalTwigTarget&)const=default;
};
struct NaturalTwigHit {
    NaturalTwigTarget Target{};
    std::uint64_t Actor=0,Frame=0;
    bool CentreBlockingHit=false,CameraVisible=false,PawnVisible=false;
};
struct NaturalTwigAdmission {
    // The actual native owner must establish each fact from live state;
    // no default, ecology inference, request-carried flag or visual surrogate.
    bool SourceOwnerAuthorized=false,InventoryOwnerAuthorized=false,CurrentInteractionAllowed=false,
         InReach=false,ContactVerified=false,FallenOakApproved=false,WetHabitatVerified=false;
};
enum class NaturalTwigPickupStatus : std::uint8_t {Invalid,Denied,Stale,AlreadyRetired,Conflict,Capacity,Unrepresentable,Prepared};
struct NaturalTwigPickupPrepared {
    TwigMaterialEvidence Material{};
    NaturalTwigTarget Target{};
    NaturalTwigHit Hit{};
    GroundTwigObservation Observation{};
    GatherTwigIntent Intent{};
};
}

namespace Quartermaster {
// Prepare a candidate only. Current is immutable, and Candidate/Prepared are
// unchanged on refusal. Native must hold its game-thread authority/transaction
// lease, independently identify the exact live target and accepted actor,
// establish current frame reach/visibility/contact, supply the existing
// admitted source and material evidence, and reserve distinct transaction and
// history IDs. A Prepared result does not mutate the physical source or
// inventory owner. Only the actual coherent owner may publish both together.
// No Replay is promised here: existing WorldGatherReceipt does not persist
// complete native shape/custody/interaction evidence. A retired source needs
// historical receipt recovery, not a fresh pickup grant.
inline NaturalTwigPickupStatus PrepareNaturalTwigPickup(const WorldGatherInventory& Current,
    const NaturalSourceRegistry& Registry,const TwigMaterialSpec& Spec,const TwigGeometry& Geometry,
    const MoistureState& Moisture,const TwigMaterialExpectation& ExpectedMaterial,
    const NaturalTwigTarget& Target,const NaturalTwigHit& Hit,std::uint64_t AcceptedActor,std::uint64_t CurrentFrame,
    const GatherTwigIntent& Intent,NaturalTwigAdmission Access,WorldGatherInventory& Candidate,NaturalTwigPickupPrepared& Prepared)
{
    using T=NaturalTwigPickupStatus;
    if(&Current==&Candidate)return T::Invalid;
    if(!Access.SourceOwnerAuthorized||!Access.InventoryOwnerAuthorized||!Access.CurrentInteractionAllowed||
       !Access.InReach||!Access.ContactVerified||!Access.FallenOakApproved||!Access.WetHabitatVerified||
       !Hit.CentreBlockingHit||!Hit.CameraVisible||!Hit.PawnVisible||!AcceptedActor||Hit.Actor!=AcceptedActor||
       Intent.Actor!=AcceptedActor)return T::Denied;
    if(!CurrentFrame||Hit.Frame!=CurrentFrame||Intent.WorldRevision!=Target.WorldRevision)return T::Stale;
    if(!Target.Binding||!Target.Place||!Target.WorldRevision||Hit.Target!=Target||
       Target.Key!=ExpectedMaterial.Key||Target.SourceId!=ExpectedMaterial.SourceId||
       Target.ItemId!=ExpectedMaterial.ItemId||Target.SourceRevision!=ExpectedMaterial.SourceRevision||
       Target.ShapeRevision!=ExpectedMaterial.ShapeRevision||Intent.Source!=Target.SourceId||Intent.Item!=Target.ItemId||
       Intent.World!=Target.Key.Context.DomainWorld||Current.World!=Intent.World||
       !Intent.History||!Intent.Transaction||Intent.History==Geometry.History||Intent.History==Intent.Transaction)return T::Invalid;
    const auto M=ReadNaturalTwigMaterial(Registry,Spec,Geometry,Moisture,ExpectedMaterial,true);
    if(M.Status==TwigMaterialStatus::Unrepresentable)return T::Unrepresentable;
    if(M.Status!=TwigMaterialStatus::Ready||!M.WaterMilligrams)return T::Invalid;
    // Future world namespace owner independently reserves these IDs. At a
    // minimum they must not consume any source/item allocation on this page.
    for(auto Id:{Intent.History,Intent.Transaction,Intent.Stack,Intent.Actor,Target.Place,Geometry.History,Geometry.Custodian})
        if(NaturalGrantContains(Registry.Grant,Id)||Id==Registry.Grant.Reservation)return T::Invalid;
    const auto D=ReadWorldGatherSource(Current,Target.SourceId);
    if(D==WorldGatherSourceDisposition::Invalid)return T::Invalid;
    if(D==WorldGatherSourceDisposition::Retired)return T::AlreadyRetired;
    const GroundTwigObservation O{Intent.World,Target.WorldRevision,M.SourceId,M.Key.Identity.Parent,
        Target.Place,M.Material.Material,M.DryMilligrams,M.WaterMilligrams,M.Geometry.LengthMm,M.Geometry.ConditionPpm,
        true,Access.FallenOakApproved,Access.WetHabitatVerified,Access.ContactVerified};
    // Only the existing bounded gather event owner performs the transition.
    // One local copy prevents failure from publishing or partially changing
    // the caller's candidate; no second live inventory or persistence owner.
    auto Next=Current;
    const auto Result=CommitWorldGather(Next,O,Intent,{true,true,true});
    switch(Result){
        case WorldGatherResult::Applied:break;
        case WorldGatherResult::Stale:return T::Stale;
        case WorldGatherResult::Denied:return T::Denied;
        case WorldGatherResult::Capacity:return T::Capacity;
        case WorldGatherResult::Replay:
        case WorldGatherResult::Conflict:return T::Conflict;
        default:return T::Invalid;
    }
    Candidate=Next;Prepared={M,Target,Hit,O,Intent};return T::Prepared;
}
}
