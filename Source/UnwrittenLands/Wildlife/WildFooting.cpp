#include "WildFooting.h"
#include "MarramBite.h"
#include "../Horizon.h"
#include "LivingWilds.h"
#include "WildShapes.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"

namespace
{
constexpr int32 RabbitBones=27;

struct FRabbitLimb
{
    int32 Top,Knee,Heel,Paw;
    FVector2D A,B;
    double L,R,Upper,Lower;
};

FVector2D InPlane(const FVector& V) { return {V.X,V.Z}; }
FVector2D Swing(FVector2D V,double Angle)
{
    const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
    return {V.X*C-V.Y*S,V.X*S+V.Y*C};
}
}

// The same reaches and folds as BrushField, retimed to the actual leg.
// Store axes in the imported parent frame, which can differ on each limb.
struct FRabbitBind
{
    FTransform Rest[RabbitBones];
    FQuat Frame[RabbitBones];
    FVector At[RabbitBones],Axis[RabbitBones];
    FRabbitLimb Legs[4];
    int32 Spine,Neck,Head,Nose,Jaw,Left,Right,Tail;
    // Component-local only. Clear() releases the bind with the census patch.
    // Never keep a loaded foot through a redirect, missed takeoff or stale pose.
    double Grazing=0.;
    FMarramBite Target;
    FTransform Sample=FTransform::Identity;
    bool Searched=false;
    double LastPose=-1.;
    double Aim=0.,Reach=0.;
    FVector LipInJaw=FVector::ZeroVector;
    bool HeldStart=false;
    double PlantedAt=-1.;
    uint32 PlantedKey=0;
    FVector PlantedCenter=FVector::ZeroVector;
    FQuat PlantedBed=FQuat::Identity;

    bool Read(const FReferenceSkeleton& Ref)
    {
        if (Ref.GetNum()!=RabbitBones) return false;
        FTransform Absolute[RabbitBones];
        for (int32 I=0;I<RabbitBones;++I)
        {
            Rest[I]=Ref.GetRefBonePose()[I];
            const int32 Parent=Ref.GetParentIndex(I);
            if (I && (Parent<0 || Parent>=I)) return false;
            Absolute[I]=I ? Rest[I]*Absolute[Parent] : Rest[I];
            if (!Absolute[I].IsValid() || !Absolute[I].GetScale3D().Equals(FVector::OneVector,.001)) return false;
            At[I]=Absolute[I].GetLocation();
            if (I)
            {
                Frame[I]=Absolute[Parent].GetRotation();
                Axis[I]=Frame[I].UnrotateVector(-FVector::RightVector);
            }
        }
        const auto Find=[&](FName Name){return Ref.FindBoneIndex(Name);};
        Spine=Find(TEXT("spine")); Neck=Find(TEXT("neck")); Head=Find(TEXT("head"));
        Nose=Find(TEXT("nose")); Jaw=Find(TEXT("jaw")); Tail=Find(TEXT("tail"));
        Left=Find(TEXT("ear_left")); Right=Find(TEXT("ear_right"));
        for (const int32 J:{Spine,Neck,Head,Nose,Jaw,Tail,Left,Right}) if (J<=0) return false;
        LipInJaw=Absolute[Jaw].InverseTransformPosition(FVector(16.38,0.,14.03));
        const TCHAR* Names[]={TEXT("front_left"),TEXT("front_right"),TEXT("rear_left"),TEXT("rear_right")};
        for (int32 I=0;I<4;++I)
        {
            auto& F=Legs[I];
            const FString Name(Names[I]);
            F.Top=Find(*FString(TEXT("base_")+Name));
            F.Knee=Find(*FString(TEXT("bend_")+Name));
            F.Heel=Find(*FString(TEXT("heel_")+Name));
            F.Paw=Find(*Name);
            if (F.Top<=0 || F.Knee<=0 || F.Heel<=0 || F.Paw<=0 ||
                Ref.GetParentIndex(F.Paw)!=F.Heel || Ref.GetParentIndex(F.Heel)!=F.Knee ||
                Ref.GetParentIndex(F.Knee)!=F.Top || FMath::Abs(At[F.Paw].Z)>.01) return false;
            F.A=InPlane(At[F.Knee]-At[F.Top]);
            F.B=InPlane(At[F.Heel]-At[F.Knee]);
            F.L=F.A.Size(); F.R=F.B.Size();
            if (F.L<1. || F.R<1.) return false;
            F.Upper=FMath::Atan2(F.A.Y,F.A.X);
            F.Lower=FMath::Atan2(F.B.Y,F.B.X);
        }
        return true;
    }

