#pragma once

#include "CoreMinimal.h"
#include "NaturalTwigPickup.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "Templates/Function.h"

class AActor;
class AHorizonController;
class UStaticMesh;
class UStaticMeshComponent;

namespace Quartermaster {
// Input is resolved by the actual world generation/material/identity owner.
// No decorative scatter discovery, asset-name inference or invented species.
// The exact mesh/pose must be independently qualified as one detached solid
// object, including visibility collision and measured reference geometry.
struct FNaturalTwigNativeSource {
    TwigMaterialSpec Material{};
    TwigGeometry Geometry{};
    FTransform Pose=FTransform::Identity;
    UStaticMesh* Mesh=nullptr;
    FString QualifiedMeshPath;
    uint64 Place=0;
    bool SourceOwnerApproved=false,AssetPoseContactApproved=false,FallenOakApproved=false,WetHabitatVerified=false;
};
enum class ENaturalTwigRegister : uint8 {Denied,Invalid,Retired,AlreadyRegistered,Registered};
enum class ENaturalTwigUse : uint8 {Unavailable,Unrecognized,RecognizedRefused,Prepared};
struct FNaturalTwigNativeRequest {
    MoistureState Moisture{};
    TwigMaterialExpectation Expected{};
    GatherTwigIntent Intent{};
    uint64 AcceptedActor=0;
    bool InteractionAuthorized=false,SourceOwnerAuthorized=false,InventoryOwnerAuthorized=false,ContactCurrentlyVerified=false;
};

// Dormant source-only standalone owner. No singleton, startup, console flag,
// gameplay installation or save hook. The private reviewed world owner must
// create it under its own game-thread transaction lease, and Close at teardown.
// It owns only transient individual components, never a second inventory.
class FNaturalTwigNativeOwner final {
public:
    FNaturalTwigNativeOwner()=default;
    ~FNaturalTwigNativeOwner();
    FNaturalTwigNativeOwner(const FNaturalTwigNativeOwner&)=delete;
    FNaturalTwigNativeOwner& operator=(const FNaturalTwigNativeOwner&)=delete;

    bool Open(AActor& Host,const NaturalSourceRegistry& Registry,bool ReviewedPrivateOwnerAuthorized);
    bool Close();
    ENaturalTwigRegister Register(const FNaturalTwigNativeSource& Source,const MoistureState& Moisture,
        const TwigMaterialExpectation& Expected,const WorldGatherInventory& Current);
    bool Unregister(const NaturalSourceKey& Key);

    // Existing accepted ordinary Use edge only. Unavailable is NOT an
    // authorization for construction fallback. Only Unrecognized is a proven
    // unrelated target. A registered component that fails checks consumes Use.
    // Intent/history/actor/transaction IDs and current moisture are resolved by
    // the actual inventory/world owner after the exact live hit, under the
    // same game-thread lease. Resolver is read-only (no reentrant gameplay
    // changes) and its result is rechecked against the registered key.
    ENaturalTwigUse TryPrepare(AHorizonController& PC,const WorldGatherInventory& Current,
        TFunctionRef<bool(const TwigGeometry&,uint64,FNaturalTwigNativeRequest&)> ResolveCurrentOwnerRequest,
        WorldGatherInventory& Candidate,NaturalTwigPickupPrepared& Prepared);

    // No visual retirement before external coherent commit. The callback
    // must independently authenticate the complete prepared source/key/
    // material/custody evidence committed by the actual world/save owner,
    // not merely compare numeric inventory receipt fields.
    bool PublishRetirement(const NaturalTwigPickupPrepared& P,const WorldGatherInventory& Committed,
        TFunctionRef<bool(const NaturalTwigPickupPrepared&)> VerifyAggregateCommit);

private:
    struct FEntry {
        FNaturalTwigNativeSource Source{};
        TWeakObjectPtr<UStaticMeshComponent> Component;
        uint64 Binding=0;
    };
    bool Ready()const;
    bool Live(const FEntry& Entry)const;
    static void Destroy(FEntry& Entry);
    TWeakObjectPtr<AActor> Host;
    NaturalSourceRegistry Registry{};
    TArray<FEntry> Entries;
    uint64 LastBinding=0;
    bool Busy=false;
};
}
