#pragma once

// Private Development Editor, included by WildBrushWalk.cpp only.
// A signed two-face approach to the existing 454 threshold. All points
// in the checks below are island cm, never destinations for the resident.
namespace Wilds::BrushWalk::Arrival
{
struct Hop
{
    int32 Leg=INDEX_NONE; // 0 browsed patch, 1 turning, 2 gathering
    double U=0.,Listen=0.;
    FTransform Anchor;
};

static FQuat Basis(const FTransform& Map,FVector In,double East,double Angle)
{
    const FVector Up=Map.TransformVectorNoScale(FVector(-East,-.095,1.).GetSafeNormal());
    const FVector Forward=In-FVector::UpVector*((In|Up)/Up.Z);
    return FRotationMatrix::MakeFromXZ(Forward,Up).ToQuat()*FQuat(FVector::UpVector,FMath::DegreesToRadians(Angle));
}

static bool Resolve(const FWildSite& S,double Now,int32 Previous,const FTransform& Map,
                    FVector In,double Size,FQuat& Frame,Hop& Out)
{
    if (S.RabbitLeg.Num()!=1) return false;
    const auto& L=S.RabbitLeg[0];
    const FVector A(-30156.214,23983.698,835.658),B(-30014.781,23898.718,842.789);
    const FVector C(-29964.108,23868.272,840.768);
    const auto From=Map.InverseTransformPosition(L.From),To=Map.InverseTransformPosition(L.To);
    const double Age=Now-L.Start;
    if (!FMath::IsFinite(Age+L.Duration+L.StartYaw+L.InitialLift) || L.bLow || L.bLeaving) return false;
    const bool Rest=S.Den.Phase==Warren::Step::Free;
    if (Rest)
    {
        if (!L.bFeeding || Age<L.Duration || !To.Equals(A,.01) ||
            !From.Equals(FVector(-30095.63,23923.22,From.Z),.02)) return false;
        Out.Leg=0;
    }
    else
    {
        if (S.Den.Phase!=Warren::Step::Approach || L.bFeeding || L.InitialLift!=0.f ||
            FMath::Abs(L.Duration-.26)>.00001 || Age<-.222 || Age>.40) return false;
        if (From.Equals(A,.01) && To.Equals(B,.01)) Out.Leg=1;
        else if (From.Equals(B,.01) && To.Equals(C,.01) && Age>=-.00001) Out.Leg=2;
        else return false;
        Out.U=FMath::Clamp(Age/L.Duration,0.,1.);
        if (Age<0.) Out.Listen=FMath::Square(FMath::Sin(UE_DOUBLE_PI*FMath::Clamp(-Age/.22092563,0.,1.)));
    }
    if (Out.Leg<Previous || Out.Leg>Previous+1) return false;
    const double Initial=FMath::FindDeltaAngleDegrees(In.Rotation().Yaw,
        Rest ? S.RabbitYaw(Now) : double(L.StartYaw));
    const double End=FMath::FindDeltaAngleDegrees(In.Rotation().Yaw,(L.To-L.From).Rotation().Yaw);
    const auto Near=[](double X,double Y){return FMath::Abs(FMath::FindDeltaAngleDegrees(X,Y))<.025;};
    if (!Near(Initial,Out.Leg==2 ? 22.781436 : 188.830432) ||
        !Near(End,Rest ? 188.830432 : 22.781436)) return false;
    // Switch support while airborne. At the fold the basis agrees with
    // the installed door, including yaw applied around the inclined normal.
    const double East=Out.Leg==2 ? .1075-.1275*Coast::Ramp(.19,.82,Out.U) : .1075;
    Frame=Basis(Map,In,East,0.);
    const bool Landing=Out.U>.5;
    const auto Axis=Basis(Map,In,Landing && Out.Leg==2 ? -.020 : .1075,Landing ? End : Initial);
    Out.Anchor=FTransform(Axis,((Rest || Landing) ? L.To : L.From)+FVector(0.,0.,.12),FVector(Size));
    return Out.Anchor.IsValid();
}

// The review can begin during the last voluntary bound. Leave the
// procedural body visible until that bound is complete. Resolve still
// requires the exact approach origin before admitting the study.
static bool Feeding(const FWildSite& S,double Now)
{
    if (S.Den.Phase!=Warren::Step::Free || S.RabbitLeg.Num()!=1) return false;
    const auto& L=S.RabbitLeg[0];
    return L.bFeeding && !L.bLow && !L.bLeaving && Now-L.Start<L.Duration;
}

static double Weight(int32 I,double U)
{
    if (U<=.5) return 1.-(I<2 ? Coast::Ramp(.007,.019,U) : Coast::Ramp(.043,.078,U));
    if (I>=2) return Coast::Ramp(.962,.995,U);
    // Earlier targets at .974 can already exceed the foreleg's reach.
    return I==0 ? Coast::Ramp(.978,.989,U) : Coast::Ramp(.982,.992,U);
}

// ConcatenateRotation postmultiplies in the joint's local axes. The
// reference alert is about the animal's lateral axis. Pull that axis
// back through the evaluated joint, including any importer reorientation.
// The neck rotates about the same axis, so the original ear bases still
// apply until the single component refresh at the end of Plant.
static bool AlertTilt(FTransform& Local,const FQuat& Component,double Radians)
{
    if (!Component.IsNormalized() || !FMath::IsFinite(Radians)) return false;
    const FVector Axis=Component.UnrotateVector(FVector::RightVector);
    if (!Axis.IsNormalized()) return false;
    Local.ConcatenateRotation(FQuat(Axis,Radians));
    return Local.IsValid();
}

// Solve a fixed-length leg to the anchored ankle in component space.
// The posed bend chooses the side. Never stretch the limb or drag the root.
static bool Plant(UPoseableMeshComponent& Body,const USkeletalMesh& Model,const Hop& H,double& Slack,int32& Loaded,double& Slip)
{
    const auto& Ref=Model.GetRefSkeleton();
    auto& Local=Body.BoneSpaceTransforms;
    const auto& Pose=Body.GetComponentSpaceTransforms();
    if (Pose.Num()!=Local.Num() || Ref.GetNum()!=Local.Num()) return false;
    const auto Offset=H.Anchor.GetRelativeTransform(Body.GetComponentTransform());
    if (!Offset.IsValid() || !Offset.GetScale3D().Equals(FVector::OneVector,.00001)) return false;
    static const FName Paws[]={TEXT("front_left"),TEXT("front_right"),TEXT("rear_left"),TEXT("rear_right")};
    bool Edited=false;
    Slack=100.;
    for (int32 I=0; I<4; ++I)
    {
        const double W=Weight(I,H.U);
        if (W<=0.) continue;
        int32 Chain[5];
        Chain[0]=Ref.FindBoneIndex(Paws[I]);
        for (int32 J=0; J<5; ++J)
        {
            if (J) Chain[J]=Ref.GetParentIndex(Chain[J-1]);
            if (!Pose.IsValidIndex(Chain[J])) return false;
        }
        const auto Pad=Chain[0],Heel=Chain[1],Joint=Chain[2],Top=Chain[3],Root=Chain[4];
        const FTransform Target=Ref.GetBoneAbsoluteTransform(Heel)*Offset;
        const auto A=Pose[Top].GetLocation(),M=Pose[Joint].GetLocation(),B=Pose[Heel].GetLocation();
        const auto Goal=FMath::Lerp(B,Target.GetLocation(),W);
        const double Upper=(M-A).Size(),Lower=(B-M).Size(),D=(Goal-A).Size();
        Slack=FMath::Min3(Slack,Upper+Lower-D,D-FMath::Abs(Upper-Lower));
        if (!(Slack>.10)) return false;
        const FVector Line=(Goal-A)/D;
        const FVector Pole=(M-A-Line*((M-A)|Line)).GetSafeNormal();
        const double Along=(Upper*Upper+D*D-Lower*Lower)/(2.*D);
        const double Square=Upper*Upper-Along*Along;
        if (!(Square>0.) || !Pole.IsNormalized()) return false;
        const FVector Mid=A+Line*Along+Pole*FMath::Sqrt(Square);
        const auto First=FQuat::FindBetweenVectors(M-A,Mid-A)*Pose[Top].GetRotation();
        const auto Second=FQuat::FindBetweenVectors(B-M,Goal-Mid)*Pose[Joint].GetRotation();
        const auto Ankle=FQuat::Slerp(Pose[Heel].GetRotation(),Target.GetRotation(),W);
        const auto Toe=FQuat::Slerp(Pose[Pad].GetRotation(),
            (Ref.GetBoneAbsoluteTransform(Pad)*Offset).GetRotation(),W);
        Local[Top].SetRotation(Pose[Root].GetRotation().Inverse()*First);
        Local[Joint].SetRotation(First.Inverse()*Second);
        Local[Heel].SetRotation(Second.Inverse()*Ankle);
        Local[Pad].SetRotation(Ankle.Inverse()*Toe);
        for (int32 J=0; J<4; ++J)
            if (!Local[Chain[J]].IsValid()) return false;
        Edited=true;
    }
    if (H.Listen>0.)
    {
        const auto Tilt=[&](FName Name,double Radians)
        {
            const int32 J=Ref.FindBoneIndex(Name);
            return Local.IsValidIndex(J) && Pose.IsValidIndex(J) &&
                AlertTilt(Local[J],Pose[J].GetRotation(),Radians*H.Listen);
        };
        if (!Tilt(TEXT("neck"),-.10) || !Tilt(TEXT("ear_left"),-.15) ||
            !Tilt(TEXT("ear_right"),.105)) return false;
        Edited=true;
    }
    if (Edited) Body.RefreshBoneTransforms();
    // Read the final bones back after local-to-component evaluation. A
    // correct target alone cannot show that the foot stayed on it.
    const auto& Final=Body.GetComponentSpaceTransforms();
    if (Final.Num()!=Local.Num()) return false;
    Loaded=0;
    Slip=0.;
    for (int32 I=0; I<4; ++I)
    {
        if (Weight(I,H.U)<1.) continue;
        const int32 Index=Ref.FindBoneIndex(Paws[I]);
        if (!Final.IsValidIndex(Index)) return false;
        const auto Goal=Ref.GetBoneAbsoluteTransform(Index)*H.Anchor;
        const auto Actual=Final[Index]*Body.GetComponentTransform();
        if (!Goal.IsValid() || !Actual.IsValid()) return false;
        for (double X:{0.,1.6})
        {
            const FVector Marker(X,0.,0.);
            Slip=FMath::Max(Slip,FVector::Distance(Actual.TransformPosition(Marker),
                                                  Goal.TransformPosition(Marker)));
        }
        ++Loaded;
    }
    return Slip<=.025;
}

// The surface over these two triangles is the lower of two planes.
// Keeping the entire hull above ONE plane, not per-vertex minima against
// both, also protects triangles straddling their common ridge.
static bool Clear(UWorld& World,const FTransform& Map,const FTransform& Lane,const FTransform& Body,
                  TConstArrayView<FVector3f> Vertices,double& Ground,double& Other)
{
    const bool West=Map.InverseTransformPosition(Body.GetLocation()).X< -30000.;
    const double Slope=West ? .1075 : -.020;
    const FVector Normal=FVector(-Slope,-.095,1.).GetSafeNormal();
    const FTransform Surface(FRotationMatrix::MakeFromXZ(FVector(1.,0.,Slope),Normal).ToQuat(),
                             FVector(-30000.,23600.,816.));
    Ground=Other=100.;
    FBox Bounds(ForceInit);
    for (const auto& V:Vertices)
    {
        const FVector Vertex=Body.TransformPosition(FVector(V));
        if (Vertex.ContainsNaN()) return false;
        const FVector Q=Map.InverseTransformPosition(Vertex);
        const auto Point=Surface.InverseTransformPosition(Q);
        Bounds+=Point;
        Ground=FMath::Min(Ground,Point.Z);
        Other=FMath::Min3(Other,24000.-Q.Y,Q.Y-23600.);
        Other=FMath::Min(Other,(200.-FMath::Abs(Q.X+Q.Y+6200.))/FMath::Sqrt(2.));
        Other=FMath::Min(Other,-30.-Lane.InverseTransformPosition(Vertex).X);
    }
    if (Ground<.05 || Other<1. || !Bounds.IsValid) return false;
    const FTransform BasisWorld=Surface*Map;
    const FVector Center=BasisWorld.TransformPosition(Bounds.GetCenter());
    const auto Box=FCollisionShape::MakeBox(Bounds.GetExtent());
    const auto Rotation=BasisWorld.GetRotation();
    return !World.OverlapAnyTestByObjectType(Center,Rotation,FCollisionObjectQueryParams(ECC_WorldStatic),Box) &&
           !World.OverlapBlockingTestByChannel(Center,Rotation,ECC_Pawn,Box);
}
}
