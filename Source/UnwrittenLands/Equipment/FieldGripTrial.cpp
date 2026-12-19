#include "FieldCamera.h"
#include "../Character/ExplorerExpression.h"
#include "BoneContainer.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"

void UFieldGripTrial::NativePostEvaluateAnimation()
{
    Super::NativePostEvaluateAnimation();
    auto* Kit=Equipment.Get();
    auto* Body=GetSkelMeshComponent();
    FVector Left,Right;
    float Weight;
    if (!Kit || !Body || !Kit->Prop || Kit->Action.Lift<=0. || Body->IsSimulatingPhysics() ||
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
    // Before FinalizeBoneTransform the public socket reads the last
    // published pose, which can already include our grip. Start at the
    // current unfitted wrist instead. Authored carry sockets keep their arc.
    FVector CarryWrist;
    bool CarryByHand=false;
    if (Kit->Action.Lift<1. && Kit->Definition && Kit->Definition->CarrySocket==TEXT("hand_r"))
    {
        const FName Hand=Kit->Definition->CarrySocket;
        const int32 WristIndex=Skeleton.FindBoneIndex(Hand);
        if (Bones.IsValidIndex(WristIndex) && Required.Contains(FBoneIndexType(WristIndex)) &&
            !Body->GetSocketByName(Hand))
        {
            CarryWrist=Body->GetComponentTransform().TransformPosition(Bones[WristIndex].GetLocation());
            CarryByHand=!CarryWrist.ContainsNaN();
        }
    }
    Kit->PlaceInstrument(CarryByHand ? &CarryWrist : nullptr);
    if (!Kit->GripTargets(Left,Right,Weight)) return;
    auto Fit=[&](FName Arm,FName Forearm,FName Wrist,FName Finger,FVector Target,double Side)
    {
        const int32 A=Skeleton.FindBoneIndex(Arm),B=Skeleton.FindBoneIndex(Forearm);
        const int32 C=Skeleton.FindBoneIndex(Wrist),D=Skeleton.FindBoneIndex(Finger);
        for (int32 I : {A,B,C,D}) if (!Bones.IsValidIndex(I) || !Required.Contains(FBoneIndexType(I))) return;
        auto Position=[&](int32 I){return Bones[I].GetLocation();};
        auto Rotate=[&](int32 Parent,const FQuat& Rotation)
        {
            const auto Pivot=Position(Parent);
            for (FBoneIndexType Bone : Required.GetBoneIndicesArray())
            {
                if (Bone!=Parent && !Skeleton.BoneIsChildOf(Bone,Parent)) continue;
                auto& T=Bones[Bone];
                T.SetLocation(Pivot+Rotation.RotateVector(T.GetLocation()-Pivot));
                T.SetRotation((Rotation*T.GetRotation()).GetNormalized());
            }
        };
        auto Turn=[&](int32 Parent,int32 Child,FVector Dir)
        {
            const auto Delta=FQuat::FindBetweenVectors(Position(Child)-Position(Parent),Dir);
            Rotate(Parent,FQuat::Slerp(FQuat::Identity,Delta,Weight));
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
        if (CarryByHand && Side>0.)
        {
            // While arm rotations are still blending, the actual wrist can
            // lag its target. The instrument belongs to that wrist. Move
            // both grip points together before fitting either set of fingers.
            const FVector WristWorld=Body->GetComponentTransform().TransformPosition(Position(C));
            const FVector Offset=WristWorld-Right;
            Kit->Prop->AddWorldOffset(Offset);
            Left+=Offset;
        }
        // The support hand follows the barrel through pitch and yaw.
        // Point the palm across the underside, clear of the glass at X=8.
        const auto Instrument=Kit->Prop->GetComponentTransform().GetRelativeTransform(Body->GetComponentTransform());
        // Use only the three validated phalanges of the trial skeleton.
        // No second scan through every required bone for each joint.
        auto BendFinger=[&](int32 Parent,int32 Child,int32 End,const FVector& Direction,double Amount)
        {
            const auto Pivot=Position(Parent);
            const auto Swing=FQuat::FindBetweenVectors(Position(Child)-Pivot,Direction);
            const auto Delta=FQuat::Slerp(FQuat::Identity,Swing,Amount);
            for (const int32 Bone : {Parent,Child,End})
            {
                auto& T=Bones[Bone];
                T.SetLocation(Pivot+Delta.RotateVector(T.GetLocation()-Pivot));
                T.SetRotation((Delta*T.GetRotation()).GetNormalized());
                if (Bone==End) break;
            }
        };
        if (Side<0.)
        {
            Turn(C,D,Instrument.TransformVectorNoScale({.21,1.,.24}));
            if (Weight<=.5f) return;
            // Roll about the hand's long axis so the curled fingertips
            // rise around the barrel instead of hanging below the wrist.
            const int32 Tip=Skeleton.FindBoneIndex(TEXT("middle_03_l"));
            if (!Bones.IsValidIndex(Tip) || !Required.Contains(FBoneIndexType(Tip)) ||
                !Skeleton.BoneIsChildOf(Tip,D)) return;
            const FVector Axis=(Position(D)-Position(C)).GetSafeNormal();
            const FVector Bend=FVector::VectorPlaneProject(Position(Tip)-Position(D),Axis).GetSafeNormal();
            const FVector Up=FVector::VectorPlaneProject(Instrument.GetUnitAxis(EAxis::Z),Axis).GetSafeNormal();
            if (Axis.IsNearlyZero() || Bend.IsNearlyZero() || Up.IsNearlyZero()) return;
            const double Roll=FMath::Atan2(FVector::DotProduct(Axis,FVector::CrossProduct(Bend,Up)),FVector::DotProduct(Bend,Up));
            const FQuat Twist(Axis,Roll*FMath::SmoothStep(.5f,1.f,Weight));
            Rotate(C,Twist);
            // The relaxed grip curls through the rear display. Lay each
            // finger along the base plate (bottom Z=-4.08 cm), leaving
            // room for the pad before the last segment curls upward.
            auto Support=[&](FName KnuckleName,FName JointName,FName EndName,double Spread)
            {
                const int32 Root=Skeleton.FindBoneIndex(KnuckleName);
                const int32 Middle=Skeleton.FindBoneIndex(JointName);
                const int32 End=Skeleton.FindBoneIndex(EndName);
                for (int32 I : {Root,Middle,End})
                    if (!Bones.IsValidIndex(I) || !Required.Contains(FBoneIndexType(I))) return;
                if (Skeleton.GetParentIndex(End)!=Middle || Skeleton.GetParentIndex(Middle)!=Root ||
                    !Skeleton.BoneIsChildOf(Root,C)) return;
                const auto Base=Instrument.InverseTransformPosition(Position(Root));
                const double Length=(Position(Middle)-Position(Root)).Size()+(Position(End)-Position(Middle)).Size();
                if (Length<1.) return;
                const double Rise=FMath::Clamp((-5.3-Base.Z)/Length,-.2,.34);
                const double Amount=FMath::SmoothStep(.5f,1.f,Weight);
                BendFinger(Root,Middle,End,Instrument.TransformVectorNoScale({Spread,1.,Rise-.045}),Amount);
                BendFinger(Middle,End,End,Instrument.TransformVectorNoScale({Spread,1.,Rise+.06}),Amount);
            };
            Support(TEXT("index_01_l"),TEXT("index_02_l"),TEXT("index_03_l"),.07);
            Support(TEXT("middle_01_l"),TEXT("middle_02_l"),TEXT("middle_03_l"),.12);
            Support(TEXT("ring_01_l"),TEXT("ring_02_l"),TEXT("ring_03_l"),.16);
            Support(TEXT("pinky_01_l"),TEXT("pinky_02_l"),TEXT("pinky_03_l"),.18);
            return;
        }
        if (!Kit->Definition->bFitShutter)
        {
            Turn(C,D,Basis.RotateVector({1.,-.35*Side,.38}));
            return;
        }

        // Aim the last index segment over the button, with a small allowance
        // for the pad. Preserve wrist position and all phalanx lengths.
        const int32 Root=Skeleton.FindBoneIndex(TEXT("index_01_r"));
        const int32 Middle=Skeleton.FindBoneIndex(TEXT("index_02_r"));
        const int32 End=Skeleton.FindBoneIndex(TEXT("index_03_r"));
        for (int32 I : {Root,Middle,End})
            if (!Bones.IsValidIndex(I) || !Required.Contains(FBoneIndexType(I))) return;
        if (Skeleton.GetParentIndex(End)!=Middle || Skeleton.GetParentIndex(Middle)!=Root ||
            !Skeleton.BoneIsChildOf(Root,C)) return;
        const auto& Camera=Instrument;
        const auto Button=Camera.TransformPosition(Kit->Definition->ShutterCm);
        const auto Up=Camera.GetUnitAxis(EAxis::Z);
        const auto Pad=Button+Up*.65;
        // Two axes fix both reach and palm roll. A single swing leaves
        // roll up to the locomotion pose and can invert the whole grip.
        const int32 Pinky=Skeleton.FindBoneIndex(TEXT("pinky_01_r"));
        if (!Bones.IsValidIndex(Pinky) || !Required.Contains(FBoneIndexType(Pinky)) ||
            !Skeleton.BoneIsChildOf(Pinky,C)) return;
        const FVector Base=Position(Root)-Position(C), AcrossPalm=Position(Pinky)-Position(Root);
        if (FVector::CrossProduct(Base,AcrossPalm).SizeSquared()<1.) return;
        const auto Actual=FRotationMatrix::MakeFromXY(Base,AcrossPalm).ToQuat();
        // Let the knuckles sit a little farther outboard. This spreads
        // the curl between both index joints without moving the shutter pad.
        const auto Want=FRotationMatrix::MakeFromXY(Camera.TransformVectorNoScale({7.1,1.36,5.45}),-Up).ToQuat();
        Rotate(C,FQuat::Slerp(FQuat::Identity,(Want*Actual.Inverse()).GetNormalized(),Weight));
        const float Close=FMath::SmoothStep(.35f,1.f,Weight);
        if (Close<=0.f) return;
        auto Wrap=[&](FName FirstName,FName SecondName,FName LastName,double Slope)
        {
            const int32 First=Skeleton.FindBoneIndex(FirstName);
            const int32 Second=Skeleton.FindBoneIndex(SecondName);
            const int32 Last=Skeleton.FindBoneIndex(LastName);
            for (int32 I : {First,Second,Last})
                if (!Bones.IsValidIndex(I) || !Required.Contains(FBoneIndexType(I))) return;
            if (Skeleton.GetParentIndex(Last)!=Second || Skeleton.GetParentIndex(Second)!=First ||
                !Skeleton.BoneIsChildOf(First,C)) return;
            const double X=Camera.InverseTransformPosition(Position(First)).X;
            BendFinger(First,Second,Last,Camera.TransformVectorNoScale({5.25-X,-4.,Slope}),Close);
            BendFinger(Second,Last,Last,Camera.TransformVectorNoScale({-.25,-1.,.05}),Close);
        };
        Wrap(TEXT("middle_01_r"),TEXT("middle_02_r"),TEXT("middle_03_r"),-.25);
        Wrap(TEXT("ring_01_r"),TEXT("ring_02_r"),TEXT("ring_03_r"),-.18);
        Wrap(TEXT("pinky_01_r"),TEXT("pinky_02_r"),TEXT("pinky_03_r"),-.08);
        // Oppose the thumb against the rear grip, below the mode dial.
        const int32 Thumb=Skeleton.FindBoneIndex(TEXT("thumb_01_r"));
        const int32 Joint2=Skeleton.FindBoneIndex(TEXT("thumb_02_r"));
        const int32 Joint3=Skeleton.FindBoneIndex(TEXT("thumb_03_r"));
        if (Bones.IsValidIndex(Thumb) && Bones.IsValidIndex(Joint2) && Bones.IsValidIndex(Joint3) &&
            Required.Contains(FBoneIndexType(Thumb)) && Required.Contains(FBoneIndexType(Joint2)) &&
            Required.Contains(FBoneIndexType(Joint3)) && Skeleton.GetParentIndex(Joint3)==Joint2 &&
            Skeleton.GetParentIndex(Joint2)==Thumb && Skeleton.BoneIsChildOf(Thumb,C))
        {
            // Keep the distal joint over the thumb rest, outside the rear glass
            // (right edge at Y=3.59). Curl the pad toward the rest without
            // moving the wrist, shutter finger, or either segment endpoint.
            BendFinger(Thumb,Joint2,Joint3,Camera.TransformPosition({-6.95,7.85,.97})-Position(Thumb),Close);
            BendFinger(Joint2,Joint3,Joint3,Camera.TransformPosition({-6.02,5.94,2.16})-Position(Joint2),Close);
            const FVector Segment=Position(Joint3)-Position(Joint2);
            const FVector ToRest=Camera.TransformPosition({-3.99,5.37,2.20})-Position(Joint3);
            // Fade out as the pad leaves its rest. The terminal bone can
            // rotate without moving any landmark sampled by the wrist test.
            const double Contact=FMath::SmoothStep(0.,1.,FVector::DotProduct(Segment,ToRest))*
                FMath::SmoothStep(.25,1.,ToRest.SizeSquared());
            if (Contact>0.)
            {
                const FQuat CurlPad=FQuat::FindBetweenVectors(Segment,ToRest);
                const double Angle=CurlPad.GetAngle();
                const double Amount=Contact*(Angle>1.05 ? 1.05/Angle : 1.);
                auto& Terminal=Bones[Joint3];
                Terminal.SetRotation((FQuat::Slerp(FQuat::Identity,CurlPad,Amount*Close)*Terminal.GetRotation()).GetNormalized());
            }
        }
        const auto Knuckle=Position(Root);
        const double First=(Position(Middle)-Knuckle).Size(),Second=(Position(End)-Position(Middle)).Size();
        if (First<.5 || Second<.5 || Pad.ContainsNaN()) return;
        const auto Across=FVector::VectorPlaneProject(Pad-Knuckle,Up).GetSafeNormal();
        const auto Joint=Pad-Across*.62+Up*.39;
        const auto Span=Joint-Knuckle;
        if (Span.SizeSquared()<.25 || Span.Size()>First+Second+3.) return;
        const auto Axis=Span.GetSafeNormal();
        const auto Arch=FVector::VectorPlaneProject(Up,Axis).GetSafeNormal();
        if (Arch.IsNearlyZero()) return;
        // Allow up to 105 degrees of flexion at the middle joint.
        const double Min2=First*First+Second*Second+2.*First*Second*FMath::Cos(FMath::DegreesToRadians(105.));
        const double Length=FMath::Clamp(Span.Size(),FMath::Sqrt(Min2),First+Second-.01);
        const double Advance=(First*First-Second*Second+Length*Length)/(2.*Length);
        const auto Bend=Axis*Advance+Arch*FMath::Sqrt(FMath::Max(0.,First*First-Advance*Advance));
        BendFinger(Root,Middle,End,Bend,Weight*Close);
        BendFinger(Middle,End,End,Knuckle+Axis*Length-Position(Middle),Weight*Close);
        // This terminal joint has no child bone on the current rig.
        const auto Distal=Position(End)-Position(Middle);
        const auto Tip=Pad-Position(End);
        if (Tip.SizeSquared()<.25 || FVector::DotProduct(Distal,Tip)<=0.) return;
        const auto Curl=FQuat::FindBetweenVectors(Distal,Tip);
        Bones[End].SetRotation((FQuat::Slerp(FQuat::Identity,Curl,Close)*Bones[End].GetRotation()).GetNormalized());
    };
    Fit(TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),TEXT("middle_01_r"),Right,1.);
    Fit(TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),TEXT("middle_01_l"),Left,-1.);
}
