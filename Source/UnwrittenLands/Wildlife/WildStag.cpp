#include "WildStag.h"

#if !UE_SERVER
#include "WildMotion.h"
#include "WildHoofBed.h"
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
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Rendering/SkeletalMeshRenderData.h"

namespace
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
FSoftObjectPath PreviewPath()
{
    FString Tag;
    if (!FParse::Value(FCommandLine::Get(),TEXT("CoastalStage="),Tag))
        return FSoftObjectPath(TEXT("/Game/UnwrittenLands/Wildlife/DA_CoastalStag.DA_CoastalStag"));
    if (!Tag.StartsWith(TEXT("Coastal146"),ESearchCase::CaseSensitive) || Tag.Len()>22) return {};
    for (int32 I=10;I<Tag.Len();++I)
        if (Tag[I]>127 || !FChar::IsAlnum(Tag[I])) return {};
    return FSoftObjectPath(FString::Printf(
        TEXT("/Game/UnwrittenLands/Wildlife/Staging/%s/DA_CoastalStag.DA_CoastalStag"),*Tag));
}
#endif

bool StagReady(const UWildStagSet* Asset,bool Preview)
{
    if (!IsValid(Asset) || !(Preview ? Asset->bApprovedForTrial : Asset->bApprovedForPlay) ||
        !IsValid(Asset->Body.Get()) || !Asset->Body->GetSkeleton() ||
        !FMath::IsFinite(Asset->ForwardCorrectionDegrees) || Asset->GroundPivot.ContainsNaN() ||
        Asset->GroundPivot.Size()>100.) return false;
#if WITH_EDITOR
    if (Asset->Body->IsCompiling()) return false;
#endif
    const auto& Materials=Asset->Body->GetMaterials();
    if (Materials.IsEmpty()) return false;
    for (const auto& Slot:Materials)
        if (!IsValid(Slot.MaterialInterface.Get())) return false;
    const auto* Render=Asset->Body->GetResourceForRendering();
    if (!Render || !Render->IsInitialized() || Render->LODRenderData.Num()!=2) return false;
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
            Clip->IsValidAdditive() || Clip->HasRootMotion() || !(Clip->GetPlayLength()>0.f) ||
            !Clip->IsCompressedDataValid() ||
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
            const int32 Index=Bones.MakeMeshPoseIndex(Bone).GetInt();
            if (!Local.IsValidIndex(Index)) return false;
            auto& Out=Local[Index];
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

namespace
{
void StagStream(const TCHAR* Event)
{
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("WildsAudit"));
    if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_STAG_STREAM event=%s"),Event);
}
}

void FWildStagTrial::Hide()
{
    if (auto* Current=Body.Get()) Current->DestroyComponent();
    Body.Reset();
    Slot=INDEX_NONE;
}

void FWildStagTrial::Clear()
{
    Hide();
    Set.Reset();
    if (Request && Request->IsActive())
    {
        if (Request->HasLoadCompleted())
        {
            Request->ReleaseHandle();
            StagStream(TEXT("release"));
        }
        else
        {
            Request->CancelHandle();
            StagStream(TEXT("cancel"));
        }
    }
    Request.Reset();
    Requested.Reset();
    Retry=0.;
    bChecked=false;
    Window={};
}

