#pragma once

#include "CoreMinimal.h"

class ALivingWilds;
class AIsland;
class UPoseableMeshComponent;
class USkeletalMesh;
struct FWildSite;
namespace Wilds { struct Pose; }

// Local presentation of one census member. No habitat, simulation or collision.
struct FResidentRabbit
{
    TSharedPtr<struct FRabbitBind> Bind;
    TWeakObjectPtr<UPoseableMeshComponent> Mesh;
    bool Visible() const;
    void Clear();
    bool Present(ALivingWilds& Owner, const AIsland& Island, USkeletalMesh* Body, const FWildSite& Site,
                 const Wilds::Pose& Pose, double Scale, double Now, double Distance, bool Audit);
};
