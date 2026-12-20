#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

// Local muzzle aim only. Never feeds back into habitat, appetite or movement.
struct FMarramBite
{
    TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Patch;
    TWeakObjectPtr<UStaticMesh> Asset;
    int32 Item=INDEX_NONE,Blade=INDEX_NONE;
    FTransform Grass=FTransform::Identity;
    double Yaw=0.,Gap=2.;
    FVector BaseCm[3]{};
    FVector TipsCm[3]{};

    double WorstGap(const FVector& Point) const
    {
        double Worst=0.;
        for (int32 L=0;L<3;++L)
            Worst=FMath::Max(Worst,FVector::Dist(Point,FMath::ClosestPointOnSegment(Point,BaseCm[L],TipsCm[L])));
        return Worst;
    }

    bool Current(const AActor& Owner) const
    {
        auto* Batch=Patch.Get();
        FTransform Pose;
        return !Owner.IsHidden() && Batch && Batch->GetOwner()==&Owner && Batch->IsRegistered() &&
            Batch->IsVisible() && !Batch->bHiddenInGame && Asset.IsValid() &&
            Batch->GetStaticMesh()==Asset.Get() && Batch->GetInstanceTransform(Item,Pose,true) &&
            Pose.Equals(Grass,.0001);
    }
};

namespace Wilds::Browse
{
inline FVector Jaw() { return FVector(13.464,0.,2.746); }
}
