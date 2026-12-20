// Overlay on supported rests only. The playing clip remains the reference
// pose. No angle is integrated into the next sample and nothing owns travel.
#include "Components/PoseableMeshComponent.h"

struct FPineListen
{
    TWeakObjectPtr<UPoseableMeshComponent> Shown;
    double Start=-1.,Bearing=0.;
    bool Enabled=false;

    void Clear()
    {
        if (auto* Mesh=Shown.Get()) Mesh->DestroyComponent();
        Shown.Reset();
        Start=-1.;
        Bearing=0.;
        Enabled=false;
    }

    bool Apply(USkeletalMeshComponent& Base,int32 Support,uint64 Ticket,
               const Wilds::Windfall::Decision& Mind)
    {
        auto* Model=Base.GetSkeletalMeshAsset();
        auto* Mesh=Shown.Get();
        if (!Mesh)
        {
            if (!Mind.Wary()) return true;
            Mesh=NewObject<UPoseableMeshComponent>(Base.GetOwner(),NAME_None,RF_Transient);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetGenerateOverlapEvents(false);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetVisibility(false);
            Mesh->SetSkinnedAssetAndUpdate(Model);
            Mesh->SetWorldTransform(Base.GetComponentTransform());
            Mesh->RegisterComponent();
            Shown=Mesh;
        }
        if (!Mesh->IsRegistered() || Mesh->IsCollisionEnabled() || Mesh->GetOwner()!=Base.GetOwner() ||
            Mesh->GetSkinnedAsset()!=Model || !Model) return false;
        if (!Mind.Wary())
        {
            Mesh->SetVisibility(false);
            Base.SetVisibility(true);
            Start=-1.;
            return true;
        }
        if (Start<0.) Start=Mind.Last;
        const double T=Mind.Last-Start;
        if (Mind.Alarm)
        {
            const auto* PC=Base.GetWorld()->GetFirstPlayerController();
            if (!PC || !PC->GetPawn()) return false;
            const auto D=Base.GetComponentTransform().InverseTransformPosition(PC->GetPawn()->GetNavAgentLocation());
            const double Target=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)),-32.,32.);
            Bearing+=FMath::Clamp(Target-Bearing,-5.,5.);
        }
        const auto Ramp=[](double X){X=FMath::Clamp(X,0.,1.);return X*X*(3.-2.*X);};
        const double Amount=Ramp(T/.24)*(Mind.Alarm ? 1. : Ramp((Mind.QuietUntil-Mind.Last)/.68));
        const double Flick=FMath::Sin(T*9.)*FMath::Exp(-2.2*T);
        const double Tilt=Amount*(18.+2.*FMath::Sin(T*3.1));
        const double Yaw=Amount*(Bearing+3.*FMath::Sin(T*2.4));
        const double Tail=Amount*(18.*Flick+5.*FMath::Sin(T*2.));
        Mesh->SetWorldTransform(Base.GetComponentTransform());
        Mesh->CopyPoseFromSkeletalComponent(&Base);
        const auto& Bones=Model->GetRefSkeleton();
        auto& Local=Mesh->BoneSpaceTransforms;
        const auto& Ref=Base.GetComponentSpaceTransforms();
        if (Local.Num()!=Bones.GetNum() || Local.Num()!=Ref.Num()) return false;
        const auto Rotate=[&](FName Name,double Pitch,double Turn)
        {
            const int32 J=Bones.FindBoneIndex(Name);
            if (J<=0) return false;
            const int32 Parent=Bones.GetParentIndex(J);
            if (!Ref.IsValidIndex(Parent)) return false;
            const auto Q=Ref[Parent].GetRotation();
            const auto Delta=Q.Inverse()*FRotator(Pitch,Turn,0.).Quaternion()*Q;
            Local[J].SetRotation((Delta*Local[J].GetRotation()).GetNormalized());
            return Local[J].IsValid();
        };
        if (!Rotate(TEXT("neck"),Tilt*.45,Yaw*.4) || !Rotate(TEXT("head"),Tilt*.55,Yaw*.6) ||
            !Rotate(TEXT("ear_left"),9.*Amount*FMath::Sin(9.*T),6.*Amount) ||
            !Rotate(TEXT("ear_right"),6.*Amount*FMath::Sin(9.*T-.82),-6.*Amount) ||
            !Rotate(TEXT("tail_base"),Tail*.68,0.) || !Rotate(TEXT("tail_04"),Tail*.36,0.)) return false;
        Mesh->RefreshBoneTransforms();
        const auto& Posed=Mesh->GetComponentSpaceTransforms();
        if (Posed.Num()!=Ref.Num()) return false;
        double Drift=0.;
        for (FName Name:{FName(TEXT("front_left")),FName(TEXT("front_right")),FName(TEXT("rear_left")),FName(TEXT("rear_right"))})
        {
            const int32 I=Bones.FindBoneIndex(Name);
            if (I<0 || !Posed[I].Equals(Ref[I],.001)) return false;
            Drift=FMath::Max(Drift,FVector::Dist(Posed[I].GetTranslation(),Ref[I].GetTranslation()));
        }
        const auto Shift=[&](FName Name)
        {
            const int32 I=Bones.FindBoneIndex(Name);
            return I<0 ? -1. : FVector::Dist(Posed[I].GetTranslation(),Ref[I].GetTranslation());
        };
        const double Nose=Shift(TEXT("nose")),Tip=Shift(TEXT("tail_tip"));
        if (!(Nose>=0. && Tip>=0.)) return false;
        Base.SetVisibility(false);
        Mesh->SetVisibility(true);
        UE_LOG(LogTemp,Display,TEXT("PINE_LISTEN ticket=%llu time=%.5f cursor=%d amount=%.5f yaw=%.4f nose_cm=%.6f tail_cm=%.6f drift_cm=%.7f"),
            Ticket,Mind.Last,Support,Amount,Yaw,Nose,Tip,Drift);
        return true;
    }
};
