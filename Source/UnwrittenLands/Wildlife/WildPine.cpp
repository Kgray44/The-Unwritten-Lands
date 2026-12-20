#include "WildPine.h"
#include "WildClimb.h"
#include "WildEcology.h"
#include "WildBrush.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"

namespace
{
constexpr int32 CountPineBones=43;
struct FPineChain
{
    int32 Base,Mid,Heel,Pad,Claw;
};
}

struct FPineBind
{
    FTransform Rest[CountPineBones];
    FPineChain Limbs[4];
    int32 Chest,Spine,Pelvis,Neck,Head,Ears[2],Tail[Wilds::Brush::Bones+1];
    bool Read(const FReferenceSkeleton& Ref)
    {
        if (Ref.GetNum()!=CountPineBones) return false;
        for (int32 I=0;I<CountPineBones;++I)
        {
            Rest[I]=Ref.GetRefBonePose()[I];
            if (I) Rest[I]*=Rest[Ref.GetParentIndex(I)];
            if (!Rest[I].IsValid() || !Rest[I].GetScale3D().Equals(FVector::OneVector,.001)) return false;
        }
        const auto Find=[&](FName Name){return Ref.FindBoneIndex(Name);};
        Chest=Find(TEXT("chest"));
        Spine=Find(TEXT("spine"));
        Pelvis=Find(TEXT("pelvis"));
        if (Chest<=0 || Spine<=0 || Pelvis<=0) return false;
        Neck=Find(TEXT("neck"));
        Head=Find(TEXT("head"));
        Ears[0]=Find(TEXT("ear_left"));
        Ears[1]=Find(TEXT("ear_right"));
        if (Neck<=0 || Head<=0 || Ears[0]<=0 || Ears[1]<=0 ||
            !Rest[Head].GetLocation().Equals(FVector(6.86,0.,8.6),.01)) return false;
        for (int32 I=0;I<4;++I)
        {
            const bool Hind=I>=2;
            const auto Side=[&](const TCHAR* Stem){
                return Find(FName(*(FString(Stem)+(I%2?TEXT("_right"):TEXT("_left")))));
            };
            auto& L=Limbs[I];
            L={Side(Hind?TEXT("hip"):TEXT("shoulder")),Side(Hind?TEXT("knee"):TEXT("elbow")),
               Side(Hind?TEXT("hock"):TEXT("wrist")),Side(Hind?TEXT("rear"):TEXT("front")),
               Side(Hind?TEXT("claw_rear"):TEXT("claw_front"))};
            if (L.Base<=0 || L.Mid<=0 || L.Heel<=0 || L.Pad<=0 || L.Claw<=0 ||
                Ref.GetParentIndex(L.Mid)!=L.Base || Ref.GetParentIndex(L.Heel)!=L.Mid ||
                Ref.GetParentIndex(L.Pad)!=L.Heel || Ref.GetParentIndex(L.Claw)!=L.Pad ||
                !Rest[L.Pad].GetLocation().Equals(FVector(Hind?-5.1:8.2,I%2?3.38:-3.38,0.),.01)) return false;
        }
        for (int32 I=0;I<=Wilds::Brush::Bones;++I)
        {
            Tail[I]=Find(I==0 ? FName(TEXT("tail_base")) : I==Wilds::Brush::Bones ? FName(TEXT("tail_tip")) :
                         FName(*FString::Printf(TEXT("tail_%02d"),I)));
            if (Tail[I]<=0 || (I && Ref.GetParentIndex(Tail[I])!=Tail[I-1])) return false;
        }
        return true;
    }

