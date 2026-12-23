#pragma once
#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"

// Map a fitted actor-space point from the skeletal reference pose into this
// frame's evaluated bone pose. The backpack uses the same reference-pose fit;
// keep tool and strap geometry independent of the capsule's rigid transform.
namespace BodyMount {
inline bool Delta(const ACharacter& Walker,FName Bone,FTransform& Out)
{
    const auto* Body=Walker.GetMesh();
    if(!Body||!Body->IsRegistered()||!Body->GetSkeletalMeshAsset()||Body->GetBoneIndex(Bone)==INDEX_NONE)return false;
    const FTransform RestBone(Body->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Bone));
    const FTransform Bind(Walker.GetBaseRotationOffset(),Walker.GetBaseTranslationOffset(),Body->GetRelativeScale3D());
    const FTransform Live=Body->GetSocketTransform(Bone,RTS_World).GetRelativeTransform(Walker.GetActorTransform());
    const FTransform Fit=FTransform::Identity.GetRelativeTransform(RestBone*Bind);
    Out=Fit*Live;
    return Out.IsValid()&&!Out.GetLocation().ContainsNaN()&&Out.GetLocation().SizeSquared()<200.*200.;
}
inline FVector Point(const ACharacter& Walker,FName Bone,FVector Rest)
{
    FTransform Shift;if(!Delta(Walker,Bone,Shift))return Rest;
    return Shift.TransformPosition(Rest);
}
}