void FWildStagTrial::Select(ALivingWilds& Owner,const FWildCensus& Census,
                            TConstArrayView<FVector> Eyes,double Time,const FSoftObjectPath& Configured)
{
    static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("NoWildStag"));
    if (Disabled || Owner.GetNetMode()!=NM_Standalone || Eyes.Num()!=1 ||
        Eyes[0].ContainsNaN() || !FMath::IsFinite(Time))
    {
        if (bChecked || Slot!=INDEX_NONE) Clear();
        return;
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const bool Preview=FParse::Param(FCommandLine::Get(),TEXT("WildStag"));
    static const FSoftObjectPath Stage=Preview ? PreviewPath() : FSoftObjectPath();
    const FSoftObjectPath& Desired=Preview ? Stage : Configured;
    bPreview=Preview;
#else
    const FSoftObjectPath& Desired=Configured;
#endif
    if (Requested!=Desired)
    {
        Clear();
        Requested=Desired;
    }
    if (!Requested.IsValid()) return;

    // Only one real lead can justify a request. The 16 m warm band uses
    // raw distance, never the incumbent's six metre selection advantage.
    int32 Best=INDEX_NONE;
    double Limit=Wilds::StagWindow::AcquireCm;
    bool Near=false;
    for (int32 I=0;I<Census.Sites.Num();++I)
    {
        const auto& Site=Census.Sites[I];
        if (Site.Kind!=Wilds::Deer || Site.Herd.Num()!=Wilds::Herd::Size) continue;
        const double Range=FVector::Distance(Eyes[0],Wilds::DeerAt(Site,0,Time));
        if (!(Range<Wilds::StagWindow::PrefetchCm)) continue;
        Near=true;
        const double Distance=Range-(I==Slot?Wilds::StagWindow::BiasCm:0.);
        if (Distance<Limit) {Limit=Distance;Best=I;}
    }
    if (!Near)
    {
        // Drop presentation immediately. Only the load may survive a
        // brief trip beyond the outer band. Retry cannot mask expiry.
        if (Slot!=INDEX_NONE) Hide();
        if (bChecked && Window.Expired(Time)) Clear();
        return;
    }
    Window.Touch(Time);
    if (!bChecked)
    {
        bChecked=true;
        Request=UAssetManager::GetStreamableManager().RequestAsyncLoad(Requested);
        StagStream(Request ? TEXT("request") : TEXT("missing"));
    }
    if (Best==INDEX_NONE || Time<Retry || !Request || !Request->IsActive() ||
        !Request->HasLoadCompleted())
    {
        if (Slot!=INDEX_NONE) Hide();
        return;
    }
    auto* Candidate=Cast<UWildStagSet>(Request->GetLoadedAsset());
    // Recheck approval even on a cache hit. Cooked clips and their
    // skeleton are immutable for this handle. Editor reimport, slot
    // changes and asynchronous mesh compilation still get the full gate.
    bool Check=Candidate!=Set.Get();
#if WITH_EDITOR
    Check=true;
#endif
    if (!IsValid(Candidate) || !(bPreview ? Candidate->bApprovedForTrial : Candidate->bApprovedForPlay) ||
        !IsValid(Candidate->Body.Get()) || (Check && !StagReady(Candidate,bPreview)))
    {
        Reject(Time);
        return;
    }
    if (Candidate!=Set.Get()) StagStream(TEXT("ready"));
    if (Slot!=Best || Candidate!=Set.Get() ||
        (Body.IsValid() && Body->GetSkinnedAsset()!=Candidate->Body.Get())) Hide();
    Slot=Best;
    Set=Candidate;
    Observer=Eyes[0];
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
        Current->SetCastShadow(true);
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
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("WildsAudit"));
    bool Fit=true,Edges=true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (bPreview)
    {
        Fit=FParse::Param(FCommandLine::Get(),TEXT("WildHoofBed"));
        Edges=FParse::Param(FCommandLine::Get(),TEXT("WildHoofEdges"));
    }
#endif
    // Sample only the admitted leader. A rejected fit keeps the full
    // authored pose. FitHooves commits all four legs together.
    if (Fit && Lead.Effort<1.)
    {
        Wilds::CoastalReview::FootEdit Edits[4]{};
        if (Wilds::CoastalReview::FitHooves(*Current,*Asset,World,Lead.Effort,Edges,Ground,Edits))
        {
            if (Audit) for (int32 I=0;I<4;++I)
                UE_LOG(LogTemp,Display,TEXT("WILDS_HOOF member=%u t=%.5f limb=%d gap=%.5f lift=%.5f turn=%.4f patch=%d"),
                    Wilds::Member(Site.Key,0),Time,I,Edits[I].Gap,Edits[I].Lift,Edits[I].Turn,Edits[I].Patch);
        }
        else if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_HOOF rejected=%u t=%.5f"),Wilds::Member(Site.Key,0),Time);
    }
    Current->SetWorldTransform(World);
    // This manually sampled component has no tick. Give native mesh
    // streaming and the active view their normal LOD update.
    Current->UpdateLODStatus();
    Current->RefreshBoneTransforms();
    if (Audit)
    {
        const int32 Level=Current->GetPredictedLODLevel();
        const auto& Lods=Asset->Body->GetResourceForRendering()->LODRenderData;
        if (!Lods.IsValidIndex(Level)) return false;
        const FVector Neck=Current->GetBoneLocation(Asset->Neck,EBoneSpaces::WorldSpace);
        UE_LOG(LogTemp,Display,TEXT("WILDS_COASTAL world=%s key=%u member=%u t=%.5f preview=%d lod=%d faces=%d x=%.2f y=%.2f z=%.2f range=%.2f neck=%.3f run=%d alarm=%d travel=%.5f listen=%.5f feed=%.5f"),
            *Land.WorldId.ToString(EGuidFormats::Digits),Site.Key,Wilds::Member(Site.Key,0),Time,
            int32(bPreview),Level,Lods[Level].GetTotalFaces(),Pivot.X,Pivot.Y,Pivot.Z,
            FVector::Distance(Observer,Pivot),Neck.Z-Pivot.Z,int32(Site.bRunning),int32(Site.bAlarm),
            Lead.Effort,Lead.Listen,Lead.Head);
    }
    if (!Current->IsVisible()) Current->SetVisibility(true);
    return true;
}
#endif
