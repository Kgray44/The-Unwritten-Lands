#include "ExplorerGear.h"

#include "ExplorerDynamics.h"
#include "ExplorerWardrobe.h"
#include "ExplorerDrape.h"
#include "../Horizon.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

UExplorerGear::UExplorerGear()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bAllowTickOnDedicatedServer = false;
    PrimaryComponentTick.TickInterval = .1f;
}

void UExplorerGear::BeginPlay()
{
    Super::BeginPlay();
    ACharacter* Walker = Cast<ACharacter>(GetOwner());
    auto* Body = Walker ? Walker->GetMesh() : nullptr;
    if (!Body || GetNetMode() == NM_DedicatedServer || !Body->GetSkeletalMeshAsset())
    {
        SetComponentTickEnabled(false);
        return;
    }

    if (LayerMaterial)
    {
        Layers = UMaterialInstanceDynamic::Create(LayerMaterial, this);
        if (Layers)
        {
            for (int32 Slot = 0; Slot < Body->GetNumMaterials(); ++Slot)
            {
                PreviousMaterials.Add(Body->GetMaterial(Slot));
                Body->SetMaterial(Slot, Layers);
            }
        }
    }
    if (!PackMesh || Body->GetBoneIndex(Attachment) == INDEX_NONE)
    {
        SetComponentTickEnabled(IsValid(Layers));
        return;
    }

    // Use the reference pose, never the pose or net smoothing offset on the
    // join frame. A different skeleton or body shape can override the fitting.
    const FTransform Bone(Body->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Attachment));
    const FTransform Bind(Walker->GetBaseRotationOffset(), Walker->GetBaseTranslationOffset(), Body->GetRelativeScale3D());
    Pack = NewObject<UStaticMeshComponent>(Walker, NAME_None, RF_Transient);
    Pack->SetStaticMesh(PackMesh);
    Pack->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Pack->SetGenerateOverlapEvents(false);
    Pack->SetCanEverAffectNavigation(false);
    Pack->SetCullDistance(6000.f);
    Pack->SetupAttachment(Body, Attachment);
    Pack->SetRelativeTransform(FTransform(PackCentre).GetRelativeTransform(Bone * Bind));
    Pack->SetOwnerNoSee(Body->bOwnerNoSee);
    Pack->RegisterComponent();
    Cloth = Pack->CreateDynamicMaterialInstance(0);
}

void UExplorerGear::Cover(UExplorerWardrobe* Outfit)
{
    Wardrobe = Outfit;
    for (auto* Base : {Layers.Get(), NearLayers.Get()})
    {
        if (!Base) continue;
        Base->SetScalarParameterValue(TEXT("TunicOn"), Outfit && Outfit->Tunic ? 1.f : 0.f);
        Base->SetScalarParameterValue(TEXT("BootsOn"), Outfit && Outfit->Boots ? 1.f : 0.f);
        Base->SetScalarParameterValue(TEXT("HeadOn"), Outfit && Outfit->Portrait ? 1.f : 0.f);
        Base->SetScalarParameterValue(TEXT("NearView"), Base == NearLayers ? 1.f : 0.f);
    }
}

void UExplorerGear::ReleaseNearBody()
{
    if (IsValid(NearBody)) NearBody->DestroyComponent();
    if (PoseSource.IsValid() && PoseSource->VisibilityBasedAnimTickOption ==
        EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones)
        PoseSource->VisibilityBasedAnimTickOption = PreviousEvaluation;
    NearBody = nullptr;
    NearLayers = nullptr;
    NearOwner.Reset();
    if (Wardrobe.IsValid()) Wardrobe->View(PoseSource.IsValid() && PoseSource->bOwnerNoSee, false);
    PoseSource.Reset();
}

bool UExplorerGear::ShowNearBody(bool bFirstPerson)
{
    auto* Walker = Cast<ACharacter>(GetOwner());
    auto* PC = Walker ? Cast<APlayerController>(Walker->GetController()) : nullptr;
    auto* Body = Walker ? Walker->GetMesh() : nullptr;
    if (IsValid(Pack) && Body && Pack->bOwnerNoSee != Body->bOwnerNoSee)
        Pack->SetOwnerNoSee(Body->bOwnerNoSee);
    if (!PC || !PC->IsLocalController() || !Body || !Body->GetSkeletalMeshAsset() ||
        !NearMaterial || !Layers || !bFirstPerson || !Body->bOwnerNoSee)
    {
        if (NearBody) ReleaseNearBody();
        return false;
    }
    if (IsValid(NearBody) && NearOwner.Get() == PC &&
        NearBody->GetSkeletalMeshAsset() == Body->GetSkeletalMeshAsset()) return true;
    ReleaseNearBody();
    NearLayers = UMaterialInstanceDynamic::Create(NearMaterial, this);
    if (!NearLayers) return false;
    NearOwner = PC;
    NearLayers->SetScalarParameterValue(TEXT("FabricWetness"), FabricWetness);
    NearLayers->SetScalarParameterValue(TEXT("BootWetness"), BootWetness);
    NearBody = NewObject<USkeletalMeshComponent>(Walker, NAME_None, RF_Transient);
    NearBody->SetSkeletalMeshAsset(Body->GetSkeletalMeshAsset());
    NearBody->SetupAttachment(Body);
    NearBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    NearBody->SetGenerateOverlapEvents(false);
    NearBody->SetCanEverAffectNavigation(false);
    NearBody->SetOnlyOwnerSee(true);
    NearBody->SetCastShadow(false);
    NearBody->SetHiddenInSceneCapture(true);
    NearBody->SetVisibleInRayTracing(false);
    // The leader is hidden from its owner. Without this scoped override
    // Unreal can keep the pose ticking but stop publishing the bone matrices.
    PoseSource = Body;
    PreviousEvaluation = Body->VisibilityBasedAnimTickOption;
    Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    NearBody->SetLeaderPoseComponent(Body);
    for (int32 Slot = 0; Slot < NearBody->GetNumMaterials(); ++Slot)
        NearBody->SetMaterial(Slot, NearLayers);
    NearBody->RegisterComponent();
    if (Wardrobe.IsValid())
    {
        Cover(Wardrobe.Get());
        Wardrobe->View(true, true);
    }
    return true;
}

