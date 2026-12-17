#include "ExplorerGear.h"

#include "ExplorerDynamics.h"
#include "../Horizon.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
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

void UExplorerGear::EndPlay(const EEndPlayReason::Type Reason)
{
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
    FabricWetness = float(ExplorerDynamics::Wetness(FabricWetness, 1., Seconds, Supply, Drying));
    BootWetness = float(ExplorerDynamics::Wetness(BootWetness, bWaterContact ? 1. : Air.Rain, Seconds,
                                                bWaterContact ? 3. : Uptake, Drying));
    if (IsValid(Layers))
    {
        Layers->SetScalarParameterValue(TEXT("FabricWetness"), FabricWetness);
        Layers->SetScalarParameterValue(TEXT("BootWetness"), BootWetness);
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
