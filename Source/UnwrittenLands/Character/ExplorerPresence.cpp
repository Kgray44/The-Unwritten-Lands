#include "ExplorerPresence.h"
#include "ExplorerCrouch.h"
#include "../Kestrel/KestrelPractice.h"
#include "Components/CapsuleComponent.h"

#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "ExplorerMotion.h"
#include "ExplorerGear.h"
#include "ExplorerWardrobe.h"
#include "ExplorerFraming.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/LocalPlayer.h"
#include "ExplorerExpression.h"
#include "ExplorerHands.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/PackageName.h"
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

bool ExplorerCrouch::Lowered(const ACharacter* Walker)
{
    if (!IsValid(Walker)) return false;
    const auto* Move=Walker->GetCharacterMovement();
    return Walker->bIsCrouched || (Move && Move->bWantsToCrouch);
}

void ExplorerCrouch::Cancel(ACharacter* Walker)
{
    if (IsValid(Walker) && Walker->GetLocalRole()!=ROLE_SimulatedProxy)
        Walker->UnCrouch();
}

bool ExplorerCrouch::Toggle(ACharacter* Walker)
{
    if (!IsValid(Walker) || !Walker->IsLocallyControlled() || Walker->IsActorBeingDestroyed() ||
        Walker->GetLocalRole()==ROLE_SimulatedProxy) return false;
    auto* Move=Walker->GetCharacterMovement();
    if (!Move || !Move->CanEverCrouch()) return false;
    if (Move->bWantsToCrouch)
    {
        Cancel(Walker);
        return true;
    }
    if (!Move->IsMovingOnGround() || !Move->CurrentFloor.IsWalkableFloor() ||
        Walker->GetAttachParentActor() || Walker->IsPlayingRootMotion()) return false;
    if (const auto* Action=Walker->FindComponentByClass<UExplorerExpression>())
        if (Action->Expression.Gesture!=EExplorerGesture::Idle || Action->SeatedAmount()>.001f)
            return false;

    // Crouch() cannot renew intent if an overhead obstruction stopped UnCrouch.
    // A second tap under the same beam cancels the pending stand.
    if (Walker->bIsCrouched) Move->bWantsToCrouch=true;
    else Walker->Crouch();
    return Move->bWantsToCrouch;
}

double UExplorerPresence::Lowering(bool bCrouched,double Now)
{
    // Read once per game time across pose, camera and garment evaluation.
    // Reverse along the same curve on a quick tap. A newly visible proxy
    // starts in its actual stance instead of replaying a stale transition.
    const double Dt=Now-PostureTime;
    if (PostureTime<0. || Dt<0. || Dt>.40) PosturePhase=bCrouched ? 1. : 0.;
    else PosturePhase=FMath::Clamp(PosturePhase+Dt*(bCrouched ? 1./.22 : -1./.26),0.,1.);
    // Entering at speed can put the capsule under cover before the head
    // has finished its 220 ms descent. Advance only the visible pose when
    // that space is blocked. Never resize, move, or grant the pawn clearance.
    if (bCrouched && Dt>0. && PosturePhase<1.)
    {
        const auto* Walker=CastChecked<ACharacter>(GetOwner());
        const auto* Hull=Walker->GetCapsuleComponent();
        const auto* DefaultHull=GetDefault<ACharacter>(Walker->GetClass())->GetCapsuleComponent();
        const double Radius=FMath::Min(26.,.78*Hull->GetScaledCapsuleRadius());
        const double Rise=2.*(DefaultHull->GetUnscaledCapsuleHalfHeight()-
            Hull->GetUnscaledCapsuleHalfHeight())*Hull->GetShapeScale();
        const FVector Start=Hull->GetComponentLocation()+Walker->GetActorForwardVector()*5.+
            FVector::UpVector*(Hull->GetScaledCapsuleHalfHeight()-Radius-1.);
        FHitResult Cover;
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(ExplorerDuck),false,Walker);
        const FCollisionResponseParams HeadroomResponse(Hull->GetCollisionResponseToChannels());
        if (Rise>0. && Walker->GetWorld()->SweepSingleByChannel(Cover,Start,
            Start+FVector::UpVector*(Rise+9.),FQuat::Identity,Hull->GetCollisionObjectType(),
            FCollisionShape::MakeSphere(float(Radius)),Query,HeadroomResponse))
        {
            // Invert smoothstep on the blocked fraction of headroom. Round
            // up, and retain progress rather than rebounding out of cover.
            const double Required=1.-FMath::Clamp(double(Cover.Time),0.,1.);
            if (PosturePhase*PosturePhase*(3.-2.*PosturePhase)<Required)
            {
                double Below=PosturePhase,Above=1.;
                for (int32 I=0;I<6;++I)
                {
                    const double Mid=.5*(Below+Above);
                    if (Mid*Mid*(3.-2.*Mid)<Required) Below=Mid;
                    else Above=Mid;
                }
                PosturePhase=Above;
            }
        }
    }
    PostureTime=Now;
    return PosturePhase*PosturePhase*(3.-2.*PosturePhase);
}