    // Solve in component coordinates, then express all rotations in the imported
    // parent frames. Fold the heel toward a long reach before extending the leg.
    double Animate(UPoseableMeshComponent& Part,const FWildSite& Site,const Wilds::Pose& A,double Now) const
    {
        const auto& Ref=Part.GetSkinnedAsset()->GetRefSkeleton();
        FTransform P[CountPineBones];
        for (int32 I=0;I<CountPineBones;++I) P[I]=Rest[I];
        const auto Turn=[&](int32 K,FQuat Q){
            P[K].SetRotation((Q*Rest[K].GetRotation()).GetNormalized());
        };
        const auto Swing=[&](int32 K,const FQuat& Q){
            const FVector Origin=P[K].GetLocation();
            for (int32 I=K;I<CountPineBones;++I)
                if (I==K || Ref.BoneIsChildOf(I,K))
                {
                    P[I].SetLocation(Origin+Q.RotateVector(P[I].GetLocation()-Origin));
                    P[I].SetRotation((Q*P[I].GetRotation()).GetNormalized());
                }
        };
        const double Tilt=15.*A.Listen-23.*A.Head-5.*A.Rest+1.7*FMath::Sin(5.1*Now);
        Swing(Neck,FRotator(.44*Tilt,12.*A.Look,0.).Quaternion());
        Swing(Head,FRotator(.56*Tilt,19.*A.Look,0.).Quaternion());
        for (int32 I=0;I<2;++I)
            Swing(Ears[I],FRotator(9.*A.Listen+7.*FMath::Pow(FMath::Max(0.,FMath::Sin(7.*Now+I)),8.),
                                    (I?1.:-1.)*9.*A.Listen,0.).Quaternion());

        Wilds::Brush::Frame Rig[Wilds::Brush::Bones+1];
        Wilds::Brush::Bend(Rig,A,Now);
        for (int32 I=0;I<=Wilds::Brush::Bones;++I)
        {
            const int32 J=Tail[I];
            const auto Along=Rig[I].Right^Rig[I].Across;
            Turn(J,FRotationMatrix::MakeFromXY(-Along,Rig[I].Right).ToQuat());
            P[J].SetLocation(Rest[Tail[0]].GetLocation()+Rig[I].Center-Rig[0].Center);
        }

        FVector Feet[4];
        Wilds::ClimberPaws(Feet,A,Site,Now);
        const auto* Run=Site.Excursion.Num() && Site.Excursion[0].Phase!=Wilds::Excursion::Descend ?
            &Site.Excursion[0] : nullptr;
        // The existing trunk/ground samples are the centres of round toes.
        // Move the shoulder girdle and haunches toward long reaches. Fit both
        // sides together so planting one foot cannot pull the opposite foot free.
        FVector Shift[2]={FVector::ZeroVector,FVector::ZeroVector};
        for (int32 I=0;I<4;++I)
        {
            double Offset=.55;
            if (Run)
            {
                const auto Arc=Wilds::Excursion::At(Now-Run->Start,Run->Duration,Run->Height);
                Offset=Run->Phase==Wilds::Excursion::Drop ? .55+.06*Arc.Travel :
                    Run->Phase==Wilds::Excursion::Ascend ? .61-.06*Arc.Travel : .61;
            }
            Feet[I].Z+=6.4-Offset+.04;
        }
        for (int32 Pair=0;Pair<2;++Pair)
        {
            FVector& Delta=Shift[Pair];
            for (int32 Pass=0;Pass<4;++Pass)
            {
                bool Adjusted=false;
                for (int32 I=2*Pair;I<2*Pair+2;++I)
                {
                    const auto& L=Limbs[I];
                    const auto At=[&](int32 J){return Rest[J].GetLocation();};
                    const double Max=(At(L.Base)-At(L.Mid)).Size()+(At(L.Mid)-At(L.Heel)).Size()+
                        (At(L.Heel)-At(L.Pad)).Size()-.09;
                    const FVector Reach=Feet[I]-At(L.Base)-Delta;
                    if (Reach.SizeSquared()<=Max*Max) continue;
                    Delta+=Reach-Reach.GetSafeNormal()*Max;
                    Adjusted=true;
                }
                if (!Adjusted) break;
            }
            Delta=Delta.GetClampedToMaxSize(2.35);
        }
        for (int32 I=1;I<CountPineBones;++I)
        {
            if (I==Spine) P[I].AddToTranslation((Shift[0]+Shift[1])*.5);
            else if (I==Chest || Ref.BoneIsChildOf(I,Chest)) P[I].AddToTranslation(Shift[0]);
            else if (I==Pelvis || Ref.BoneIsChildOf(I,Pelvis)) P[I].AddToTranslation(Shift[1]);
        }
        double Worst=0.;
        for (int32 I=0;I<4;++I)
        {
            const auto& L=Limbs[I];
            const FVector B=Rest[L.Base].GetLocation(),M=Rest[L.Mid].GetLocation();
            const FVector H=Rest[L.Heel].GetLocation(),D=Rest[L.Pad].GetLocation();
            const double First=(M-B).Size(),Second=(H-M).Size(),Last=(D-H).Size();
            const FVector Goal=Feet[I];
            const FVector Base=P[L.Base].GetLocation();
            const FVector Reach=Goal-Base;
            const double Length=Reach.Size();
            const FVector Forward=Reach.GetSafeNormal();
            const FVector FootDir=(D-H)/Last;
            const double Cos=FMath::Clamp((Forward|FootDir),-1.,1.);
            const double Limit=FMath::Clamp((Length*Length+Last*Last-FMath::Square(First+Second-.001))/
                                           (2.*FMath::Max(Length,.001)*Last),-1.,1.);
            const double Alpha=FMath::Max(Cos,Limit);
            const FVector Tendon=Forward*Alpha+(FootDir-Forward*Cos).GetSafeNormal()*
                FMath::Sqrt(FMath::Max(0.,1.-Alpha*Alpha));
            const FVector Wish=Reach-Tendon*Last;
            const FVector Line=Wish.GetSafeNormal();
            const double Span=FMath::Clamp(Wish.Size(),FMath::Abs(First-Second)+.001,First+Second-.001);
            const double X=(Span*Span+First*First-Second*Second)/(2.*Span);
            const FVector Pole(I>=2?1.:-1.,I%2?.16:-.16,0.);
            const FVector Bend=(Pole-Line*(Line|Pole)).GetSafeNormal();
            const FVector Joint=Base+X*Line+FMath::Sqrt(FMath::Max(0.,First*First-X*X))*Bend;
            const FVector Ankle=Base+Span*Line;
            const FVector Pad=Ankle+Tendon*Last;
            Worst=FMath::Max(Worst,(Pad-Goal).Size());
            Turn(L.Base,FQuat::FindBetweenVectors(M-B,Joint-Base));
            Turn(L.Mid,FQuat::FindBetweenVectors(H-M,Ankle-Joint));
            Turn(L.Heel,FQuat::FindBetweenVectors(D-H,Pad-Ankle));
            P[L.Mid].SetLocation(Joint);
            P[L.Heel].SetLocation(Ankle);
            P[L.Pad].SetLocation(Pad);
            P[L.Claw].SetLocation(Rest[L.Claw].GetLocation()+Pad-D);
        }
        auto& Local=Part.BoneSpaceTransforms;
        for (int32 I=0;I<CountPineBones;++I)
        {
            Local[I]=I ? P[I].GetRelativeTransform(P[Ref.GetParentIndex(I)]) : P[I];
            if (!Local[I].IsValid()) return -1.;
        }
        Part.RefreshBoneTransforms();
        return Worst;
    }
};

