#pragma once

#include "CoreMinimal.h"

class ALivingWilds;
class UPoseableMeshComponent;
class USkeletalMesh;
struct FWildSite;
namespace Wilds { struct Pose; }

// Local presentation of one census member. No habitat, simulation or collision.
struct FResidentPine
{
    TSharedPtr<struct FPineBind> Bind;
    TWeakObjectPtr<UPoseableMeshComponent> Mesh;
    bool Visible() const;
    void Clear();
    bool Present(ALivingWilds& Owner, USkeletalMesh* Body, const FWildSite& Site,
                 const Wilds::Pose& Pose, FVector Center, double Scale, double Now, bool Audit);
};
