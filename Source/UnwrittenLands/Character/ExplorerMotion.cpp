#include "ExplorerMotion.h"
#include "ExplorerGear.h"

#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UExplorerMotion::UExplorerMotion()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bAllowTickOnDedicatedServer = false;
    PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UExplorerMotion::BeginPlay()
{
    Super::BeginPlay();
    ACharacter* Walker = Cast<ACharacter>(GetOwner());
    if (!Walker || !Walker->GetMesh() || !Walker->GetCharacterMovement())
    {
        SetComponentTickEnabled(false);
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("ExplorerStockFeet"))) bPlantFeet=false;
    Mesh = Walker->GetMesh();
    AddTickPrerequisiteComponent(Mesh.Get());
}

void UExplorerMotion::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Mesh.IsValid() && bScaled && Mesh->GlobalAnimRateScale == AppliedRate)
        Mesh->GlobalAnimRateScale = 1.f;
    Super::EndPlay(Reason);
}

void UExplorerMotion::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta, Type, Tick);
    if (!Mesh.IsValid()) return;
    const auto* Walker = CastChecked<ACharacter>(GetOwner());
    const auto* Move = Walker->GetCharacterMovement();
    if (!Move) return;

    const FVector Local = Walker->GetActorTransform().InverseTransformVectorNoScale(Walker->GetVelocity());
    Forward = float(Local.X);
    Right = float(Local.Y);
    Speed = float(Local.Size2D());
    Vertical = float(Local.Z);
    bGrounded = Move->IsMovingOnGround();
    if (FingerEase>0.f && Walker->IsLocallyControlled())
    {
        // Ease through takeoff and landing rather than popping to a fist.
        const float Travel=bGrounded ? FMath::Clamp((Speed-12.f)/145.f,0.f,1.f) : 0.f;
        const float Target=Travel*Travel*(3.f-2.f*Travel)*FMath::Clamp(FingerEase,0.f,1.f);
        HandRelease=FMath::Lerp(HandRelease,Target,1.f-FMath::Exp(-19.f*FMath::Max(Delta,0.f)));
    }
    else HandRelease=0.f;
    bAccelerating = !Move->GetCurrentAcceleration().IsNearlyZero();
    const auto& Floor = Move->CurrentFloor;
    const bool Supported = bGrounded && Floor.IsWalkableFloor();
    const FVector Normal = Supported ? Floor.HitResult.ImpactNormal : FVector::UpVector;
    const double Pitch = FMath::RadiansToDegrees(FMath::Atan2(-(Normal | Walker->GetActorForwardVector()), Normal.Z));
    SlopeDegrees = FMath::Lerp(SlopeDegrees, float(FMath::Clamp(Pitch, -42., 42.)), 1.f-FMath::Exp(-Delta*15.f));

    // Scope the rate adjustment to the in-place locomotion graph. Yield to
    // custom playback rates, authored montages and new animation classes.
    auto* Anim = Mesh->GetAnimInstance();
    // First person hides only the owner's leader, not the walking body.
    // Match gait to the same skeletal clock without adding another graph.
    const bool LocalOwner = Walker->IsLocallyControlled();
    const bool HiddenOwner = Mesh->bOwnerNoSee && LocalOwner;
    const USkeletalMeshComponent* Display = Mesh.Get();
    if (HiddenOwner)
    {
        if (!LocalGear.IsValid()) LocalGear = Walker->FindComponentByClass<UExplorerGear>();
        const auto* Near = bFitNearStride && LocalGear.IsValid() ? LocalGear->NearBody.Get() : nullptr;
        Display = IsValid(Near) && Near->IsRegistered() && Near->IsVisible() &&
            Near->GetAttachParent()==Mesh.Get() ? Near : nullptr;
    }
    const bool Visible = Display && Display->WasRecentlyRendered(.18f);
    // A glance above the horizon must not slow the legs on the first
    // frame back. Foot traces and lean still require visible geometry.
    // On the return to third person the last-render time on the leader
    // is stale until the renderer submits it again. Bridge only that gap.
    if (!LocalOwner || !bFitNearStride || !Mesh->IsVisible())
        NearReturnTime = 0.f;
    else if (HiddenOwner)
        NearReturnTime = Display ? .18f : 0.f;
    else
        NearReturnTime = Visible ? 0.f : FMath::Max(0.f, NearReturnTime - Delta);
    const bool Playing = Visible || (HiddenOwner && Display) || NearReturnTime > 0.f;
    static const FName Unarmed(TEXT("ABP_Unarmed_C"));
    const bool CanScale = bMatchSprint && Playing && Anim && Anim->GetClass()->GetFName() == Unarmed &&
        !Anim->IsAnyMontagePlaying() && !Walker->IsPlayingRootMotion() && !Walker->bIsCrouched;
    if (Visible && Mesh->GetPredictedLODLevel() <= 1 && Anim && Anim->GetClass()->GetFName() == Unarmed &&
        !Anim->IsAnyMontagePlaying() && !Walker->IsPlayingRootMotion() && !Walker->bIsCrouched &&
        (bGrounded || Move->IsFalling()))
    {
        const FVector Change = Balance.Primed ? Walker->GetVelocity()-PreviousVelocity : FVector::ZeroVector;
        const FVector Accel = Walker->GetActorTransform().InverseTransformVectorNoScale(Change)/FMath::Max(Delta,.001f);
        Balance.Update(Delta, Speed, Accel.X, Accel.Y, Vertical, SlopeDegrees, bGrounded);
        PreviousVelocity = Walker->GetVelocity();
    }
    else Balance = {};
    const float Scale = FMath::Clamp(BalanceAmount, 0.f, 1.f);
    TorsoPitch = float(Balance.Pitch)*Scale;
    TorsoRoll = float(Balance.Roll)*Scale;

    const float Rate = Mesh->GlobalAnimRateScale;
    if (Rate != AppliedRate) bScaled = false;
    if (Rate == 1.f || bScaled)
    {
        const float Goal = float(ExplorerDynamics::Cadence(Speed, JogSpeed, MaxRate, CanScale && bGrounded));
        AppliedRate = Goal == 1.f ? 1.f : FMath::Lerp(Rate, Goal, 1.f-FMath::Exp(-Delta*18.f));
        Mesh->GlobalAnimRateScale = AppliedRate;
        bScaled = AppliedRate != 1.f;
    }

    // Sample the final pose over the movement floor. The local leg layer
    // never emits events or alters authoritative movement.
    if (!Supported || Speed < 40.f || !Visible || Mesh->GetPredictedLODLevel() > 1)
    {
        LeftPlant = {};
        RightPlant = {};
        return;
    }
    const double Limit = ExplorerDynamics::ContactHeight(CanScale ? Speed : 0., Normal.Z, SprintContactCm);
    auto Contact = [&](FName Bone, bool LeftFoot, ExplorerDynamics::FFootPlant& Foot)
    {
        if (!Mesh->DoesSocketExist(Bone)) { Foot = {}; return; }
        const FVector Point = Mesh->GetSocketLocation(Bone);
        const double Offset = (Point - Floor.HitResult.ImpactPoint) | Normal;
        if (Foot.Update(Offset, true, Delta, Limit))
        {
            // A foot can be over empty space even when the capsule has a
            // floor. Validate just the candidate touchdown, not every frame.
            ++SupportChecks;
            FHitResult Sole;
            FCollisionQueryParams Query(SCENE_QUERY_STAT(ExplorerFootPlant), false, Walker);
            if (!LocalGear.IsValid()) LocalGear = Walker->FindComponentByClass<UExplorerGear>();
            Query.bReturnPhysicalMaterial = LocalGear.IsValid();
            if (!GetWorld()->LineTraceSingleByChannel(Sole, Point+FVector(0,0,6), Point-FVector(0,0,10),
                                                       ECC_Visibility, Query) || !Move->IsWalkable(Sole))
                return;
            ++Contacts;
            LastSupport = Sole.ImpactPoint;
            LastPlantLeft = LeftFoot;
            LastSupportNormal = Sole.ImpactNormal;
            if (LocalGear.IsValid()) LocalGear->RecordPlant(LeftFoot, Sole);
            OnFootPlant.Broadcast(LeftFoot, LastSupport);
        }
    };
    static const FName L(TEXT("ball_l")), R(TEXT("ball_r"));
    Contact(L, true, LeftPlant);
    Contact(R, false, RightPlant);
}