bool FResidentPine::Visible() const
{
    return Mesh.IsValid() && Mesh->IsVisible();
}

void FResidentPine::Clear()
{
    if (auto* Part=Mesh.Get()) Part->DestroyComponent();
    Mesh.Reset();
    Bind.Reset();
}

bool FResidentPine::Present(ALivingWilds& Owner,USkeletalMesh* Body,const FWildSite& Site,
                            const Wilds::Pose& A,FVector Center,double Scale,double Now,bool Audit)
{
    if (!IsValid(Body) || !A.Valid || Site.Climb.Num()!=1 || !(Scale>0.) || Scale>1.) return false;
#if WITH_EDITOR
    if (Body->IsCompiling()) return false;
#endif
    const auto* Render=Body->GetResourceForRendering();
    if (!Render || !Render->IsInitialized() || Render->LODRenderData.IsEmpty() ||
        Render->LODRenderData[0].GetTotalFaces()!=4128 || !Body->GetSkeleton()) return false;
    const FQuat Facing=A.Facing.Quaternion();
    const FTransform Origin(Facing,Center-Facing.GetUpVector()*(6.4*Scale),FVector(Scale));
    auto* Part=Mesh.Get();
    if (!Part || Part->GetSkinnedAsset()!=Body)
    {
        Clear();
        Bind=MakeShared<FPineBind>();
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
        Part->BoneSpaceTransforms.Num()!=CountPineBones) return false;
    Part->SetWorldTransform(Origin);
    const double Miss=Bind->Animate(*Part,Site,A,Now);
    if (!(Miss>=0.)) return false;
    if (!Part->IsVisible())
    {
        Part->SetVisibility(true);
        if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_CLIMBER member=%u body=%s bones=%d faces=%d collision=%d"),
            Wilds::Member(Site.Key,0),*Body->GetPathName(),Part->BoneSpaceTransforms.Num(),
            int32(Render->LODRenderData[0].GetTotalFaces()),int32(Part->IsCollisionEnabled()));
    }
    if (Audit)
    {
        static const bool Detail=FParse::Param(FCommandLine::Get(),TEXT("WildTravel"));
        if (Detail)
        {
            const auto& Live=Part->GetComponentSpaceTransforms();
            if (Live.Num()!=CountPineBones) return false;
            const auto Tip=Live[Bind->Tail[Wilds::Brush::Bones]].GetLocation();
            UE_LOG(LogTemp,Display,TEXT("WILDS_PINE id=%u time=%.5f run=%d alarm=%d scale=%.4f miss_cm=%.5f tail=%.3f,%.3f,%.3f"),
                Wilds::Member(Site.Key,0),Now,int32(Site.Excursion.Num()>0),int32(Site.bAlarm),Scale,Miss,Tip.X,Tip.Y,Tip.Z);
        }
    }
    return true;
}
