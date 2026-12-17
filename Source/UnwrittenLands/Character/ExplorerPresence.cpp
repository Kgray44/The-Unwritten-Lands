#include "ExplorerPresence.h"

#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "ExplorerMotion.h"
#include "ExplorerGear.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UExplorerPresence* UExplorerPresence::Install(ACharacter* Walker)
{
    if (!IsValid(Walker)) return nullptr;
    if (auto* Existing = Walker->FindComponentByClass<UExplorerPresence>()) return Existing;
    auto* Presence = NewObject<UExplorerPresence>(Walker, NAME_None, RF_Transient);
    Presence->RegisterComponent();
    return Presence;
}

void UExplorerPresence::BeginPlay()
{
    Super::BeginPlay();
    ACharacter* Walker = Cast<ACharacter>(GetOwner());
    auto* Move = Walker ? Walker->GetCharacterMovement() : nullptr;
    if (!Move) return;

    Walker->MovementModeChangedDelegate.AddDynamic(this, &UExplorerPresence::ModeChanged);
    SetGroundResponse(Walker, Move->IsMovingOnGround());
}

void UExplorerPresence::EndPlay(const EEndPlayReason::Type Reason)
{
    if (ACharacter* Walker = Cast<ACharacter>(GetOwner()))
    {
        Walker->MovementModeChangedDelegate.RemoveDynamic(this, &UExplorerPresence::ModeChanged);
        SetGroundResponse(Walker, false);
    }
    Super::EndPlay(Reason);
}

void UExplorerPresence::ModeChanged(ACharacter* Walker, EMovementMode Previous, uint8 PreviousCustom)
{
    SetGroundResponse(Walker, Walker->GetCharacterMovement()->IsMovingOnGround());
}

void UExplorerPresence::SetGroundResponse(ACharacter* Walker, bool bGrounded)
{
    auto* Move = Walker->GetCharacterMovement();
    if (!Move || bGrounded == bApplied) return;
    bApplied = bGrounded;

    // Separate braking also applies in PhysFalling. Restore the pawn's own
    // lateral drag and acceleration on takeoff, including during prediction.
    if (!bGrounded)
    {
        Move->MaxAcceleration = PreviousResponse.Acceleration;
        Move->BrakingDecelerationWalking = PreviousResponse.Deceleration;
        Move->GroundFriction = PreviousResponse.SteeringFriction;
        Move->BrakingFriction = PreviousResponse.BrakingDrag;
        Move->RotationRate.Yaw = PreviousResponse.TurnDegreesPerSecond;
        Move->bUseSeparateBrakingFriction = bPreviousSeparate;
        Move->BrakingFrictionFactor = PreviousFactor;
        return;
    }
    PreviousResponse.Acceleration = Move->MaxAcceleration;
    PreviousResponse.Deceleration = Move->BrakingDecelerationWalking;
    PreviousResponse.SteeringFriction = Move->GroundFriction;
    PreviousResponse.BrakingDrag = Move->BrakingFriction;
    PreviousResponse.TurnDegreesPerSecond = Move->RotationRate.Yaw;
    bPreviousSeparate = Move->bUseSeparateBrakingFriction;
    PreviousFactor = Move->BrakingFrictionFactor;

    // Keep native prediction, ground tests, air control, jump and capsule.
    // Let a planted turn grip more than a released stick. Separate braking
    // prevents GroundFriction * the default factor from killing all coast.
    Move->MaxAcceleration = FMath::Clamp(Response.Acceleration, 500.f, 6000.f);
    Move->BrakingDecelerationWalking = FMath::Clamp(Response.Deceleration, 500.f, 6000.f);
    Move->GroundFriction = FMath::Clamp(Response.SteeringFriction, 0.f, 20.f);
    Move->bUseSeparateBrakingFriction = true;
    Move->BrakingFrictionFactor = 1.f;
    Move->BrakingFriction = FMath::Clamp(Response.BrakingDrag, 0.f, 20.f);
    if (Move->bOrientRotationToMovement && !Walker->bUseControllerRotationYaw)
        Move->RotationRate.Yaw = FMath::Clamp(Response.TurnDegreesPerSecond, 90.f, 1080.f);
}

bool UEmbodimentTrial::ShouldCreateSubsystem(UObject* Outer) const
{
#if WITH_EDITOR
    return Super::ShouldCreateSubsystem(Outer) &&
        (FParse::Param(FCommandLine::Get(), TEXT("Embodiment")) ||
         FParse::Param(FCommandLine::Get(), TEXT("ExplorerCourse")));
#else
    return false;
#endif
}

void UEmbodimentTrial::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (FParse::Param(FCommandLine::Get(), TEXT("Embodiment")))
        PawnStarted = APawn::OnPawnBeginPlay.AddUObject(this, &UEmbodimentTrial::ObservePawn);
}

void UEmbodimentTrial::Deinitialize()
{
    APawn::OnPawnBeginPlay.Remove(PawnStarted);
    Super::Deinitialize();
}

void UEmbodimentTrial::ObservePawn(APawn* Pawn)
{
    if (!Pawn || Pawn->GetWorld() != GetWorld() || !GetWorld()->IsGameWorld()) return;
    if (Pawn->GetClass()->GetPathName() == TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"))
    {
        auto* Walker = Cast<ACharacter>(Pawn);
        if (!UExplorerPresence::Install(Walker) || Walker->GetNetMode() == NM_DedicatedServer) return;
        if (FParse::Param(FCommandLine::Get(), TEXT("ExplorerStride")) &&
            !Walker->FindComponentByClass<UExplorerMotion>())
            NewObject<UExplorerMotion>(Walker, NAME_None, RF_Transient)->RegisterComponent();
#if WITH_EDITOR
        const bool bPack = FParse::Param(FCommandLine::Get(), TEXT("ExplorerPack"));
        const bool bLayers = FParse::Param(FCommandLine::Get(), TEXT("ExplorerLayers"));
        if ((bPack || bLayers) && !Walker->FindComponentByClass<UExplorerGear>())
        {
            auto* Gear = NewObject<UExplorerGear>(Walker, NAME_None, RF_Transient);
            if (bPack)
                Gear->PackMesh = LoadObject<UStaticMesh>(nullptr,
                    TEXT("/Game/UnwrittenLands/Characters/SM_TrailPack.SM_TrailPack"));
            if (bLayers)
                Gear->LayerMaterial = LoadObject<UMaterialInterface>(nullptr,
                    TEXT("/Game/UnwrittenLands/Characters/M_CoastalLayers.M_CoastalLayers"));
            if (bLayers && FParse::Param(FCommandLine::Get(), TEXT("ExplorerBody")))
                Gear->NearMaterial = LoadObject<UMaterialInterface>(nullptr,
                    TEXT("/Game/UnwrittenLands/Characters/M_CoastalView.M_CoastalView"));
            Gear->RegisterComponent();
        }
#endif
    }
}
