#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "ExplorerSeat.h"
#include "ExplorerPaddle.h"

// Transient game-thread targets. All calculations take place on the
// evaluated pose. The owner of the object supplies anchors and timing.
namespace ExplorerInteraction
{
struct FSeat
{
    FTransform Surface=FTransform::Identity; // world cm, top under pelvis
    double FloorDepth=27., Weight=1.;
    double Lean=5., Turn=0., Roll=0.;
    bool bNarrowBow=false;
    bool bPaddle=false;
};

struct FHandle
{
    FVector Centre=FVector::ZeroVector; // world cm, centre of the bar
    FVector Axis=FVector::UpVector;     // toward the index finger
    FVector Approach=FVector::ForwardVector;
    double Closure=1., Weight=1.;
};

template<class Pose>
bool SitOn(Pose& Rig,USkeletalMeshComponent& Body,const FSeat& Seat)
{
    if (!Seat.Surface.IsValid() || !FMath::IsFinite(Seat.Weight+Seat.FloorDepth+Seat.Lean+Seat.Turn+Seat.Roll)) return false;
    const int32 Pelvis=Rig.Find(TEXT("pelvis"));
    const int32 Hips[]={Rig.Find(TEXT("thigh_l")),Rig.Find(TEXT("thigh_r"))};
    const int32 Knees[]={Rig.Find(TEXT("calf_l")),Rig.Find(TEXT("calf_r"))};
    const int32 Ankles[]={Rig.Find(TEXT("foot_l")),Rig.Find(TEXT("foot_r"))};
    const int32 Toes[]={Rig.Find(TEXT("ball_l")),Rig.Find(TEXT("ball_r"))};
    const auto* Asset=Body.GetSkeletalMeshAsset();
    if (!Asset || Pelvis<0) return false;
    const auto& Inverse=Asset->GetRefBasesInvMatrix();
    for (int Side=0;Side<2;++Side)
        if (Hips[Side]<0 || Knees[Side]<0 || Ankles[Side]<0 || Toes[Side]<0 ||
            !Inverse.IsValidIndex(Ankles[Side]) || !Inverse.IsValidIndex(Toes[Side])) return false;

    const FTransform& Mesh=Body.GetComponentTransform();
    const FQuat Bench=Mesh.GetRotation().Inverse()*Seat.Surface.GetRotation();
    const FVector Origin=Mesh.InverseTransformPosition(Seat.Surface.GetLocation());
    const FVector Ahead=Bench.GetAxisX(),Right=Bench.GetAxisY(),Up=Bench.GetAxisZ();
    const double Blend=FMath::Clamp(Seat.Weight,0.,1.);
    const FVector Original=Rig.Bones[Pelvis].GetLocation();
    const FVector Shift=(Origin+14.5*Up-Original)*Blend;
    if (Shift.ContainsNaN() || Shift.SizeSquared()>120.*120.) return false;
    for (FBoneIndexType Index:Rig.Required.GetBoneIndicesArray())
        if (Index==Pelvis || Rig.Skeleton.BoneIsChildOf(Index,Pelvis))
            Rig.Bones[Index].AddToTranslation(Shift);
    const FQuat Tilt=FQuat::Slerp(FQuat::Identity,(Bench*Rig.ActorToMesh.Inverse()).GetNormalized(),Blend);
    Rig.Rotate(Pelvis,Tilt);

    // The heel and ball reference points are the same fitted boot as
    // the ground seat. Solve both legs against the local floor plane.
    const double Depth=FMath::Clamp(Seat.FloorDepth,18.,55.);
    for (int S=0;S<2;++S)
    {
        const double Sign=S ? 1. : -1.;
        const int32 A=Ankles[S];
        auto Bind=[&](int32 Bone,const FVector& Point)
        {
            return Rig.Bones[Bone].TransformPosition(FVector(FMatrix(Inverse[Bone]).TransformPosition(Point)));
        };
        const FVector Heel=Bind(A,FVector(-Sign*14.2,-3.04,-.04));
        const FVector Tread=Bind(Toes[S],FVector(-Sign*16.49,13.14,.07));
        const FVector Across=Bind(A,FVector(-Sign*14.2+1.,-3.04,-.04))-Heel;
        const FQuat From=FRotationMatrix::MakeFromXZ(Tread-Heel,Across^(Tread-Heel)).ToQuat();
        const FQuat Plant=Bench*FRotator(0.,Seat.bNarrowBow ? 0.:Sign*6.,0.).Quaternion()*From.Inverse();
        const FQuat Foot=Blend>=1. ? Plant : FQuat::Slerp(Tilt.Inverse(),Plant,Blend);
        const FQuat Goal=(Foot*Rig.Bones[A].GetRotation()).GetNormalized();
        const FVector HeelTarget=Origin+Ahead*(50.-.57*(Depth-27.)+Sign*3.)+Right*(Sign*(Seat.bNarrowBow ? 9.5:15.))-Up*(Depth-.35);
        FVector Target=HeelTarget, Pole=Ahead+Up*.95+Right*(.13*Sign);
        if (Blend<1.) // Chair approach only. Preserve the paddle solve at full weight.
        {
            const FVector Start=Original+Tilt.UnrotateVector(Heel-Original-Shift);
            Target=FMath::Lerp(Start,HeelTarget,Blend);
            const FVector Hip=Rig.Bones[Hips[S]].GetLocation();
            const FVector Axis=(Rig.Bones[A].GetLocation()-Hip).GetSafeNormal();
            const FVector Bent=Rig.Bones[Knees[S]].GetLocation()-Hip;
            Pole=FMath::Lerp((Bent-Axis*(Bent|Axis)).GetSafeNormal(),Pole,Blend);
        }
        const FVector AnkleTarget=Target+Foot.RotateVector(Rig.Bones[A].GetLocation()-Heel);
        Rig.ReachFor(Hips[S],Knees[S],A,AnkleTarget,Pole);
        Rig.Rotate(A,(Goal*Rig.Bones[A].GetRotation().Inverse()).GetNormalized());
    }
    if (Seat.bPaddle)
    {
        // The upright idle has one shoulder well ahead of the other. On
        // transfer that can bring the wrist almost onto its own shoulder,
        // reversing the elbow plane. Start the stroke from the fitted
        // seated shoulder line, retaining the evaluated spine length.
        const int32 Spine=Rig.Find(TEXT("spine_01")),Neck=Rig.Find(TEXT("neck_01"));
        const int32 L=Rig.Find(TEXT("upperarm_l")),R=Rig.Find(TEXT("upperarm_r"));
        if (Spine>=0 && Neck>=0 && L>=0 && R>=0)
        {
            const FVector Pivot=Rig.Bones[Spine].GetLocation();
            const FVector LeftRoot=Rig.Bones[L].GetLocation(),RightRoot=Rig.Bones[R].GetLocation();
            const FVector Torso=.5*(LeftRoot+RightRoot)-Pivot;
            const FVector Span=RightRoot-LeftRoot;
            const FVector Planar=FVector::VectorPlaneProject(Origin-4.5*Ahead-Pivot,Up);
            const double Height2=Torso.SizeSquared()-Planar.SizeSquared();
            if (Height2>400. && (Span|Right)>12. && (Torso|Up)>20.)
            {
                const FVector Upright=Planar+Up*FMath::Sqrt(Height2);
                const FQuat Authored=FRotationMatrix::MakeFromZY(Torso,Span).ToQuat();
                const FQuat Level=FRotationMatrix::MakeFromZY(Upright,Right).ToQuat();
                const FQuat Centre=(Level*Authored.Inverse()).GetNormalized();
                Rig.Rotate(Spine,Centre);
                // Keep the head's original direction before the stroke nod.
                Rig.Rotate(Neck,Centre.Inverse());
            }
        }
    }
    const double Lean=FMath::Clamp(Seat.Lean,-10.,24.)*Blend;
    const double Turn=FMath::Clamp(Seat.Turn,-28.,28.)*Blend;
    const double Roll=FMath::Clamp(Seat.Roll,-12.,12.)*Blend;
    Rig.Turn(TEXT("spine_01"),-Lean*.48,Turn*.41,Roll*.51);
    Rig.Turn(TEXT("spine_03"),-Lean*.52,Turn*.59,Roll*.49);
    Rig.Turn(TEXT("neck_01"),Lean*.66,-Turn*.56,-Roll*.59);
    Rig.Turn(TEXT("head"),Lean*.14,-Turn*.19,-Roll*.21);
    return true;
}

// Optional paddle hint in mesh space. Zero is the cross-grip, one the shaft.
struct FPaddleArm
{
    FVector Pole;
    double Lower;
    FVector LastJoint=FVector::ZeroVector;
    double Delta=0.;
};

// Both hands use the same solve and the evaluated forearm lengths.
// The hand frame uses the actual knuckles. Rotate about the shaft, not
// a world axis, so the grip stays attached on a rolling boat or lever.
template<class Pose>
bool Grip(Pose& Rig,const FTransform& Mesh,const FHandle& Handle,bool RightHand,
          const FPaddleArm* Paddle=nullptr)
{
    if (Handle.Centre.ContainsNaN() || Handle.Axis.ContainsNaN() || Handle.Approach.ContainsNaN() ||
        !FMath::IsFinite(Handle.Weight+Handle.Closure) || Handle.Weight<=0.) return false;
    const double Weight=FMath::Min(1.,Handle.Weight),Sign=RightHand ? 1. : -1.;
    const int32 Shoulder=Rig.Find(RightHand ? TEXT("upperarm_r") : TEXT("upperarm_l"));
    const int32 Elbow=Rig.Find(RightHand ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
    const int32 Wrist=Rig.Find(RightHand ? TEXT("hand_r") : TEXT("hand_l"));
    const int32 Middle=Rig.Find(RightHand ? TEXT("middle_01_r") : TEXT("middle_01_l"));
    const int32 Index=Rig.Find(RightHand ? TEXT("index_01_r") : TEXT("index_01_l"));
    const int32 Pinky=Rig.Find(RightHand ? TEXT("pinky_01_r") : TEXT("pinky_01_l"));
    if (Shoulder<0 || Elbow<0 || Wrist<0) return false;
    const bool Detailed=Index>=0 && Middle>=0 && Pinky>=0;
    const FVector Centre=Mesh.InverseTransformPosition(Handle.Centre);
    FVector Across=-Mesh.InverseTransformVectorNoScale(Handle.Axis).GetSafeNormal();
    const FVector Approach=Mesh.InverseTransformVectorNoScale(Handle.Approach);
    FVector Along=(Approach-Across*(Approach|Across)).GetSafeNormal();
    if (Along.IsNearlyZero() || Across.IsNearlyZero()) return false;
    FVector Inward=(Across^Along)*Sign;
    const FVector Root=Rig.Bones[Shoulder].GetLocation();
    const FVector Rest=Rig.Bones[Wrist].GetLocation();
    const double Length=Middle>=0 ? (Rig.Bones[Middle].GetLocation()-Rest).Size() : 8.5;
    if (Length<1. || (Root-Centre).SizeSquared()>100.*100.) return false;
    const FVector Old=Rig.Bones[Elbow].GetLocation()-Root;
    FVector Pole=Paddle ? Paddle->Pole : Rig.ActorToMesh.RotateVector(FVector(-.35,Sign*.66,-1.));
    // Lower LODs can strip fingers while the shoulder and wrist
    // remain visible. Keep the arm solve, using Length's fallback.
    if (Paddle)
    {
        // Estimate the incoming forearm before placing any bones. Roll the palm
        // around the grip, with less diagonal play on the long straight shaft.
        const FVector Preview=Centre-Along*(Length*.78)-Inward*2.35-Root;
        ExplorerSeat::Reach Arc;
        const double Upper=Old.Size(),LowerArm=(Rest-Root-Old).Size(),Distance=Preview.Size();
        if (Arc.Solve(Upper,LowerArm,Distance))
        {
            // A high wrist comes close to its own shoulder during the exchange
            // and recovery. Unload the backward pull before the elbow can
            // swing across the chest. Keep some room beside the ribs. Both
            // the palm preview and final two-link reach use this same pole.
            const double Extension=Distance/(Upper+LowerArm);
            const double Fold=Paddle->Lower*ExplorerSeat::Ease((.85-Extension)/.50);
            const double Close=ExplorerSeat::Ease((.45-Extension)/.25);
            const FVector Hanging=Rig.ActorToMesh.RotateVector(FVector(0.,Sign*(.32-.22*Close),-1.));
            Pole=FMath::Lerp(Pole,Hanging,Fold);
            const FVector Line=Preview.GetSafeNormal();
            const FVector PreviewPole=Paddle->Delta>0. ?
                ExplorerPaddle::Bend(Pole,Paddle->LastJoint-Root,Preview,Upper,LowerArm,Paddle->Delta,Sign) : Pole;
            const FVector Plane=(PreviewPole-Line*(PreviewPole|Line)).GetSafeNormal();
            const FVector Fore=(Preview-Line*Arc.Along-Plane*Arc.Height).GetSafeNormal();
            const FVector Axis=-Across;
            const double Limit=FMath::Lerp(1.15,.92,Paddle->Lower);
            const double Tilt=FMath::Clamp((Fore|(Axis^Along))*1.31,-Limit,Limit);
            const FVector Adjusted=FQuat(Axis,Tilt).RotateVector(Along);
            // Permit a little diagonal wrap at the shortest reaches. The
            // centre of the grip remains fixed when reconstructing the wrist.
            const double Bound=FMath::Lerp(.66,.24+.15*Close,Paddle->Lower);
            const double Slant=FMath::Clamp((Fore|Axis)*1.1,-Bound,Bound);
            double Sn,Cs;
            FMath::SinCos(&Sn,&Cs,Slant);
            Along=Adjusted*Cs+Axis*Sn;
            Across=Adjusted*Sn-Axis*Cs;
            Inward=(Across^Along)*Sign;
        }
    }
    // Reconstruct the wrist from the adjusted palm so the centre stays put.
    const FVector Destination=Centre-Along*(Length*.78)-Inward*2.35;
    const FVector Target=FMath::Lerp(Rest,Destination,Weight);
    const FVector Ray=(Rest-Root).GetSafeNormal();
    const FVector Bend=(Old-Ray*(Old|Ray)).GetSafeNormal();
    if (Paddle && Paddle->Delta>0.)
        Pole=ExplorerPaddle::Bend(Pole,Paddle->LastJoint-Root,Target-Root,Old.Size(),
            (Rest-Root-Old).Size(),Paddle->Delta,Sign);
    Rig.ReachFor(Shoulder,Elbow,Wrist,Target,FMath::Lerp(Bend,Pole,Weight));

    auto Orient=[&](int32 Bone,const FQuat& Rotation)
    {
        Rig.Rotate(Bone,FQuat::Slerp(FQuat::Identity,Rotation.GetNormalized(),Weight));
    };
    const FVector Hand=Rig.Bones[Wrist].GetLocation();
    // A two-link reach clamps at extension. Report the residual against
    // this frame's intended wrist before doing optional knuckle work.
    const bool Reached=(Hand-Target).SizeSquared()<2.5*2.5;
    if (!Detailed) return Reached;
    const FVector Span=Rig.Bones[Pinky].GetLocation()-Rig.Bones[Index].GetLocation();
    const FQuat From=FRotationMatrix::MakeFromZY(Rig.Bones[Middle].GetLocation()-Hand,Span).ToQuat();
    const FQuat To=FRotationMatrix::MakeFromZY(Along,Across).ToQuat();
    Orient(Wrist,To*From.Inverse());
    auto Link=[&](FName A,FName B,const FVector& Aim)
    {
        const int32 Start=Rig.Find(A),End=Rig.Find(B);
        if (Start<0 || End<0) return;
        const FVector Current=(Rig.Bones[End].GetLocation()-Rig.Bones[Start].GetLocation()).GetSafeNormal();
        if (!Current.IsNearlyZero()) Orient(Start,FQuat::FindBetweenNormals(Current,Aim.GetSafeNormal()));
    };
    const double Curl=FMath::Clamp(Handle.Closure,0.,1.);
    auto Digit=[&](FName A,FName B,FName C,double BendAmount)
    {
        const double Fold=Curl*BendAmount;
        Link(A,B,Along*(1.-.73*Fold)+Inward*Fold);
        Link(B,C,Along*(1.-1.80*Fold)+Inward*(.08+.52*Fold));
    };
    if (RightHand)
    {
        Digit(TEXT("index_01_r"),TEXT("index_02_r"),TEXT("index_03_r"),.91);
        Digit(TEXT("middle_01_r"),TEXT("middle_02_r"),TEXT("middle_03_r"),1.);
        Digit(TEXT("ring_01_r"),TEXT("ring_02_r"),TEXT("ring_03_r"),.99);
        Digit(TEXT("pinky_01_r"),TEXT("pinky_02_r"),TEXT("pinky_03_r"),.96);
        Link(TEXT("thumb_01_r"),TEXT("thumb_02_r"),Inward-Along*.29-Across*.31);
        Link(TEXT("thumb_02_r"),TEXT("thumb_03_r"),Along+Inward*(.55-.83*Curl));
    }
    else
    {
        Digit(TEXT("index_01_l"),TEXT("index_02_l"),TEXT("index_03_l"),.91);
        Digit(TEXT("middle_01_l"),TEXT("middle_02_l"),TEXT("middle_03_l"),1.);
        Digit(TEXT("ring_01_l"),TEXT("ring_02_l"),TEXT("ring_03_l"),.99);
        Digit(TEXT("pinky_01_l"),TEXT("pinky_02_l"),TEXT("pinky_03_l"),.96);
        Link(TEXT("thumb_01_l"),TEXT("thumb_02_l"),Inward-Along*.29-Across*.31);
        Link(TEXT("thumb_02_l"),TEXT("thumb_03_l"),Along+Inward*(.55-.83*Curl));
    }
    return Reached;
}
}