void UExplorerGear::EndPlay(const EEndPlayReason::Type Reason)
{
    ReleaseNearBody();
    if (auto* Walker = Cast<ACharacter>(GetOwner()); Walker && Walker->GetMesh() && Layers)
    {
        auto* Body = Walker->GetMesh();
        for (int32 Index = 0; Index < PreviousMaterials.Num() && Index < Body->GetNumMaterials(); ++Index)
            if (Body->GetMaterial(Index) == Layers) Body->SetMaterial(Index, PreviousMaterials[Index]);
    }
    if (IsValid(Pack)) Pack->DestroyComponent();
    Super::EndPlay(Reason);
}

void UExplorerGear::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta, Type, Tick);
    auto* Walker = CastChecked<ACharacter>(GetOwner());
    bHasSample = false;
    bWaterContact = false;
    auto* Body = Walker->GetMesh();
    if (NearBody && (!Body || !Body->bOwnerNoSee || !NearOwner.IsValid() ||
        Walker->GetController() != NearOwner.Get() || !Walker->IsLocallyControlled())) ReleaseNearBody();
    if (!Body || (!IsValid(Layers) && !IsValid(Cloth))) return;
    if (IsValid(Pack) && Pack->bOwnerNoSee != Body->bOwnerNoSee) Pack->SetOwnerNoSee(Body->bOwnerNoSee);
    if (!Walker->IsLocallyControlled() && !Body->WasRecentlyRendered(.5f))
    {
        LastSample = -1.;
        return;
    }
    if (!Island.IsValid())
    {
        TActorIterator<AIsland> It(GetWorld());
        if (It) Island = *It;
    }
    if (!Island.IsValid() || !Island->Ready) { LastSample = -1.; return; }
    const FVector Here = Walker->GetActorLocation();
    const FIslandSample Air = Island->SampleEnvironment(Here);
    if (!Air.bValid) { LastSample = -1.; return; }
    bHasSample = true;
    if (SampleWorld != Island->WorldId)
    {
        SampleWorld = Island->WorldId;
        LastSample = -1.;
        FabricWetness = BootWetness = Air.Wetness;
        StrapOffset = FVector::ZeroVector;
    }
    const double Seconds = LastSample < 0. ? 0. : FMath::Max(0., Air.ServerSeconds - LastSample);
    LastSample = Air.ServerSeconds;
    const double Feet = Here.Z - Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const double Depth = Air.Water.Valid ? Air.Water.SurfaceZ - Feet : -4.;
    bWaterContact = Depth >= -3.;
    // The authority checks mean depth. Cosmetics use the instantaneous
    // surface and never alter recovery, capsule or movement at the coast.
    const double Immersion = FMath::Clamp((Depth - 52.) / 88., 0., 1.);
    const double Supply = Uptake * Air.Rain + 1.5 * Immersion;
    const float Rate = Wardrobe.IsValid() ? ExplorerDrape::Evaporation(
        ExplorerDrape::Sun(Air.Climate.Light, Air.Climate.Elevation, Air.Climate.CloudDensity, Air.Rain),
        float(Air.Wind.Size())) : Drying;
    FabricWetness = float(ExplorerDynamics::Wetness(FabricWetness, 1., Seconds, Supply, Rate));
    BootWetness = float(ExplorerDynamics::Wetness(BootWetness, bWaterContact ? 1. : Air.Rain, Seconds,
                                                bWaterContact ? 3. : Uptake, Rate));
    if (Wardrobe.IsValid()) Wardrobe->Sample(*Island.Get(), Air, Seconds);
    if (IsValid(Layers))
    {
        Layers->SetScalarParameterValue(TEXT("FabricWetness"), FabricWetness);
        Layers->SetScalarParameterValue(TEXT("BootWetness"), BootWetness);
    }
    if (NearLayers)
    {
        NearLayers->SetScalarParameterValue(TEXT("FabricWetness"), FabricWetness);
        NearLayers->SetScalarParameterValue(TEXT("BootWetness"), BootWetness);
    }
    if (!IsValid(Cloth) || !IsValid(Pack)) return;
    // A loose end follows the delayed local gust and relaxes toward the
    // mean wind. No noise or private wave/season timer.
    const float Gust = Island->GustAt(Here, Air.ServerSeconds, .18f);
    const FVector Target = (FVector(Air.Wind, 0.) * (.055 + .16*Gust)).GetClampedToMaxSize(4.);
    StrapOffset = FMath::Lerp(StrapOffset, Target, 1.-FMath::Exp(-Seconds/.19));
    Cloth->SetScalarParameterValue(TEXT("FabricWetness"), FabricWetness);
    Cloth->SetVectorParameterValue(TEXT("StrapOffset"), FLinearColor(StrapOffset.X, StrapOffset.Y, 0.f));
}
