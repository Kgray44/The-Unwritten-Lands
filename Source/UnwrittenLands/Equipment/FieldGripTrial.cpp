#include "FieldCamera.h"
#include "../Character/ExplorerExpression.h"
#include "BoneContainer.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"

void UFieldGripTrial::NativePostEvaluateAnimation()
{
    Super::NativePostEvaluateAnimation();
    const auto* Kit=Equipment.Get();
    auto* Body=GetSkelMeshComponent();
    FVector Left,Right;
    float Weight;
    if (!Kit || !Body || !Kit->GripTargets(Left,Right,Weight) || Body->IsSimulatingPhysics() ||
        Body->GetPredictedLODLevel()>2 || !Body->GetAnimInstance() || Body->GetAnimInstance()->IsAnyMontagePlaying()) return;
    auto* Walker=Cast<ACharacter>(Body->GetOwner());
    if (!Walker || Walker->IsPlayingRootMotion()) return;
    const auto* Expression=Walker->FindComponentByClass<UExplorerExpression>();
    if (Expression && Expression->Expression.Gesture!=EExplorerGesture::Idle) return;

    auto* Asset=Body->GetSkeletalMeshAsset();
    const auto& Required=GetRequiredBones();
    auto& Bones=Body->GetEditableComponentSpaceTransforms();
    if (!Asset || !Required.IsValid() || Required.GetAsset()!=Asset || Bones.Num()!=Asset->GetRefSkeleton().GetNum()) return;
    const auto& Skeleton=Asset->GetRefSkeleton();
    auto Fit=[&](FName Arm,FName Forearm,FName Wrist,FName Finger,FVector Target,double Side)
    {
        const int32 A=Skeleton.FindBoneIndex(Arm),B=Skeleton.FindBoneIndex(Forearm);
        const int32 C=Skeleton.FindBoneIndex(Wrist),D=Skeleton.FindBoneIndex(Finger);
        for (int32 I : {A,B,C,D}) if (!Bones.IsValidIndex(I) || !Required.Contains(FBoneIndexType(I))) return;
        auto Position=[&](int32 I){return Bones[I].GetLocation();};
        auto Turn=[&](int32 Parent,int32 Child,FVector Dir)
        {
            const auto Delta=FQuat::FindBetweenVectors(Position(Child)-Position(Parent),Dir);
            const auto Pivot=Position(Parent);
            const auto Rotation=FQuat::Slerp(FQuat::Identity,Delta,Weight);
            for (FBoneIndexType Bone : Required.GetBoneIndicesArray())
            {
                if (Bone!=Parent && !Skeleton.BoneIsChildOf(Bone,Parent)) continue;
                auto& T=Bones[Bone];
                T.SetLocation(Pivot+Rotation.RotateVector(T.GetLocation()-Pivot));
                T.SetRotation((Rotation*T.GetRotation()).GetNormalized());
            }
        };
        const FVector Origin=Position(A);
        const FVector ToTarget=Body->GetComponentTransform().InverseTransformPosition(Target)-Origin;
        const double Upper=(Position(B)-Origin).Size(),Lower=(Position(C)-Position(B)).Size();
        if (Upper<1. || Lower<1. || ToTarget.Size()<1.) return;
        const double Reach=FMath::Clamp(ToTarget.Size(),FMath::Abs(Upper-Lower)+.1,Upper+Lower-.1);
        const double Along=(Upper*Upper-Lower*Lower+Reach*Reach)/(2.*Reach);
        const FQuat Basis=Body->GetComponentQuat().Inverse()*Walker->GetActorQuat();
        const FVector Forward=ToTarget.GetSafeNormal();
        const FVector Pole=FVector::VectorPlaneProject(Basis.RotateVector({0.,Side*.7,-1.}),Forward).GetSafeNormal();
        const FVector Elbow=Origin+Forward*Along+Pole*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along*Along));
        Turn(A,B,Elbow-Origin);
        Turn(B,C,Origin+Forward*Reach-Position(B));
        Turn(C,D,Basis.RotateVector({1.,-.35*Side,.38}));
    };
    Fit(TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),TEXT("middle_01_l"),Left,-1.);
    Fit(TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),TEXT("middle_01_r"),Right,1.);
}