double ExplorerCrouch::Amount(const ACharacter* Walker)
{
    if (!IsValid(Walker)) return 0.;
    auto* Presence=Walker->FindComponentByClass<UExplorerPresence>();
    const auto* World=Walker->GetWorld();
    return Presence && World ? Presence->Lowering(Walker->bIsCrouched,World->GetTimeSeconds()) :
        (Walker->bIsCrouched ? 1. : 0.);
}

double ExplorerCrouch::CarryZ(const ACharacter* Walker)
{
    if (!IsValid(Walker)) return 0.;
    const double Phase=Amount(Walker);
    if (!Walker->bIsCrouched && Phase==0.) return 0.;
    const auto* Standing=GetDefault<ACharacter>(Walker->GetClass());
    const double HalfChange=Standing->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()-
        Walker->GetCharacterMovement()->GetCrouchedHalfHeight();
    return (Walker->bIsCrouched ? HalfChange : 0.)-
        Phase*(HalfChange+Standing->BaseEyeHeight-Walker->CrouchedEyeHeight);
}

void UExplorerPresence::BeginPlay()
{
    Super::BeginPlay();
    ACharacter* Walker = Cast<ACharacter>(GetOwner());
    auto* Move = Walker ? Walker->GetCharacterMovement() : nullptr;
    if (!Move) return;

    // Install before the first predicted move on every copy including servers.
    Move->GetNavAgentPropertiesRef().bCanCrouch=true;
    Move->SetCrouchedHalfHeight(68.f);
    Move->MaxWalkSpeedCrouched=165.f;
    Walker->CrouchedEyeHeight=35.f;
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
    const bool Grounded=Walker->GetCharacterMovement()->IsMovingOnGround();
    if (!Grounded) ExplorerCrouch::Cancel(Walker);
    else if(auto* K=Walker->FindComponentByClass<UKestrelPractice>())K->ReleaseFlightMovement();
    SetGroundResponse(Walker,Grounded);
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
        if (!UExplorerPresence::Install(Walker)) return;
#if WITH_EDITOR
        const bool bOutfit = FParse::Param(FCommandLine::Get(), TEXT("ExplorerOutfit"));
        if (bOutfit && Walker->HasAuthority() && !Walker->FindComponentByClass<UExplorerAttire>())
            NewObject<UExplorerAttire>(Walker, NAME_None, RF_Transient)->RegisterComponent();
        if (FParse::Param(FCommandLine::Get(), TEXT("ExplorerExpression")))
        {
            UExplorerExpression::Install(Walker,FParse::Param(FCommandLine::Get(),TEXT("ExplorerRequests")));
        }
#endif
        if (Walker->GetNetMode() == NM_DedicatedServer) return;
        if (FParse::Param(FCommandLine::Get(), TEXT("ExplorerStride")) &&
            !Walker->FindComponentByClass<UExplorerMotion>())
        {
            auto* Motion=NewObject<UExplorerMotion>(Walker, NAME_None, RF_Transient);
#if WITH_EDITOR
            Motion->bPlantFeet=FParse::Param(FCommandLine::Get(),TEXT("ExplorerFooting"));
            Motion->bFitStandingBoots=FParse::Param(FCommandLine::Get(),TEXT("ExplorerSoleFit"));
            if (FParse::Param(FCommandLine::Get(),TEXT("ExplorerOpenHands")))
                Motion->FingerEase=.85f;
            // Only the isolated unattended sprint comparison uses the old cadence.
            if (FParse::Param(FCommandLine::Get(),TEXT("ExplorerCourse")) &&
                FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
                FParse::Param(FCommandLine::Get(),TEXT("LegacyStride")))
                Motion->bFitNearStride=false;
#endif
            Motion->RegisterComponent();
        }
#if WITH_EDITOR
        const bool bPack = FParse::Param(FCommandLine::Get(), TEXT("ExplorerPack"));
        const bool bLayers = bOutfit || FParse::Param(FCommandLine::Get(), TEXT("ExplorerLayers"));
        if ((bPack || bLayers) && !Walker->FindComponentByClass<UExplorerGear>())
        {
            auto* Gear = NewObject<UExplorerGear>(Walker, NAME_None, RF_Transient);
            if (bPack)
                Gear->PackMesh = LoadObject<UStaticMesh>(nullptr,
                    TEXT("/Game/UnwrittenLands/Characters/SM_TrailPack.SM_TrailPack"));
            if (bOutfit)
            {
                Gear->bSampleBootHeels=FParse::Param(FCommandLine::Get(),TEXT("ExplorerHeels"));
                if (bPack && !FParse::Param(FCommandLine::Get(), TEXT("ExplorerNoCloak")))
                    Gear->PackCentre = FVector(-26.5, 0., 33.);
                Gear->LayerMaterial = LoadObject<UMaterialInterface>(nullptr,
                    TEXT("/Game/UnwrittenLands/Characters/M_WandererBase.M_WandererBase"));
                if (!Gear->LayerMaterial) return;
            }
            else if (bLayers)
                Gear->LayerMaterial = LoadObject<UMaterialInterface>(nullptr,
                    TEXT("/Game/UnwrittenLands/Characters/M_CoastalLayers.M_CoastalLayers"));
            if (bLayers && FParse::Param(FCommandLine::Get(), TEXT("ExplorerBody")))
                Gear->NearMaterial = bOutfit ? Gear->LayerMaterial.Get() : LoadObject<UMaterialInterface>(nullptr,
                    TEXT("/Game/UnwrittenLands/Characters/M_CoastalView.M_CoastalView"));
            Gear->RegisterComponent();
            if (bOutfit && !Walker->FindComponentByClass<UExplorerWardrobe>())
            {
                auto* Dress = NewObject<UExplorerWardrobe>(Walker, NAME_None, RF_Transient);
                // A Wren player should not have to know the history of the
                // portrait experiments to get the complete simulation.
                const bool FullHair=FParse::Param(FCommandLine::Get(),TEXT("ExplorerFullHair")) ||
                    (!FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
                     FParse::Param(FCommandLine::Get(),TEXT("ExplorerWren")) &&
                     !FParse::Param(FCommandLine::Get(),TEXT("ExplorerLegacyHair")));
                // Keep the editable outfit defaults for all other play sessions.
                if (FParse::Param(FCommandLine::Get(), TEXT("ExplorerSienna")))
                    Dress->Appearance.SkinTone=FLinearColor::FromSRGBColor(FColor(153,111,84));
                if (FullHair || FParse::Param(FCommandLine::Get(), TEXT("ExplorerSwing")))
                    Dress->TurnResponse=.86f;
                // Keep the opt-in fitting comparison independent of the
                // normal island's accepted-handshake gaze.
                Dress->GripGlance=FParse::Param(FCommandLine::Get(), TEXT("ExplorerGlance")) ? 1.f : 0.f;
                if (FParse::Param(FCommandLine::Get(), TEXT("ExplorerRearEase")))
                    Dress->RearShoulderEase=1.f;
                // Optional local refit. Keep the same leader-pose follower and material.
                if (FParse::Param(FCommandLine::Get(), TEXT("ExplorerRidge")) &&
                    FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Tailor/SK_RidgeTunic")))
                {
                    Dress->TunicAsset = LoadObject<USkeletalMesh>(nullptr,
                        TEXT("/Game/UnwrittenLands/Characters/Tailor/SK_RidgeTunic.SK_RidgeTunic"));
                }
                if (!Dress->TunicAsset)
                {
                    Dress->TunicAsset = LoadObject<USkeletalMesh>(nullptr,
                        TEXT("/Game/UnwrittenLands/Characters/Tailor/SK_HillTunic.SK_HillTunic"));
                }
                Dress->BootsAsset = LoadObject<USkeletalMesh>(nullptr,
                    TEXT("/Game/UnwrittenLands/Characters/Tailor/SK_HillBoots.SK_HillBoots"));
                if (FParse::Param(FCommandLine::Get(), TEXT("ExplorerWelt")) &&
                    FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Tailor/M_WeltLeather")))
                {
                    Dress->BootFinish = LoadObject<UMaterialInterface>(nullptr,
                        TEXT("/Game/UnwrittenLands/Characters/Tailor/M_WeltLeather.M_WeltLeather"));
                    Dress->bUseBootWaterline = Dress->BootFinish!=nullptr;
                }
                if (!Dress->BootFinish && FParse::Param(FCommandLine::Get(), TEXT("ExplorerTrack")) &&
                    FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Tailor/M_TrackLeather")))
                    Dress->BootFinish = LoadObject<UMaterialInterface>(nullptr,
                        TEXT("/Game/UnwrittenLands/Characters/Tailor/M_TrackLeather.M_TrackLeather"));
                if (FullHair || FParse::Param(FCommandLine::Get(), TEXT("ExplorerBriar")))
                {
                    const bool bCombed=FullHair && FParse::Param(FCommandLine::Get(),TEXT("ExplorerLark"));
                    if (bCombed && FParse::Param(FCommandLine::Get(),TEXT("ExplorerFinch")) &&
                        FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_FinchFace")))
                    {
                        Dress->PortraitAsset = LoadObject<UStaticMesh>(nullptr,
                            TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_FinchFace.SM_FinchFace"));
                    }
                    if (bCombed && !Dress->PortraitAsset &&
                        FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_LarkFace")))
                    {
                        Dress->PortraitAsset = LoadObject<UStaticMesh>(nullptr,
                            TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_LarkFace.SM_LarkFace"));
                    }
                    if (!Dress->PortraitAsset && (FullHair || (FParse::Param(FCommandLine::Get(), TEXT("ExplorerWren")) &&
                        FParse::Param(FCommandLine::Get(), TEXT("ExplorerLinden")))) &&
                        FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_WrenFace")))
                    {
                        Dress->PortraitAsset = LoadObject<UStaticMesh>(nullptr,
                            TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_WrenFace.SM_WrenFace"));
                    }
                    if (!Dress->PortraitAsset && FParse::Param(FCommandLine::Get(), TEXT("ExplorerElm")) &&
                        FParse::Param(FCommandLine::Get(), TEXT("ExplorerLinden")) &&
                        FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_ElmFace")))
                    {
                        Dress->PortraitAsset = LoadObject<UStaticMesh>(nullptr,
                            TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_ElmFace.SM_ElmFace"));
                    }
                    if (!Dress->PortraitAsset && FParse::Param(FCommandLine::Get(), TEXT("ExplorerAsh")) &&
                        FParse::Param(FCommandLine::Get(), TEXT("ExplorerLinden")) &&
                        FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_AshFace")))
                    {
                        Dress->PortraitAsset = LoadObject<UStaticMesh>(nullptr,
                            TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_AshFace.SM_AshFace"));
                    }
                    if (!Dress->PortraitAsset && FParse::Param(FCommandLine::Get(), TEXT("ExplorerRowan")) &&
                        FParse::Param(FCommandLine::Get(), TEXT("ExplorerLinden")) &&
                        FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_RowanFace")))
                    {
                        Dress->PortraitAsset = LoadObject<UStaticMesh>(nullptr,
                            TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_RowanFace.SM_RowanFace"));
                    }
                    if (!Dress->PortraitAsset)
                        Dress->PortraitAsset = LoadObject<UStaticMesh>(nullptr,
                            TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_BriarFace.SM_BriarFace"));
                    if (Dress->PortraitAsset && (FullHair || FParse::Param(FCommandLine::Get(), TEXT("ExplorerLinden"))))
                    {
                        const bool Adaptive = FParse::Param(FCommandLine::Get(), TEXT("ExplorerIris"));
                        const bool Sable = Adaptive && FParse::Param(FCommandLine::Get(), TEXT("ExplorerSable"));
                        const bool Smile = Sable && FParse::Param(FCommandLine::Get(), TEXT("ExplorerSmile"));
                        const FName Cut=Dress->PortraitAsset->GetFName();
                        const bool bRadial=Cut==TEXT("SM_LarkFace") || Cut==TEXT("SM_FinchFace");
                        if (FullHair && bRadial &&
                            FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Portrait/M_LarkFace")))
                        {
                            Dress->PortraitFinish = LoadObject<UMaterialInterface>(nullptr,
                                TEXT("/Game/UnwrittenLands/Characters/Portrait/M_LarkFace.M_LarkFace"));
                            Dress->bAdaptiveEyes = Dress->PortraitFinish != nullptr;
                        }
                        if (!Dress->PortraitFinish && (FullHair || (Smile && FParse::Param(FCommandLine::Get(), TEXT("ExplorerChestnut")))) &&
                            FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Portrait/M_ChestnutFace")))
                        {
                            Dress->PortraitFinish = LoadObject<UMaterialInterface>(nullptr,
                                TEXT("/Game/UnwrittenLands/Characters/Portrait/M_ChestnutFace.M_ChestnutFace"));
                            Dress->bAdaptiveEyes = Dress->PortraitFinish != nullptr;
                        }
                        if (Dress->PortraitFinish && (FullHair || FParse::Param(FCommandLine::Get(), TEXT("ExplorerWren"))) &&
                            (FullHair || FParse::Param(FCommandLine::Get(), TEXT("ExplorerDrapeHair"))) &&
                            (Cut==TEXT("SM_WrenFace") || bRadial))
                        {
                            Dress->HairGravity=.86f;
                            Dress->bFitHairAtJaw=true;
                            Dress->bSimulateHairVolume=FullHair;
                        }
                        if (!Dress->PortraitFinish && Smile &&
                            FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Portrait/M_SmileFace")))
                        {
                            Dress->PortraitFinish = LoadObject<UMaterialInterface>(nullptr,
                                TEXT("/Game/UnwrittenLands/Characters/Portrait/M_SmileFace.M_SmileFace"));
                            Dress->bAdaptiveEyes = Dress->PortraitFinish != nullptr;
                        }
                        if (!Dress->PortraitFinish && Sable &&
                            FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Portrait/M_SableFace")))
                        {
                            Dress->PortraitFinish = LoadObject<UMaterialInterface>(nullptr,
                                TEXT("/Game/UnwrittenLands/Characters/Portrait/M_SableFace.M_SableFace"));
                            Dress->bAdaptiveEyes = Dress->PortraitFinish != nullptr;
                        }
                        if (!Dress->PortraitFinish && Adaptive &&
                            FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/Portrait/M_IrisFace")))
                        {
                            Dress->PortraitFinish = LoadObject<UMaterialInterface>(nullptr,
                                TEXT("/Game/UnwrittenLands/Characters/Portrait/M_IrisFace.M_IrisFace"));
                            Dress->bAdaptiveEyes = Dress->PortraitFinish != nullptr;
                        }
                        if (!Dress->PortraitFinish)
                            Dress->PortraitFinish = LoadObject<UMaterialInterface>(nullptr,
                                TEXT("/Game/UnwrittenLands/Characters/Portrait/M_LindenFace.M_LindenFace"));
                    }
                    else if (Dress->PortraitAsset && FParse::Param(FCommandLine::Get(), TEXT("ExplorerWillow")))
                        Dress->PortraitFinish = LoadObject<UMaterialInterface>(nullptr,
                            TEXT("/Game/UnwrittenLands/Characters/Portrait/M_WillowFace.M_WillowFace"));
                    else if (Dress->PortraitAsset && FParse::Param(FCommandLine::Get(), TEXT("ExplorerHazel")))
                        Dress->PortraitFinish = LoadObject<UMaterialInterface>(nullptr,
                            TEXT("/Game/UnwrittenLands/Characters/Portrait/M_HazelFace.M_HazelFace"));
                }
                if (!Dress->PortraitAsset && !FParse::Param(FCommandLine::Get(), TEXT("ExplorerClassicPortrait")))
                    Dress->PortraitAsset = LoadObject<UStaticMesh>(nullptr,
                        TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_WindwardFace.SM_WindwardFace"));
                if (!Dress->PortraitAsset)
                    Dress->PortraitAsset = LoadObject<UStaticMesh>(nullptr,
                        TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_WandererHead.SM_WandererHead"));
                if (!FParse::Param(FCommandLine::Get(), TEXT("ExplorerNoCloak")))
                    Dress->Wool = LoadObject<UMaterialInterface>(nullptr,
                        TEXT("/Game/UnwrittenLands/Characters/M_SaltWool.M_SaltWool"));
                if (FullHair && !Dress->bSimulateHairVolume)
                {
                    UE_LOG(LogTemp,Warning,TEXT("EMBODY_HAIR unavailable mesh=%s finish=%s"),
                        *GetNameSafe(Dress->PortraitAsset.Get()),*GetNameSafe(Dress->PortraitFinish.Get()));
                }
                Dress->RegisterComponent();
                if (Gear->NearMaterial)
                    NewObject<UExplorerEyesTrial>(Walker,NAME_None,RF_Transient)->RegisterComponent();
            }
        }
#endif
    }
}

UExplorerEyesTrial::UExplorerEyesTrial()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bAllowTickOnDedicatedServer = false;
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UExplorerEyesTrial::BeginPlay()
{
    Super::BeginPlay();
    Gear = GetOwner()->FindComponentByClass<UExplorerGear>();
    Boom = GetOwner()->FindComponentByClass<USpringArmComponent>();
    if (Boom.IsValid()) Boom->AddTickPrerequisiteComponent(this);
}

void UExplorerEyesTrial::EndPlay(const EEndPlayReason::Type Reason)
{
    if (OriginalArm > 0.f) SetPortrait(false);
    RestoreCamera();
    if (Boom.IsValid()) Boom->RemoveTickPrerequisiteComponent(this);
    if (Gear.IsValid()) Gear->ShowNearBody(false);
    Super::EndPlay(Reason);
}

// Session-only fitting on the existing spring arm. Capture its live socket
// once, before any lateral shift, and yield to later external camera edits.
void UExplorerEyesTrial::PreviewCamera(float DistanceCm, float ShoulderCm, bool bSteady)
{
    auto* Walker=Cast<ACharacter>(GetOwner());
    auto* PC=Walker ? Cast<APlayerController>(Walker->GetController()) : nullptr;
    if (!PC || !PC->IsLocalController() || PC->GetViewTarget()!=Walker || !Boom.IsValid() ||
        Walker->GetNetMode()!=NM_Standalone || !Walker->GetMesh() || Walker->GetMesh()->bOwnerNoSee ||
        Boom->TargetArmLength<=.01f || !FMath::IsFinite(DistanceCm) || !FMath::IsFinite(ShoulderCm)) return;
    auto* View=ULocalPlayer::GetSubsystem<UExplorerFraming>(PC->GetLocalPlayer());
    if (!View) return;
    if (OriginalArm>0.f) SetPortrait(false);
    if (BaseArm<=0.f)
    {
        CameraOwner=PC;
        BaseArm=LastArm=Boom->TargetArmLength;
        BaseSocket=LastSocket=Boom->SocketOffset;
        View->ResetFraming();
        View->Follow(Walker,BaseArm,BaseSocket,false,0.f);
    }
    View->PreviewFraming(DistanceCm,ShoulderCm,bSteady);
}

void UExplorerEyesTrial::RestoreCamera()
{
    if (BaseArm<=0.f) return;
    if (OriginalArm>0.f) SetPortrait(false);
    if (Boom.IsValid() && Boom->TargetArmLength==LastArm && Boom->SocketOffset==LastSocket)
    {
        Boom->TargetArmLength=BaseArm;
        Boom->SocketOffset=BaseSocket;
    }
    if (CameraOwner.IsValid())
        if (auto* View=ULocalPlayer::GetSubsystem<UExplorerFraming>(CameraOwner->GetLocalPlayer()))
            View->ResetFraming();
    BaseArm=0.f;
    CameraOwner.Reset();
}

// The optional solo fitting uses the same spring arm and right-button lens.
// V replaces arm and socket settings itself. Never overwrite that change.
float UExplorerEyesTrial::PortraitDistanceCm() const
{
    const auto* PC=PortraitOwner.Get();
    return PC && OriginalArm>0.f && Boom.IsValid() && PC->GetViewTarget()==GetOwner() &&
        Boom->TargetArmLength==PortraitArm && Boom->SocketOffset==PortraitSocket ? PortraitArm : 0.f;
}

void UExplorerEyesTrial::SetPortrait(bool bEnable, bool bDetail)
{
    auto* Walker = Cast<ACharacter>(GetOwner());
    auto* PC = Walker ? Cast<APlayerController>(Walker->GetController()) : nullptr;
    const bool bLocal = PC && PC->IsLocalController() && PC->GetViewTarget() == Walker;
    if (!bEnable)
    {
        if (OriginalArm <= 0.f) return;
        const bool bOwned = Boom.IsValid() && Boom->TargetArmLength == PortraitArm && Boom->SocketOffset == PortraitSocket;
        const bool bFirst = bLocal && Boom.IsValid() && Boom->TargetArmLength <= .01f &&
            Walker->GetMesh() && Walker->GetMesh()->bOwnerNoSee;
        if (bOwned)
        {
            Boom->TargetArmLength = OriginalArm;
            Boom->SocketOffset = OriginalSocket;
        }
        if (bLocal && PC == PortraitOwner.Get() && (bOwned || bFirst)) PC->SetControlRotation(OriginalLook);
        PortraitOwner.Reset();
        OriginalArm = 0.f;
        return;
    }
    if (!bLocal || Walker->GetNetMode() != NM_Standalone || !Boom.IsValid() ||
        !Walker->GetMesh() || Walker->GetMesh()->bOwnerNoSee || Walker->bUseControllerRotationYaw ||
        Boom->TargetArmLength <= .01f || Walker->GetVelocity().SizeSquared() > 4.)
        return;
    if (OriginalArm > 0.f)
    {
        // Switch framing without recapturing the return camera. Yield
        // if another camera owner has already taken control of the arm.
        if (PC != PortraitOwner.Get() || Boom->TargetArmLength != PortraitArm ||
            Boom->SocketOffset != PortraitSocket) return;
    }
    else
    {
        PortraitOwner = PC;
        OriginalArm = Boom->TargetArmLength;
        OriginalSocket = Boom->SocketOffset;
        OriginalLook = PC->GetControlRotation();
    }
    PortraitArm = bDetail ? 69.f : 99.f;
    PortraitSocket = FVector(0., 0., bDetail ? 58. : 57.);
    Boom->TargetArmLength = PortraitArm;
    Boom->SocketOffset = PortraitSocket;
    PC->SetControlRotation(FRotator(0., Walker->GetActorRotation().Yaw + (bDetail ? 183. : 166.), 0.));
}

void UExplorerEyesTrial::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta, Type, Tick);
    auto* Walker = Cast<ACharacter>(GetOwner());
    auto* PC = Walker ? Cast<APlayerController>(Walker->GetController()) : nullptr;
    if (OriginalArm > 0.f && (!Walker || !PC || PC != PortraitOwner.Get() || !Boom.IsValid() ||
        PC->GetViewTarget() != Walker || Boom->TargetArmLength != PortraitArm || Boom->SocketOffset != PortraitSocket ||
        Walker->GetVelocity().SizeSquared() > 4.))
        SetPortrait(false);
    if (!Gear.IsValid()) return;
    if (BaseArm>0.f && OriginalArm<=0.f)
    {
        if (!PC || CameraOwner.Get()!=PC || PC->GetViewTarget()!=Walker || !Boom.IsValid() ||
            !PC->IsLocalController() || !Walker->GetMesh()) RestoreCamera();
        else if (!Walker->GetMesh()->bOwnerNoSee && Boom->TargetArmLength>.01f)
        {
            const bool bUnchanged=Boom->TargetArmLength==LastArm && Boom->SocketOffset==LastSocket;
            const bool bReturned=Boom->TargetArmLength==BaseArm && Boom->SocketOffset==BaseSocket;
            if (!bUnchanged && !bReturned) RestoreCamera();
            else if (auto* View=ULocalPlayer::GetSubsystem<UExplorerFraming>(PC->GetLocalPlayer()))
            {
                const auto Frame=View->Follow(Walker,BaseArm,BaseSocket,false,Delta);
                Boom->TargetArmLength=LastArm=Frame.ArmLength;
                Boom->SocketOffset=LastSocket=Frame.SocketOffset;
            }
        }
    }
    if (!Boom.IsValid() || !PC || !PC->IsLocalController() || PC->GetViewTarget() != Walker ||
        !Walker->GetMesh() || !Walker->GetMesh()->bOwnerNoSee || Boom->TargetArmLength > .01f)
    {
        if (Gear->NearBody) Gear->ShowNearBody(false);
        return;
    }
    // Only correct the rotated socket after the controller enters first
    // person. Its exit path restores the original boom and shoulder offset.
    if (auto* View = ULocalPlayer::GetSubsystem<UExplorerFraming>(PC->GetLocalPlayer()))
        Boom->SocketOffset = View->Follow(Walker, 0.f, FVector::ZeroVector, true, Delta).SocketOffset;
}
