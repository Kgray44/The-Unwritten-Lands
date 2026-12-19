#include "WildStag.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WildMotion.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimCurveTypes.h"
#include "Animation/AnimSequence.h"
#include "Animation/AttributesContainer.h"
#include "BonePose.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Rendering/SkeletalMeshRenderData.h"

namespace
{
bool StagReady(const UWildStagSet* Asset)
{
    if (!IsValid(Asset) || !Asset->bApprovedForTrial || !IsValid(Asset->Body.Get()) ||
        Asset->Body->IsCompiling() || !Asset->Body->GetSkeleton() ||
        !FMath::IsFinite(Asset->ForwardCorrectionDegrees) || Asset->GroundPivot.ContainsNaN() ||
        Asset->GroundPivot.Size()>100.) return false;
    const auto* Render=Asset->Body->GetResourceForRendering();
    if (!Render || !Render->IsInitialized() || Render->LODRenderData.Num()<2) return false;
    // Refuse the full-resolution authoring model, even if assigned by mistake.
    const int32 Near=Render->LODRenderData[0].GetTotalFaces();
    const int32 Far=Render->LODRenderData.Last().GetTotalFaces();
    if (Near<1 || Near>50000 || Far<1 || Far>12000 || Far>=Near) return false;
    const auto& Ref=Asset->Body->GetRefSkeleton();
    if (Ref.GetNum()<48 || Ref.GetNum()>64 || Asset->Toes.Num()!=4 ||
        Ref.FindBoneIndex(Asset->Neck)==INDEX_NONE) return false;
    for (int32 I=0;I<4;++I)
        if (Ref.FindBoneIndex(Asset->Toes[I])==INDEX_NONE || Asset->Toes[I]==Asset->Neck ||
            Asset->Toes.Find(Asset->Toes[I])!=I) return false;

    const UAnimSequence* Clips[]={Asset->Rest.Get(),Asset->Browse.Get(),Asset->Watch.Get(),
                                 Asset->Walk.Get(),Asset->Flight.Get()};
    constexpr double Durations[]={4.,3.,3.5,.75,.375};
    for (int32 I=0;I<5;++I)
    {
        const auto* Clip=Clips[I];
        if (!IsValid(Clip) || Clip->GetNumberOfSampledKeys()<2 || Clip->GetSkeleton()!=Asset->Body->GetSkeleton() ||
            Clip->IsValidAdditive() || Clip->HasRootMotion() || !Clip->IsValidToPlay() ||
            !FMath::IsNearlyEqual(double(Clip->GetPlayLength()),Durations[I],.002)) return false;
    }
    return true;
}

// Sample only the currently weighted clips. Component stores all bones and has
// no independent animation tick. Travel is distance-driven by the server gait.
bool ApplyStagPose(UPoseableMeshComponent& Component,const UWildStagSet& Set,
                   const Wilds::Pose& Lead,bool Run,double Clock)
{
    auto& Bones=Component.RequiredBones;
    auto& Local=Component.BoneSpaceTransforms;
    if (!Bones.IsValid() || Bones.GetCompactPoseNumBones()!=Local.Num() ||
        Bones.GetSkeletonAsset()!=Set.Body->GetSkeleton() || !Local.Num()) return false;
    FMemMark Mark(FMemStack::Get());
    FCompactPose Pose;
    Pose.SetBoneContainer(&Bones);
    FBlendedCurve Curves;
    Curves.InitFrom(Bones);
    UE::Anim::FStackAttributeContainer Attributes;
    FAnimationPoseData Data(Pose,Curves,Attributes);
    double Total=0.;
    auto Sample=[&](const UAnimSequence& Clip,double Weight,double Phase)
    {
        if (Weight<=.0001) return true;
        if (!FMath::IsFinite(Weight) || !FMath::IsFinite(Phase)) return false;
        Pose.ResetToRefPose();
        const double Seconds=(Phase-FMath::FloorToDouble(Phase))*Clip.GetPlayLength();
        Clip.GetAnimationPose(Data,FAnimExtractContext(Seconds,false));
        const double Alpha=Weight/(Total+Weight);
        for (const auto Bone:Pose.ForEachBoneIndex())
        {
            const auto& Atom=Pose[Bone];
            if (Atom.ContainsNaN() || !Atom.IsRotationNormalized()) return false;
            auto& Out=Local[Bones.MakeMeshPoseIndex(Bone).GetInt()];
            if (Total==0.) Out=Atom;
            else Out.BlendWith(Atom,float(Alpha));
        }
        Total+=Weight;
        return true;
    };
    const double Travel=FMath::Clamp(Lead.Effort,0.,1.);
    const double Watch=(1.-Travel)*FMath::Clamp(Lead.Listen,0.,1.);
    const double Feed=FMath::Clamp(Lead.Head,0.,1.-Travel-Watch);
    return Sample(*Set.Rest,1.-Travel-Watch-Feed,Clock/Set.Rest->GetPlayLength()) &&
           Sample(*Set.Browse,Feed,Clock/Set.Browse->GetPlayLength()) &&
           Sample(*Set.Watch,Watch,Clock/Set.Watch->GetPlayLength()) &&
           Sample(Run?*Set.Flight:*Set.Walk,Travel,Lead.Beat) && Total>.999;
}
}

