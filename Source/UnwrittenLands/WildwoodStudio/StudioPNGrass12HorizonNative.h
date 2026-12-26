#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "HanamiQualifiedHorizonGrass.h"
#include "StudioPNGrass12WindNative.h"
#include "UObject/StrongObjectPtr.h"

class AActor;
class UPrimitiveComponent;
class UStaticMesh;
class UHierarchicalInstancedStaticMeshComponent;
namespace WildwoodStudio {
// Independent optional supplement, NOT a second canonical ecology owner.
// The existing world planner supplies the actual residual stock and a plan
// built only against its immutable complete canonical tile and crown halo.
class FStudioPNGrass12Horizon {
public:
    using Patch=HanamiQualifiedHorizonGrass::PatchPlan;
    using Budget=HanamiHorizonEcology::Budget;
    struct Seal { FString Relative, SHA1; };
    struct Approval {
        FString PhysicalSourceAndMotionReceipt,RuntimeTransferReceipt;
        TArray<Seal> Packages;
        // Native count is independent of the earlier two-channel sampling.
        std::array<unsigned,4> ActualNativeUVCounts{};
        HanamiQualifiedHorizonGrass::QualifiedSource Source;
        HanamiPNGrass12Wind::Law Wind;
        bool ActualOpticalAccepted=false;
    };
    bool Begin(AActor& Owner,const Approval& Approved,Budget Residual,bool ExplicitPrivateScope,bool LegacyHorizonActive);
    // A single pending chunk; actual heel rays staged across ticks. Caller
    // must revalidate same canonical/crown generation before each Advance.
    bool Queue(Patch Candidate,uint64 CanonicalGeneration);
    bool Advance(AActor& Owner,UPrimitiveComponent& Surface,uint64 CurrentCanonicalGeneration,const FVector2D& OwnerMps);
    void RetainSelected(AActor& Owner,const std::vector<HanamiQualifiedHorizonGrass::ChunkChoice>& Current);
    void Forget(AActor& Owner,FIntPoint Key);
    void End(AActor& Owner);
    bool Active()const{return Mesh.Get()!=nullptr;}
private:
    struct Resident { TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Group; Patch Plan; };
    TMap<FIntPoint,Resident> Residents;
    TStrongObjectPtr<UStaticMesh> Mesh;
    TWeakObjectPtr<AActor> WorldOwner;
    HanamiQualifiedHorizonGrass::QualifiedSource Source;
    FStudioPNGrass12Wind Wind;
    Budget Limit{};
    Patch Pending{};
    uint64 Generation=0;
    unsigned Cursor=0,FailedRays=0;
    double MaxRayCm=0.;
    void Cancel();
    bool Publish(AActor& Owner,UPrimitiveComponent& Surface);
};
}