    double Animate(UPoseableMeshComponent& Part,const FWildSite& Site,const Wilds::Pose& A,double Now,
        const AIsland& Island,double DistanceM,bool Audit)
    {
        auto& Local=Part.BoneSpaceTransforms;
        for (int32 I=0;I<RabbitBones;++I) Local[I]=Rest[I];
        const auto Rotate=[&](int32 J,double Angle)
        {
            Local[J].SetRotation((FQuat(Axis[J],Angle)*Rest[J].GetRotation()).GetNormalized());
        };
        const auto Orient=[&](int32 J,FQuat Q)
        {
            Local[J].SetRotation((Frame[J].Inverse()*Q*Frame[J]*Rest[J].GetRotation()).GetNormalized());
        };
        double T=0.,Distance=0.;
        const double Seed=Wilds::Unit(Wilds::Member(Site.Key,0));
        const double Size=.94+.12*Seed;
        if (Site.RabbitLeg.Num())
        {
            const auto& Leg=Site.RabbitLeg[0];
            Distance=FVector::Dist2D(Leg.From,Leg.To)/Size;
            if (Distance>.04 && Leg.Duration>0.)
                T=FMath::Clamp((Now-Leg.Start)/Leg.Duration,0.,1.);
        }
        const double Cycle=2.*UE_DOUBLE_PI*T;
        const double Pulse=.5-.5*FMath::Cos(Cycle);
        const double Beat=(Now+Seed)*2.*UE_DOUBLE_PI;
        double Bite=.5-.5*FMath::Cos(3.5*Beat);
        // The twilight activity curve peaks at .35 in fair daylight.
        // A short grazing bout still has to reach down through the grass.
        double Feed=Wilds::Ramp(.035,.35,A.Head)*(1.-Pulse);
        // A browse is a presentation cue only. The authoritative feeding
        // rhythm and player response still come from the existing site.
        static const bool Enabled=!FParse::Param(FCommandLine::Get(),TEXT("NoWildBrowse"));
        const bool Browse=Enabled && Island.IsWildwood() && Island.GetNetMode()==NM_Standalone;
        if (Browse)
        {
            const auto& Origin=Part.GetComponentTransform();
            const double Dt=Now-LastPose;
            LastPose=Now;
            // The nearest player camera is measured against RabbitPoint.
            // At 12 m even a patch centre 2.4 m behind the muzzle is
            // inside the shortest authored meadow fade start (16 m).
            const bool Settled=DistanceM<=12. && Feed>.01 && !Site.bAlarm && A.Listen<.01 && A.Effort==0. &&
                Origin.GetScale3D().X>=Size-.001;
            if (Dt<0. || Dt>.20) {Searched=false; Aim=0.; Reach=0.;}
            if (!Settled) Searched=false;
            if (Settled && !Searched)
            {
                Searched=true;
                Sample=Origin;
                Island.BrowseMeadow(Sample,Target);
                if (Audit)
                    UE_LOG(LogTemp,Display,TEXT("WILDS_BROWSE id=%u time=%.5f item=%d blade=%d gap_cm=%.5f yaw=%.5f"),
                        Wilds::Member(Site.Key,0),Now,Target.Item,Target.Blade,Target.Gap*Size,Target.Yaw);
            }
            const bool Found=Searched && Origin.Equals(Sample,.0001) &&
                Target.Blade!=INDEX_NONE && Target.Current(Island);
            const double Step=2.8*FMath::Clamp(Dt,0.,.10);
            Aim+=FMath::Clamp((Found ? Target.Yaw : 0.)-Aim,-Step,Step);
            // Ease back into a shallow sniff on bare ground. A disappearing
            // patch stops the chewing immediately but releases the neck gradually.
            const double TravelStep=5.*FMath::Clamp(Dt,0.,.10);
            Reach+=FMath::Clamp((Found ? 1. : 0.)-Reach,-TravelStep,TravelStep);
            const double Sniff=.46+.08*FMath::Cos(1.5*Beat);
            Feed*=FMath::Lerp(Sniff,1.,Wilds::Ramp(0.,1.,Reach));
            Bite*=Found ? Wilds::Ramp(.99,1.,Feed)*(1.-Wilds::Ramp(.01,.05,FMath::Abs(Aim-Target.Yaw))) : 0.;
        }
        Grazing=Feed;
        const double Idle=A.Rest*(1.-Feed);
        const double Pitch=-.435*Feed+.095*FMath::Sin(Cycle)*Pulse;
        const double Flick=(.04+.076*A.Listen)*FMath::Sin(Beat)+.048*A.Listen*FMath::Sin(3.*Beat);
        const double Ear=.79*Feed-.079*A.Listen+.42*Idle+
            1.10*Wilds::Ramp(0.,.27,T)*(1.-Wilds::Ramp(.71,1.,T));
        Rotate(Spine,Pitch);
        const double LeanNeck=(-.405+.039*Bite)*Feed+.097*A.Listen-.14*Idle-.22*Pulse;
        if (Aim!=0. && Feed>0.)
        {
            // Yaw about the bed normal through the neck after spine pitch.
            const FQuat BendSpine(-FVector::RightVector,Pitch);
            Orient(Neck,BendSpine.Inverse()*FQuat(FVector::UpVector,Aim*Feed)*BendSpine*
                FQuat(-FVector::RightVector,LeanNeck));
        }
        else Rotate(Neck,LeanNeck);
        Rotate(Head,(-.043+.043*Bite)*Feed+.14*Pulse);
        Rotate(Nose,.058*FMath::Sin(3.5*Beat));
        Rotate(Jaw,-.108*Bite*Feed);
        Rotate(Left,Ear+Flick);
        Rotate(Right,Ear-.86*Flick);
        Rotate(Tail,-.33*Pulse+.04*A.Look);
        const double Push=Site.RabbitLeg.Num() && T>0. && Site.RabbitLeg[0].InitialLift<=0.f ?
            1.-Wilds::Ramp(.045,.092,T) : 0.;
        FVector Back=FVector::ZeroVector;
        FQuat Turn=FQuat::Identity;
        HeldStart=false;
        if (A.Effort==0. && (T<=0. || T>=1.))
        {
            PlantedKey=Site.Key;
            PlantedAt=Now;
            PlantedCenter=A.Position;
            PlantedBed=A.Ground;
        }
        else if (Push<=0.) PlantedAt=-1.;
        if (Push>0.)
        {
            // During a jink, the body is still turning away from its old
            // stance. Recover both rear contacts in the current bed plane.
            const auto& Leg=Site.RabbitLeg[0];
            const FVector Normal=A.Ground.GetUpVector();
            if (!(Normal.Z>.5)) return -1.;
            const auto OnBed=[&](FVector V)
            {
                V.Z=-(Normal.X*V.X+Normal.Y*V.Y)/Normal.Z;
                return V;
            };
            const auto Prior=FRotator(0.,Leg.StartYaw,0.).Vector();
            const auto Takeoff=Leg.From+FVector(0.,0.,11.82*Size+.12);
            // A change of triangle under the nose can tilt the moving bed.
            // Keep the prior support frame while these two toes carry weight.
            if (PlantedAt>=0. && PlantedKey==Site.Key && PlantedAt<=Leg.Start &&
                Leg.Start-PlantedAt<=.20 && PlantedCenter.Equals(Takeoff,.03) &&
                PlantedBed.GetForwardVector().GetSafeNormal2D().Equals(Prior,.001) &&
                (PlantedBed.GetUpVector()|Normal)>.98)
            {
                HeldStart=true;
                Turn=A.Ground.Inverse()*PlantedBed;
                Back=A.Ground.UnrotateVector(PlantedCenter-A.Position)/Size;
            }
            else
            {
                const auto Start=FRotationMatrix::MakeFromXZ(OnBed(Prior).GetSafeNormal(),Normal).ToQuat();
                Turn=A.Ground.Inverse()*Start;
                Back=A.Ground.UnrotateVector(OnBed(Leg.From-A.Position)-FVector(0.,0.,13.*A.Effort))/Size;
            }
        }
        FVector Targets[4];
        for (int32 I=0;I<4;++I)
        {
            const auto& F=Legs[I];
            const bool Hind=I>=2;
            const double Touch=Wilds::Ramp(I==1?.959:.954,I==1?.988:.985,T);
            const double Heel=Hind ? -.35*Wilds::Ramp(0.,.13,T)*(1.-Wilds::Ramp(.26,.56,T)) :
                -.19*Wilds::Ramp(.80,.956,T)*(1.-Wilds::Ramp(.985,1.,T));
            const double Travel=T*T*(3.-2.*T);
            const double Lift=13.*A.Effort/Size;
            const double X=-(Hind?3.35:2.65)*FMath::Sin(Cycle)*Pulse;
            Targets[I]=At[F.Paw]+FVector(X,0.,(Hind?.90:2.15)*Pulse);
            if (Hind)
                Targets[I]=FMath::Lerp(Targets[I],Back+Turn.RotateVector(At[F.Paw]),Push);
            else
                Targets[I]=FMath::Lerp(Targets[I],At[F.Paw]+FVector(Distance*(1.-Travel),0.,-Lift),Touch);
            const double Lean=Hind ? 0. : Pitch;
            auto V=InPlane(Targets[I]-At[Spine])+Swing(InPlane(At[F.Heel]-At[F.Paw]),Heel)-
                Swing(InPlane(At[F.Top]-At[Spine]),Lean);
            double Roll=0.;
            if (Hind && Push>0.)
            {
                // Swing the whole chain sideways round the hip, retaining
                // its original lateral offset and both link lengths.
                const double Y0=At[F.Heel].Y-At[F.Top].Y;
                const double Y=Y0+Targets[I].Y-At[F.Paw].Y;
                const double Z=-FMath::Sqrt(FMath::Max(0.,V.Y*V.Y+Y*Y-Y0*Y0));
                Roll=FMath::Atan2(Y,-V.Y)-FMath::Atan2(Y0,-Z);
                V.Y=Z;
            }
            const double Cos=(V.SizeSquared()-F.L*F.L-F.R*F.R)/(2.*F.L*F.R);
            const double Bend=(F.Lower>F.Upper ? 1. : -1.)*FMath::Acos(FMath::Clamp(Cos,-1.,1.));
            const double U=FMath::Atan2(V.Y,V.X)-FMath::Atan2(F.R*FMath::Sin(Bend),F.L+F.R*FMath::Cos(Bend));
            const double First=U-F.Upper,Second=U+Bend-F.Lower;
            Rotate(F.Knee,Second-First);
            if (Hind && Push>0.)
            {
                const FQuat Bank(FVector::ForwardVector,Roll);
                const auto Tip=[](double R){return FQuat(-FVector::RightVector,R);};
                Orient(F.Top,Bank*Tip(First));
                Orient(F.Heel,Tip(-Second)*Bank.Inverse()*Tip(Heel));
                Orient(F.Paw,Tip(-Heel)*FQuat::Slerp(FQuat::Identity,Turn,Push));
            }
            else
            {
                Rotate(F.Top,First-Lean);
                Rotate(F.Heel,Heel-Second);
                Rotate(F.Paw,-Heel);
            }
        }
        Part.RefreshBoneTransforms();
        const auto& Live=Part.GetComponentSpaceTransforms();
        if (Live.Num()!=RabbitBones) return -1.;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // Report the actual support used for this pose. The archived 4 m
        // grid cannot resolve a refined bank or a triangle under the jaw.
        static const bool ReadBed=FParse::Param(FCommandLine::Get(),TEXT("RabbitBed"));
        if (ReadBed && Audit)
        {
            const FTransform& Placed=Part.GetComponentTransform();
            const FVector Point=Placed.TransformPosition(Live[Jaw].TransformPosition(LipInJaw));
            double Soil=0.;
            const bool Known=Island.FloorAt(Point,Soil);
            const double GroundCm=A.Position.Z-11.82*Size-.12-13.*A.Effort;
            UE_LOG(LogTemp,Display,TEXT("WILDS_BED id=%u time=%.5f xy_cm=%.6f,%.6f bed_cm=%.6f lip_cm=%.6f,%.6f,%.6f floor_cm=%.6f known=%d"),
                Wilds::Member(Site.Key,0),Now,A.Position.X,A.Position.Y,GroundCm,
                Point.X,Point.Y,Point.Z,Soil,int32(Known));
        }
#endif
        if (Browse && Audit && Bite>.01)
        {
            const FVector Lip=Live[Jaw].TransformPosition(LipInJaw);
            UE_LOG(LogTemp,Display,TEXT("WILDS_NIBBLE id=%u time=%.5f blade=%d turn=%.5f jaw=%.5f lip_cm=%.5f"),
                Wilds::Member(Site.Key,0),Now,Target.Blade,Aim*Feed,Bite,Target.WorstGap(Lip)*Size);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            // Registered target in the reference jaw frame. Keep the three
            // axes independent through any nonuniform grass scaling.
            if (ReadBed && FParse::Param(FCommandLine::Get(),TEXT("RabbitBlade")) &&
                Target.Current(Island))
            {
                const FQuat ReferenceJaw=Frame[Jaw]*Rest[Jaw].GetRotation();
                const auto BindPoint=[&](const FVector& P)
                {
                    const FVector Q=Part.GetComponentTransform().InverseTransformPosition(
                        Target.Grass.TransformPosition(P));
                    return At[Jaw]+ReferenceJaw.RotateVector(Live[Jaw].InverseTransformPosition(Q));
                };
                const FVector O=BindPoint(FVector::ZeroVector);
                const FVector U=BindPoint(FVector::ForwardVector)-O;
                const FVector V=BindPoint(FVector::RightVector)-O;
                const FVector W=BindPoint(FVector::UpVector)-O;
                UE_LOG(LogTemp,Display,TEXT("WILDS_BLADE id=%u time=%.5f item=%d blade=%d o=%.8f,%.8f,%.8f u=%.9f,%.9f,%.9f v=%.9f,%.9f,%.9f w=%.9f,%.9f,%.9f"),
                    Wilds::Member(Site.Key,0),Now,Target.Item,Target.Blade,
                    O.X,O.Y,O.Z,U.X,U.Y,U.Z,V.X,V.Y,V.Z,W.X,W.Y,W.Z);
            }
#endif
        }
        double Miss=0.;
        for (int32 I=0;I<4;++I)
            Miss=FMath::Max(Miss,FVector::Dist(Targets[I],Live[Legs[I].Paw].GetLocation()));
        return Miss;
    }
};