void FWildStagTrial::Clear()
{
    if (auto* Current=Body.Get()) Current->DestroyComponent();
    Body.Reset();
    Set.Reset();
    Slot=INDEX_NONE;
}

void FWildStagTrial::Select(ALivingWilds& Owner,const FWildCensus& Census,
                            TConstArrayView<FVector> Eyes,double Time)
{
    if (!bChecked)
    {
        bChecked=true;
        if (Owner.GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("WildStag")))
        {
            Request=UAssetManager::GetStreamableManager().RequestAsyncLoad(FSoftObjectPath(
                TEXT("/Game/UnwrittenLands/Wildlife/DA_CoastalStag.DA_CoastalStag")));
        }
    }
    if (!Request || !Request->HasLoadCompleted() || Time<Retry) return;
    auto* Candidate=Cast<UWildStagSet>(Request->GetLoadedAsset());
    if (Owner.GetNetMode()!=NM_Standalone || Eyes.IsEmpty() || !StagReady(Candidate))
    {
        if (Slot!=INDEX_NONE) Clear();
        return;
    }
    int32 Best=INDEX_NONE;
    double Limit=2200.;
    for (int32 I=0;I<Census.Sites.Num();++I)
    {
        const auto& Site=Census.Sites[I];
        if (Site.Kind!=Wilds::Deer || Site.Herd.Num()!=Wilds::Herd::Size) continue;
        const FVector Lead=Wilds::DeerAt(Site,0,Time);
        for (const auto& Eye:Eyes)
        {
            const double Distance=FVector::Distance(Eye,Lead)-(I==Slot?400.:0.);
            if (Distance<Limit) {Limit=Distance;Best=I;}
        }
    }
    if (Slot!=Best || Set.Get()!=Candidate ||
        (Body.IsValid() && Body->GetSkinnedAsset()!=Candidate->Body.Get())) Clear();
    Slot=Best;
    Set=Candidate;
}

bool FWildStagTrial::Present(ALivingWilds& Owner,const AIsland& Land,const FWildSite& Site,
                             const Wilds::Pose& Lead,double Time)
{
    const auto* Asset=Set.Get();
    if (!Asset || !Lead.Valid || Site.Kind!=Wilds::Deer) return false;
    // Remove the legacy torso bob, since the authored clip carries its own.
    auto Ground=[&](FVector& Point)
    {
        double H;
        if (!Land.FloorAt(Point,H)) return false;
        const auto& Frame=Land.GetActorTransform();
        auto Relative=Frame.InverseTransformPosition(Point);
        Relative.Z=H;
        Point.Z=Frame.TransformPosition(Relative).Z;
        return !Point.ContainsNaN();
    };
    FVector Pivot=Lead.Position;
    const FVector Side=FRotator(0.,Lead.Facing.Yaw,0.).Quaternion().GetRightVector();
    FVector Right=Pivot+Side*21.,Left=Pivot-Side*21.;
    if (!Ground(Pivot) || !Ground(Right) || !Ground(Left) || FMath::Abs(Right.Z-Left.Z)>12.) return false;
    auto Facing=Lead.Facing;
    Facing.Roll=-FMath::RadiansToDegrees(FMath::Atan2(Right.Z-Left.Z,42.));
    const FQuat Rotation=Facing.Quaternion()*FRotator(0.,Asset->ForwardCorrectionDegrees,0.).Quaternion();
    constexpr double Scale=.752579;
    const FTransform World(Rotation,Pivot-Rotation.RotateVector(Scale*Asset->GroundPivot),FVector(Scale));
    if (World.ContainsNaN()) return false;
    auto* Current=Body.Get();
    if (!Current)
    {
        Current=NewObject<UPoseableMeshComponent>(&Owner,NAME_None,RF_Transient);
        Body=Current;
        Current->SetVisibility(false);
        Current->SetCanEverAffectNavigation(false);
        Current->SetGenerateOverlapEvents(false);
        Current->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Current->SetMobility(EComponentMobility::Movable);
        Current->SetSkinnedAssetAndUpdate(Asset->Body.Get());
        Current->SetupAttachment(Owner.GetRootComponent());
        Current->RegisterComponent();
        Current->SetComponentTickEnabled(false);
    }
    if (!Current->IsRegistered() || !Current->IsRenderStateCreated() ||
        !ApplyStagPose(*Current,*Asset,Lead,Site.bRunning,Time+4.*Wilds::Unit(Site.Key))) return false;
    Current->SetWorldTransform(World);
    Current->RefreshBoneTransforms();
    if (!Current->IsVisible()) Current->SetVisibility(true);
    return true;
}
#endif
