#pragma once
#include "CoreMinimal.h"
#include "StudioHanamiThe8FloorSources.h"
class AActor;class UStaticMeshComponent;
namespace WildwoodStudio::HanamiThe8FloorNative
{
struct FPlacement
{
    int32 Variant=INDEX_NONE;
    FVector2D LocalM;
    FTransform ActualPose;
    FVector Floor,Eye,LookAt;
    double Slope=0.,MaxGapCm=0.,MaxBurialCm=0.;
    int32 ActualSupports=0;
};
bool Requested();
bool Scope(AActor& Owner,FString& Dir);
bool VerifyPrivateAssets(AActor& Owner);
UStaticMeshComponent* Make(AActor& Owner,const FPlacement& Placement);
bool Read(const UStaticMeshComponent& Component,const FPlacement& Placement);
void Release(TWeakObjectPtr<UStaticMeshComponent>& Component);
}