bool FResidentRabbit::Visible() const
{
    return Mesh.IsValid() && Mesh->IsVisible();
}

void FResidentRabbit::Clear()
{
    if (auto* Part=Mesh.Get()) Part->DestroyComponent();
    Mesh.Reset();
    Bind.Reset();
}

bool FResidentRabbit::Present(ALivingWilds& Owner,const AIsland& Island,USkeletalMesh* Body,const FWildSite& Site,
                            const Wilds::Pose& A,double Scale,double Now,double Distance,bool Audit)
{
    if (!IsValid(Body) || !A.Valid || Site.Kind!=Wilds::Rabbit || !(Scale>0.) || Scale>1.061) return false;
#if WITH_EDITOR
    if (Body->IsCompiling()) return false;
#endif
    const auto* Render=Body->GetResourceForRendering();
    if (!Render || !Render->IsInitialized() || Render->LODRenderData.IsEmpty() ||
        Render->LODRenderData[0].GetTotalFaces()!=3228 || !Body->GetSkeleton()) return false;
    const uint32 Id=Wilds::Member(Site.Key,0);
    const double Height=11.82*(.94+.12*Wilds::Unit(Id));
    const FTransform Origin(A.Ground,A.Position-FVector(0.,0.,Height),FVector(Scale));
    auto* Part=Mesh.Get();
    if (!Part || Part->GetSkinnedAsset()!=Body)
    {
        Clear();
        Bind=MakeShared<FRabbitBind>();
        if (!Bind->Read(Body->GetRefSkeleton())) return false;
        Part=NewObject<UPoseableMeshComponent>(&Owner,NAME_None,RF_Transient);
        Mesh=Part;
        Part->SetVisibility(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(true);
        Part->SetSkinnedAssetAndUpdate(Body);
        Part->SetupAttachment(Owner.GetRootComponent());
        Part->SetWorldTransform(Origin);
        Part->RegisterComponent();
        Part->SetComponentTickEnabled(false);
    }
    if (!Part->IsRegistered() || Part->IsCollisionEnabled() || !Bind ||
        Part->BoneSpaceTransforms.Num()!=RabbitBones) return false;
    Part->SetWorldTransform(Origin);
    const double Miss=Bind->Animate(*Part,Site,A,Now,Island,Distance,Audit);
    if (!(Miss>=0.)) return false;
    if (!Part->IsVisible())
    {
        Part->SetVisibility(true);
        if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_BRUSH_RABBIT member=%u body=%s bones=%d faces=%d collision=%d"),
            Wilds::Member(Site.Key,0),*Body->GetPathName(),Part->BoneSpaceTransforms.Num(),
            int32(Render->LODRenderData[0].GetTotalFaces()),int32(Part->IsCollisionEnabled()));
    }
    if (Audit)
    {
        static const bool Detail=FParse::Param(FCommandLine::Get(),TEXT("WildTravel"));
        if (Detail)
        {
            UE_LOG(LogTemp,Display,TEXT("WILDS_RABBIT id=%u time=%.5f alarm=%d head=%.4f ears=%.4f arc=%.4f scale=%.4f miss_cm=%.6f planted=%d graze=%.5f"),
                Id,Now,int32(Site.bAlarm),A.Head,A.Listen,A.Effort,Scale,Miss,int32(Bind->HeldStart),Bind->Grazing);
        }
    }
    return true;
}
