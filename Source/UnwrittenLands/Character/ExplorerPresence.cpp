#include "ExplorerPresence.h"

#include "Engine/World.h"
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
        UExplorerPresence::Install(Cast<ACharacter>(Pawn));
}
