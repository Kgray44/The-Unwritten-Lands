#include "FreeGazeCamera.h"
#include "../DiscoveryMode.h"
#include "GazeProjection.h"
#include "Math/InverseRotationMatrix.h"
#include "Math/RotationMatrix.h"
#include "../Horizon.h"
#include "../Character/ExplorerGear.h"
#include "../Character/ExplorerExpression.h"
#include "../Character/ExplorerCrouch.h"
#include "../Character/ExplorerWardrobe.h"
#include "Components/SkeletalMeshComponent.h"
#include "../UI/WayfinderHUD.h"
#include "../UI/WayfinderLens.h"
#include "../UI/WayfinderPreferences.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "SceneView.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/SpringArmComponent.h"

bool UFreeGazeLocal::TrialEnabled()
{
    return Unwritten::Discovery::Current().Gaze;
}

bool UFreeGazeLocal::ShouldCreateSubsystem(UObject* Outer) const
{
    return TrialEnabled() && Super::ShouldCreateSubsystem(Outer);
}

void UFreeGazeLocal::LocalPlayerAdded(ULocalPlayer* Player)
{
    if (Player!=GetLocalPlayer()) Sightline.Clear();
}

void UFreeGazeLocal::PlayerControllerChanged(APlayerController* PC)
{
    // A retiring manager may already have discarded its modifiers.
    Sightline.Clear();
    if (auto* Game=ObservedGame.Get()) Game->OnLocalPlayerAddedEvent.RemoveAll(this);
    ObservedGame.Reset();
    if (Manager.IsValid())
    {
        if (auto* OldPC = Manager->GetOwningPlayerController())
            OldPC->GetOnNewPawnNotifier().RemoveAll(this);
        if (auto* Old = Cast<UFreeGazeCamera>(Manager->FindCameraModifierByClass(UFreeGazeCamera::StaticClass())))
        {
            Old->Discontinuity();
            Old->SightOwner.Reset();
            Manager->RemoveCameraModifier(Old);
        }
        Manager.Reset();
    }
    if (Cast<AHorizonController>(PC) && PC->PlayerCameraManager && PC->GetLocalPlayer()==GetLocalPlayer())
    {
        Manager = PC->PlayerCameraManager;
        auto* Camera=Cast<UFreeGazeCamera>(Manager->AddNewCameraModifier(UFreeGazeCamera::StaticClass()));
        if (Camera && FParse::Param(FCommandLine::Get(),TEXT("GazeSightline")))
        {
            Camera->SightOwner=this;
            if (auto* Game=PC->GetGameInstance())
            {
                ObservedGame=Game;
                Game->OnLocalPlayerAddedEvent.AddUObject(this,&UFreeGazeLocal::LocalPlayerAdded);
            }
        }
        PC->GetOnNewPawnNotifier().AddUObject(this,&UFreeGazeLocal::PawnChanged);
    }
}

void UFreeGazeCamera::ClearSightline()
{
    if (auto* Publisher=SightOwner.Get()) Publisher->Sightline.Clear();
}

void UFreeGazeLocal::PawnChanged(APawn*)
{
    Sightline.Clear();
    if (Manager.IsValid())
        if (auto* Camera = UFreeGazeCamera::Find(Manager->GetOwningPlayerController()))
            Camera->Discontinuity();
}

void UFreeGazeLocal::Deinitialize()
{
    PlayerControllerChanged(nullptr);
    Super::Deinitialize();
}

UFreeGazeCamera::UFreeGazeCamera(const FObjectInitializer& Init) : Super(Init)
{
    Priority = 240; // after Wayfinder's look response, FOV, daylight and blur
}

UFreeGazeCamera* UFreeGazeCamera::Find(APlayerController* PC)
{
    return UFreeGazeLocal::TrialEnabled() && IsValid(PC) && PC->IsLocalController() && PC->PlayerCameraManager ?
        Cast<UFreeGazeCamera>(PC->PlayerCameraManager->FindCameraModifierByClass(StaticClass())) : nullptr;
}

ACharacter* UFreeGazeCamera::ActiveWalker(bool AllowMenu) const
{
    auto* PC = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
    if (!IsValid(PC) || !PC->IsLocalController() || !PC->GetLocalPlayer() ||
        PC->GetViewTarget()!=PC->GetPawn()) return nullptr;
    const auto* HUD = Cast<AWayfinderHUD>(PC->GetHUD());
    return !AllowMenu && HUD && HUD->IsFieldMenuOpen() ? nullptr : PC->GetCharacter();
}

bool FGazeRequest::Valid() const
{
    auto Within = [](TOptional<float> Value, float Min, float Max)
    {
        return !Value.IsSet() || (FMath::IsFinite(*Value) && *Value>=Min && *Value<=Max);
    };
    return !EyeOffset.ContainsNaN() && EyeOffset.SizeSquared() <= 25.*25. &&
        HorizontalFov>=5.f && HorizontalFov<=120.f && Within(FocusCm, 5.f, 10000000.f) &&
        Within(SensorMm, 4.f, 72.f) && Within(Kelvin, 1500.f, 15000.f) &&
        Within(FStop, 1.8f, 32.f) && Within(ExposureEV, -5.f, 5.f) &&
        (OutputPixels==FIntPoint::ZeroValue || (OutputPixels.X>0 && OutputPixels.Y>0 &&
         OutputPixels.X<=16384 && OutputPixels.Y<=16384));
}

FGazeLensSample FGazeLensSample::From(const FGazeRequest& Request)
{
    const auto Field=[](const TOptional<float>& V)
    {
        return V ? FreeGaze::FLensField{*V,1.f} : FreeGaze::FLensField{};
    };
    return {Request.EyeOffset,Request.HorizontalFov,Field(Request.FocusCm),Field(Request.FStop),
            Field(Request.ExposureEV),Field(Request.SensorMm),Field(Request.Kelvin)};
}

FGazeLensSample FGazeLensSample::Mix(const FGazeLensSample& A, const FGazeLensSample& B, double T)
{
    if (T>=1.) return B;
    if (T<=0.) return A;
    using Field=FreeGaze::FLensField;
    return {FMath::Lerp(A.EyeOffset,B.EyeOffset,T),FMath::Lerp(A.HorizontalFov,B.HorizontalFov,float(T)),
            Field::Mix(A.FocusCm,B.FocusCm,T),Field::Mix(A.FStop,B.FStop,T),
            Field::Mix(A.ExposureEV,B.ExposureEV,T),Field::Mix(A.SensorMm,B.SensorMm,T),
            Field::Mix(A.Kelvin,B.Kelvin,T)};
}

bool UFreeGazeCamera::Owns(UActorComponent* Owner, FGazeToken Token) const
{
    return Token.Camera.Get()==this && Token.Generation==Generation &&
        IsValid(Owner) && Owner==Instrument.Get();
}

bool UFreeGazeCamera::Matches(UActorComponent* Owner, FGazeToken Token) const
{
    return Owns(Owner,Token) && Owner->IsRegistered() && Walker.IsValid() &&
        Owner->GetOwner()==Walker.Get() && Walker.Get()==ActiveWalker();
}

EGazePhase UFreeGazeCamera::Request(UActorComponent* Owner, const FGazeRequest& Spec, FGazeToken& Out)
{
    if (bReset || !IsValid(Owner) || !Owner->IsRegistered() || Instrument.IsValid() || !Spec.Valid() ||
        !Walker.IsValid() || Walker.Get()!=ActiveWalker() || Owner->GetOwner()!=Walker.Get() || OverlayActive())
        return EGazePhase::Rejected;
    PriorLens = RenderedOptics;
    Exchange = {};
    if (Raise.Weight()==0. || PriorLens==FGazeLensSample::From(Spec))
        Exchange.Advance(true,0.,0.,true);
    ClearSightline();
    Instrument = Owner;
    Out = {this, ++Generation};
    Optics = Spec;
    bProjectionDirty = true;
    bReady = false;
    return EGazePhase::Accepted;
}

bool UFreeGazeCamera::Update(UActorComponent* Owner, FGazeToken Token, const FGazeRequest& Spec)
{
    if (!Spec.Valid() || !Matches(Owner, Token)) return false;
    if (Spec==Optics) return true;
    Optics = Spec;
    bProjectionDirty = true;
    bReady = false;
    return true;
}

EGazePhase UFreeGazeCamera::Observe(UActorComponent* Owner, FGazeToken Token, FGazeView& Out) const
{
    if (!Matches(Owner, Token))
    {
        Out = {};
        return EGazePhase::Rejected;
    }
    Out = Last;
    return bReady && Last.Frame+1>=GFrameCounter ? EGazePhase::Ready : EGazePhase::Accepted;
}

bool UFreeGazeCamera::Release(UActorComponent* Owner, FGazeToken Token)
{
    // A paused menu can suppress ModifyCamera. Always allow a matching cancellation.
    if (!Owns(Owner, Token)) return false;
    Cancel();
    return true;
}

void UFreeGazeCamera::Cancel()
{
    Instrument.Reset();
    Optics = {};
    bProjectionDirty = true;
    bReady = false;
}

bool UFreeGazeCamera::ApplyOptions(const FreeGaze::FCameraOptions& Options)
{
    if (!Options.Valid()) return false;
    ShoulderCm = float(Options.Shoulder);
    PivotHeightCm = float(Options.PivotCm);
    SwitchSeconds = .001f*Options.BlendMs;
    LookAheadCm = float(Options.AnticipationCm);
    HeadMotion = .01f*Options.BobPercent;
    RunMotion = .01f*Options.RunPercent;
    LateralSway = .01f*Options.SwayPercent;
    AccelerationMotion = .01f*Options.AccelPercent;
    PitchMotion = .01f*Options.RotationPercent;
    Breathing = .01f*Options.BreathPercent;
    Landing = .01f*Options.LandingPercent;
    EyeFov = float(Options.EyeDegrees);
    SprintDegrees = float(Options.SprintFov);
    HorizontalRate = Options.FollowRate();
    VerticalRate = Options.HeightRate();
    RecoveryRate = Options.RestoreRate();
    RecenterRate = Options.ReturnRate();
    return true;
}

bool UFreeGazeCamera::SameOverlayOwner(const APlayerController* PC) const
{
    return IsValid(PC) && CameraOwner && CameraOwner->GetOwningPlayerController()==PC &&
        PC->PlayerCameraManager==CameraOwner && PC->IsLocalController() && PC->GetLocalPlayer() &&
        IsValid(GetWorld()) && !IsDisabled();
}

// Call only after verifying the local owner. A pause can revoke the action
// while we still need to absorb queued look on that same controller.
bool UFreeGazeCamera::CanOverlay(const AWayfinderHUD* HUD) const
{
    const auto* PC=CameraOwner->GetOwningPlayerController();
    return IsValid(HUD) && PC->GetHUD()==HUD && HUD->GetWorld()==GetWorld() &&
        Walker.IsValid() && Walker.Get()==PC->GetPawn() && Walker.Get()==PC->GetViewTarget() &&
        !PC->IsPaused() && !bReset && Arm.IsValid() &&
        !Instrument.IsValid() && Raise.Weight()==0. && !InspectModal.IsBound() && !HUD->IsFieldMenuOpen();
}

void UFreeGazeCamera::RevokeOverlay()
{
    if (OverlayController.IsExplicitlyNull() || OverlayEndFrame!=MAX_uint64) return;
    // Revoke the action now. Possession can change before this controller's
    // accumulated look is processed. Never carry a pawn or a pose across it.
    OverlayHUD.Reset();
    OverlayEndFrame=GFrameCounter;
}

bool UFreeGazeCamera::OverlayBlocksLook()
{
    if (OverlayController.IsExplicitlyNull()) return false;
    if ((OverlayEndFrame==MAX_uint64 || OverlayEndFrame==GFrameCounter) &&
        SameOverlayOwner(OverlayController.Get()) && OverlayWorld.Get()==GetWorld())
    {
        if (OverlayEndFrame==MAX_uint64 && !CanOverlay(OverlayHUD.Get())) RevokeOverlay();
        return true;
    }
    OverlayController.Reset();
    OverlayWorld.Reset();
    OverlayHUD.Reset();
    return false;
}

bool UFreeGazeCamera::OverlayActive()
{
    return OverlayBlocksLook() && OverlayEndFrame==MAX_uint64;
}

FGazeOverlayToken UFreeGazeCamera::BeginOverlay(AWayfinderHUD* HUD)
{
    auto* PC=CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
    if (OverlayActive() || !SameOverlayOwner(PC) || !CanOverlay(HUD)) return {};
    OverlayHUD=HUD;
    OverlayController=PC;
    OverlayWorld=GetWorld();
    OverlayEndFrame=MAX_uint64;
    return {this,++OverlayGeneration};
}

bool UFreeGazeCamera::HasOverlay(AWayfinderHUD* HUD, FGazeOverlayToken Token)
{
    return Token.Camera.Get()==this && Token.Generation==OverlayGeneration && HUD && OverlayHUD.Get()==HUD &&
        OverlayActive();
}

bool UFreeGazeCamera::EndOverlay(AWayfinderHUD* HUD, FGazeOverlayToken Token)
{
    if (!HasOverlay(HUD,Token)) return false;
    RevokeOverlay();
    return true;
}

void UFreeGazeCamera::BeginModal()
{
    RevokeOverlay();
    ClearSightline();
    // Pause can suppress the next camera update. Keep the pose that
    // belongs to the currently displayed view until that update runs.
    Cancel();
    bHeld = false;
    Orbit = FRotator::ZeroRotator;
    Intent = {};
}

void UFreeGazeCamera::Discontinuity()
{
    RevokeOverlay();
    ClearSightline();
    if (bPresentation) Present(Arm.IsValid() && Arm->TargetArmLength<=.01f);
    bPresentation = false;
    bNearBody = false;
    PairWeight=0.;
    PairCentre=FVector::ZeroVector;
    Ahead = ThirdSocket = FVector::ZeroVector;
    ArmCm = 325.;
    EyeMotion = {};
    SeatProvider.Reset();
    SeatFrame=MAX_uint64;
    SeatInput={};
    Ride={};
    bRiding=false;
    ShoulderMotion = {};
    PreviousAim = FRotator::ZeroRotator;
    LeanRoom = 0.;
    RenderedOptics = {};
    PriorLens = {};
    Exchange = {};
    Sprint = 0.;
    Intent = {};
    Last = {};
    Cancel();
    Walker.Reset();
    Outfit.Reset();
    Expression.Reset();
    Arm.Reset();
    bReset = true;
    bHeld = false;
    Orbit = FRotator::ZeroRotator;
    Offset = FVector::ZeroVector;
}

void UFreeGazeCamera::Present(bool bNear)
{
    auto* Pawn = Walker.Get();
    if (!Pawn || !Pawn->GetMesh()) return;
    const bool Changed = bNearBody!=bNear;
    bNearBody = bNear;
    const bool bStockNear = Arm.IsValid() && Arm->TargetArmLength<=.01f;
    bPresentation = bStockNear!=bNear;
    if (!Changed && Pawn->GetMesh()->bOwnerNoSee==bNear) return;
    CSV_SCOPED_TIMING_STAT_GLOBAL(GazePresentation);
    Pawn->GetMesh()->SetOwnerNoSee(bNear);
    auto* Gear = Pawn->FindComponentByClass<UExplorerGear>();
    const bool bLocalBody = Gear && Gear->ShowNearBody(bNear);
    if (auto* Dress = Pawn->FindComponentByClass<UExplorerWardrobe>())
        Dress->View(bNear,bLocalBody);
}

bool UFreeGazeCamera::SubmitSeat(UActorComponent* Provider, FVector SupportUp,
                                  float Weight, float EyeDropCm, float Pull)
{
    const FreeGaze::FSeatSample Sample{SupportUp.X,SupportUp.Y,SupportUp.Z,Weight,EyeDropCm,Pull};
    auto* Pawn=ActiveWalker(true);
    if (!Pawn || !IsValid(Provider) || !Provider->IsRegistered() || Provider->GetOwner()!=Pawn ||
        !Sample.Valid()) return false;
    if (SeatFrame!=MAX_uint64 && SeatFrame+1>=GFrameCounter &&
        SeatProvider.IsValid() && SeatProvider.Get()!=Provider) return false;
    SeatProvider=Provider;
    SeatFrame=GFrameCounter;
    SeatInput=Sample;
    return true;
}

void UFreeGazeCamera::SubmitBase(ACharacter* Pawn, bool bFirst, float FollowCm,
                                 FVector Socket, float NormalFov, float TargetFov)
{
    if (!Pawn || Pawn!=ActiveWalker(true) || !FMath::IsFinite(FollowCm) || Socket.ContainsNaN() ||
        !FMath::IsFinite(NormalFov) || !FMath::IsFinite(TargetFov)) return;
    BasePawn = Pawn;
    BaseFrame = GFrameCounter;
    bBaseFirst = bFirst;
    BaseDistance = FMath::Clamp(FollowCm,150.f,600.f);
    BaseSocket = Socket;
    BaseFov = FMath::Clamp(NormalFov,20.f,120.f);
    if (!OverlayBlocksLook()) InspectGoal = FMath::Clamp(TargetFov,20.f,BaseFov);
}

bool UFreeGazeCamera::ProcessViewRotation(AActor* Target, float, FRotator& Rotation, FRotator& Delta)
{
    if (OverlayBlocksLook())
    {
        // Keep the travel basis and held orbit. The live solver still
        // follows the body, applies comfort settings and sweeps geometry.
        Delta=FRotator::ZeroRotator;
        return false;
    }
    bHeld = false;
    auto* Pawn = ActiveWalker();
    // ToggleView can submit during input dispatch, before the normal end-of-tick handoff.
    const bool Submitted=BasePawn.Get()==Pawn && BaseFrame!=MAX_uint64 &&
        (BaseFrame==GFrameCounter || BaseFrame+1==GFrameCounter);
    if (!Pawn || Target!=Pawn || Pawn!=Walker.Get() || !Arm.IsValid() || Instrument.IsValid()) return false;
    auto* PC = CameraOwner->GetOwningPlayerController();
    if (!PC->IsInputKeyDown(EKeys::LeftAlt)) return false;
    const bool InEye=Submitted ? bBaseFirst : Arm->TargetArmLength<=0.f;

    // The device-specific delta already went through Enhanced Input and
    // Wayfinder. Only divert look while held, leaving the travel basis intact.
    bHeld = true;
    Orbit.Yaw = InEye ? FreeGaze::HeldEntryYaw(Orbit.Yaw,Delta.Yaw) :
        FRotator::NormalizeAxis(Orbit.Yaw+Delta.Yaw);
    const double Pitch = FRotator::NormalizeAxis(Rotation.Pitch);
    const double Current = Pitch+Orbit.Pitch;
    Orbit.Pitch = FreeGaze::HeldPitch(Current,Delta.Pitch)-Pitch;
    Delta.Yaw = Delta.Pitch = 0.;
    return false;
}

bool UFreeGazeCamera::ModifyCamera(float Dt, FMinimalViewInfo& View)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(FreeGaze_Resolve);
    CSV_SCOPED_TIMING_STAT_GLOBAL(GazeResolve);
    CSV_CUSTOM_STAT_GLOBAL(GazeCalls,1,ECsvCustomStatOp::Accumulate);
    auto* Pawn = ActiveWalker(true);
    if (!IsValid(Pawn) || !FMath::IsFinite(Dt) || Dt<0.f)
    {
        Discontinuity();
        return false;
    }
    auto* PC = CameraOwner->GetOwningPlayerController();
    const auto* Menu = Cast<AWayfinderHUD>(PC->GetHUD());
    const bool Modal = Menu && Menu->IsFieldMenuOpen();
    if (Modal)
    {
        BeginModal();
        const auto* Lens = Cast<UWayfinderLens>(CameraOwner->FindCameraModifierByClass(UWayfinderLens::StaticClass()));
        // Wayfinder suspends its opening shot while the possessed walker
        // is visiting the survey. Keep the normal camera solver in charge.
        const auto* Visitor=Cast<AHorizonController>(PC);
        if (Lens && Lens->OpeningIsland.IsValid() && !(Visitor && Visitor->IsProvinceVisit(Pawn)))
        {
            Discontinuity();
            return false;
        }
    }
    const FVector Here = Pawn->GetActorLocation();
    // Native crouch moves the capsule centre immediately. Measure travel at
    // standing height so neither the follow spring nor touchdown sees a step.
    // Keep the actual capsule as the collision origin, including under a beam.
    const double CrouchWeight=ExplorerCrouch::Amount(Pawn);
    const auto* Defaults=GetDefault<ACharacter>(Pawn->GetClass());
    const auto* Hull=Pawn->GetCapsuleComponent();
    const double StandingHalf=Defaults->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
    const double HeightChange=(StandingHalf-Pawn->GetCharacterMovement()->GetCrouchedHalfHeight())*
        Hull->GetShapeScale();
    const double CentreLoss=Pawn->bIsCrouched ? HeightChange : 0.;
    const FVector Anchor=Here+FVector::UpVector*CentreLoss;
    // A long frame alone should not lower a stationary photographer's lens.
    // Recheck current geometry and optics and mark a prediction cut. Explicit
    // travel, modal entry and possession changes have already revoked ownership.
    if (Dt>.5f && FreeGaze::KeepLensAfterGap(Dt,(Anchor-Previous).SizeSquared(),
            Walker.Get()==Pawn && Arm.IsValid(), Instrument.IsValid() &&
            Instrument->IsRegistered() && Instrument->GetOwner()==Pawn))
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("FieldLatency")))
            UE_LOG(LogTemp,Display,TEXT("GAZE_GAP frame=%llu dt=%.6f travel=%.2f"),
                GFrameCounter, Dt, (Anchor-Previous).Size());
        bReset = true;
        bReady = false;
        bProjectionDirty = true;
        bHeld = false;
        Orbit = FRotator::ZeroRotator;
        Ahead = FVector::ZeroVector;
        Sprint = 0.;
    }
    else if (Walker.Get()!=Pawn || !Arm.IsValid() || Dt>.5f ||
        (Anchor-Previous).SizeSquared()>FMath::Square(120.+1200.*Dt))
    {
        if (Instrument.IsValid() && FParse::Param(FCommandLine::Get(),TEXT("FieldLatency")))
            UE_LOG(LogTemp,Display,TEXT("FIELD_CUT frame=%llu dt=%.6f travel=%.2f owner=%d arm=%d"),
                GFrameCounter,Dt,(Anchor-Previous).Size(),int(Walker.Get()==Pawn),int(Arm.IsValid()));
        Discontinuity();
        Walker = Pawn;
        Outfit = Pawn->FindComponentByClass<UExplorerGear>();
        Expression = Pawn->FindComponentByClass<UExplorerExpression>();
        Arm = Pawn->FindComponentByClass<USpringArmComponent>();
    }
    if (!Arm.IsValid())
    {
        ClearSightline();
        return false;
    }
    if (Instrument.IsStale() || (Instrument.IsValid() && (!Instrument->IsRegistered() || Instrument->GetOwner()!=Pawn))) Cancel();

    auto* Profile = PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>();
    // Refresh the native tuning only on profile changes. This keeps
    // per-instance editor adjustments intact between successful applies.
    if (Profile && SettingsRevision!=Profile->CameraRevision)
    {
        if (ApplyOptions(Profile->Options.Gaze)) SettingsRevision=Profile->CameraRevision;
    }
    const bool Immediate = Profile && Profile->Options.ReducedMotion;
    const double Scale = Profile ? Profile->Options.Distance*.01 : 1.;
    const auto* Boom = Arm.Get();
    const bool Submitted = BasePawn.Get()==Pawn && (BaseFrame==GFrameCounter || Modal);
    const bool First = Submitted ? bBaseFirst : Boom->TargetArmLength <= .01f;
    const bool Raised = Instrument.IsValid();
    if (Modal && !First && !Raised && InspectModal.IsBound() && InspectModal.Execute(Pawn,View))
    {
        Present(false);
        Previous=Anchor;
        bReset=bProjectionDirty=true;
        Intent.bCut=true;
        return false;
    }
    const FVector Travel = Anchor-Previous;
    Previous = Anchor;
    const bool Snap = bReset || Immediate || Modal;
    const bool Linked=SeatFrame!=MAX_uint64 && (SeatFrame+1>=GFrameCounter || Modal) &&
        SeatProvider.IsValid() &&
        SeatProvider->IsRegistered() && SeatProvider->GetOwner()==Pawn;
    const bool Aboard=Linked && SeatInput.Weight>0.;
    const bool WasAboard=bRiding;
    bRiding=Aboard;
    const double PriorSeatDrop=Ride.Drop;
    if (Linked || Ride.Weight>0.)
        Ride.Advance(Linked ? SeatInput : FreeGaze::FSeatSample{},Dt,Snap,HorizonStabilization);
    if (!Linked && SeatFrame!=MAX_uint64)
    {
        SeatFrame=MAX_uint64;
        SeatProvider.Reset();
    }
    const double Rest=Expression.IsValid() ? FMath::Clamp(Expression->SeatedAmount(),0.f,1.f) : 0.;
    const double Sitting=FMath::Max(Rest,Ride.Weight);
    const double Drop=FMath::Max(76.*Rest,Ride.Drop);
    const double IncomingFov = View.FOV;
    const double InspectTarget = Raised || Modal ? BaseFov : InspectGoal;
    if (Submitted)
    {
        ArmCm = BaseDistance;
        ThirdSocket = BaseSocket;
        Inspect = Snap ? InspectTarget : FreeGaze::Approach(Inspect,InspectTarget,11.,Dt);
        // The upstream modifier already composed the user's FOV.
        View.FOV = float(FMath::Clamp(View.FOV*Inspect/BaseFov,20.,120.));
    }
    else if (!First)
    {
        // Core mutates both of these on V. Never feed the eye socket back
        // into a partially completed third-person transition.
        ArmCm = Boom->TargetArmLength;
        ThirdSocket = Boom->SocketOffset;
    }
    const double PriorEye = Blend.Weight(), PriorOptical = Raise.Weight();
    const bool Entering = First || Raised;
    const FRotator PreviousOrbit = Orbit;
    const bool HoldEye=First && !Raised && bHeld;
    const bool Aligning = (Entering ? !HoldEye : !bHeld) && !PreviousOrbit.IsZero();
    FRotator Aim = (Modal ? View.Rotation : PC->GetControlRotation()).GetNormalized();
    const double TravelYaw=Aim.Yaw;
    Orbit.Pitch = FreeGaze::LimitOrbitPitch(Aim.Pitch,Orbit.Pitch);
    // The camera changes perspective while Alt is down. Keep movement
    // on the controller's basis until release, even in the middle of V.
    const auto AdvanceLook = [&](FRotator& Look, const FreeGaze::FBlend& State, double Step)
    {
        if (!Entering)
        {
            if (!bHeld && !Look.IsZero())
            {
                Look.Yaw=Snap ? 0. : FreeGaze::ReturnAngle(Look.Yaw,Step,RecenterRate);
                Look.Pitch=Snap ? 0. : FreeGaze::ReturnAngle(Look.Pitch,Step,RecenterRate);
            }
            return Step;
        }
        if (HoldEye) return FreeGaze::HeldEntry(Look.Yaw,State,Step,SwitchSeconds,RecenterRate,Snap);
        return FreeGaze::AlignLook(Look.Yaw,Look.Pitch,State,Step,SwitchSeconds,RecenterRate,Snap);
    };
    const double EyeDt=AdvanceLook(Orbit,Blend,Dt);
    const double EyeWeight = Blend.Advance(Entering,EyeDt,SwitchSeconds,Snap);
    const double OpticalWeight = FreeGaze::AlignedOptics(Raise,Blend,Raised,Dt,SwitchSeconds,Snap,
        PriorEye,Orbit.Yaw,Orbit.Pitch);
    // Normalize the base first. A rapid reversal across both pitch limits
    // must not wrap the combined angle to the opposite side of the horizon.
    Aim.Pitch += Orbit.Pitch;
    Aim.Yaw = FRotator::NormalizeAxis(Aim.Yaw+Orbit.Yaw);
    Aim.Roll = 0.;
    const double Goal = FMath::Clamp(ArmCm*Scale,150.,600.);
    const bool Cut = bReset || Immediate;
    Distance = Goal+DistanceFollow.Advance(Distance-Goal,0.,Cut ? 0. : 10.,Dt,450.);
    // Clear the centre ray for the raised grapple. The sight owns activation
    // and the player's configured shoulder stays intact for the return.
    bool ToolSight = false;
    if (!Raised && EyeWeight<1. && !Modal && !bHeld && OpticalWeight==0. && !(Menu && Menu->IsGestureWheelOpen()))
    {
        const auto* Explorer = Cast<AHorizonController>(PC);
        bool Latched = false;
        ToolSight = Explorer && Explorer->GrappleSight(Latched) && !OverlayBlocksLook();
    }
#if WITH_EDITOR
    if (bProbeFixedShoulder) ToolSight=false;
#endif
    // Use the rise over the follow distance. The same overhead sight needs
    // less pitch on a long boom. The tool stays on the right on either side.
    // The pitch is the player's composed look, including any Alt return.
    const auto ToolShoulder = [&](double Pitch)
    {
        const double Wide = ShoulderCm<0.f ? -60. : 60.;
        if (Pitch<=0.) return Wide;
        const double Rise = Distance*FMath::Tan(FMath::DegreesToRadians(FMath::Min(Pitch,75.)));
        return FMath::Lerp(Wide,18.,FMath::SmoothStep(225.,335.,Rise));
    };
    const double PriorSide = FramedShoulder;
    // Do not reverse the shoulder arc across the head mid-V. Finish on
    // the departure side. At full eye the arm has no weight and can reset.
    const bool KeepSide = ToolSight && First && PriorSide*ShoulderCm<0.;
    const double ShoulderGoal = KeepSide ? PriorSide :
        (ToolSight && !First ? ToolShoulder(Aim.Pitch) : double(ShoulderCm));
    const bool FromEye = ToolSight && !First && PriorEye==1. && ShoulderCm<0.f && ShoulderGoal>0.;
    const double SideRate = Cut || HorizontalRate<=0. || KeepSide || FromEye ? 0. : 9.;
    const auto FollowSide = [&](FreeGaze::FFollowAxis& Axis, double Side, double Step, double To)
    {
        return To+Axis.Advance(Side-To,0.,SideRate,Step,120.);
    };
    FramedShoulder = FollowSide(ShoulderFollow,PriorSide,Dt,ShoulderGoal);
    // A tiny residual velocity can outlive the visible shift indefinitely.
    const bool SideMoving = FMath::Abs(FramedShoulder-ShoulderGoal)>.0001 ||
        FMath::Abs(ShoulderFollow.Velocity)>.001;
    if (Snap)
    {
        Offset = FVector::ZeroVector;
        TravelX=TravelY={};
    }
    else if (Dt>0.f)
    {
        Offset.X = TravelX.Advance(Offset.X,Travel.X,HorizontalRate,Dt,48.);
        Offset.Y = TravelY.Advance(Offset.Y,Travel.Y,HorizontalRate,Dt,48.);
        Offset.Z = FreeGaze::Lag(Offset.Z,Travel.Z,VerticalRate,Dt,16.);
        Offset = Offset.GetClampedToMaxSize2D(48.);
    }

    // Hull velocity moves the anchor, not the walk cycle or sprint lens.
    const FVector Velocity = Aboard ? FVector::ZeroVector : Pawn->GetVelocity();
    const double Speed = Velocity.Size2D();
    const double Running = FMath::Clamp((Speed-430.)/330.,0.,1.);
    const double Ease = FreeGaze::Alpha(8.,Dt);
    const FVector Lead = Velocity.GetClampedToMaxSize2D(760.)*(LookAheadCm/760.);
    Ahead = Immediate ? FVector::ZeroVector :
        FMath::Lerp(Ahead,FVector(Lead.X,Lead.Y,0.),Ease);
    Sprint = Immediate || Modal ? 0. : FMath::Lerp(Sprint,Running,Ease);

    const FRotator Turn = (Aim-PreviousAim).GetNormalized();
    PreviousAim = Aim;
    // Let the frame open as the walker gains speed. Turn the view now,
    // with a short lateral catch-up in the swept shoulder position only.
    // The inward arc inherits its starting shoulder. It fades with the
    // body blend, without a second drag impulse from automatic centering.
    const auto PriorShoulder = ShoulderMotion;
    if (!Entering || EyeWeight>=1. || Snap)
        ShoulderMotion.Advance(Turn.Yaw,Speed,Dt,HorizontalRate,Snap || EyeWeight>=1.);
#if WITH_EDITOR
    if (bProbeFixedShoulder) ShoulderMotion={};
#endif
    const double Pullback = ShoulderMotion.Pullback(Distance);
    const double Sway = ShoulderMotion.Sway(Distance);
    // A deliberate side orbit can frame both participants without
    // taking over either player's aim or turning their character.
    FVector Companion = FVector::ZeroVector;
    double Together=0.;
    if (bHeld && !Entering && !Snap && Expression.IsValid() && HorizontalRate>0.)
    {
        const auto& State=Expression->Expression;
        const bool Greeting=State.Gesture==EExplorerGesture::Handshake ||
            State.Gesture==EExplorerGesture::HighFive || State.Gesture==EExplorerGesture::Greeting;
        if (Greeting && IsValid(State.Partner.Get()) && State.Partner!=Pawn &&
            State.Partner->GetWorld()==Pawn->GetWorld())
        {
            const FVector Separation=State.Partner->GetActorLocation()-Here;
            if (Separation.SizeSquared2D()>FMath::Square(40.) && Separation.SizeSquared()<FMath::Square(210.))
            {
                const FVector ViewForward=FRotator(0.,Aim.Yaw,0.).Vector();
                const double Alignment=FMath::Abs(FVector::DotProduct(Separation.GetSafeNormal2D(),ViewForward));
                Together=1.-FMath::SmoothStep(.25,.73,Alignment);
                Companion=.5*Separation;
            }
        }
    }
    const double PriorPair=PairWeight;
    const FVector PriorCentre=PairCentre;
    double PairDistance=205.;
    if (Together>0. || PairWeight>0.)
    {
        // Leave headroom on narrow lenses and wide screens. Never extend
        // past the player's normal follow distance.
        int32 Width=0,HeightPx=0;
        PC->GetViewportSize(Width,HeightPx);
        const double Aspect=HeightPx>0 ? double(Width)/HeightPx : 16./9.;
        const double HalfAngle=FMath::DegreesToRadians(FMath::Clamp(.5*View.FOV,30.,60.));
        PairDistance=FMath::Max(PairDistance,24.+88.*Aspect/FMath::Tan(HalfAngle));
        const double Join=Snap ? 1. : Ease;
        PairWeight+=Join*(Together-PairWeight);
        PairCentre+=Join*(Companion*Together-PairCentre);
        if (Together==0. && PairWeight<.0001) { PairWeight=0.; PairCentre=FVector::ZeroVector; }
    }
    const double FollowDistance=Distance+Pullback;
    const double BoomLength = FMath::Lerp(FollowDistance,FMath::Min(FollowDistance,PairDistance),PairWeight);
    const FVector PrimaryStart = Boom->GetComponentLocation()+Boom->TargetOffset;
    FVector Start = PrimaryStart;
    // An upward aim places the shoulder below the feet. Rotate the boom
    // toward level before closing the radius so it cannot cross the abdomen.
    // Frame the lowered torso in third person without relocating the capsule.
    // Only the view eases. Use the same pose sample for the shoulder boom,
    // the first person eye and the camera lens. Leave the optical offset alone.
    const double Lowering=Immediate ? (Pawn->bIsCrouched ? 1. : 0.) : CrouchWeight;
    const double EyeTravel=HeightChange+Defaults->BaseEyeHeight-Pawn->CrouchedEyeHeight;
    const double PivotLift=FMath::Lerp(double(PivotHeightCm),12.,PairWeight)-.62*Drop+
        CentreLoss-.68*EyeTravel*Lowering;
    const double DropRoom = PrimaryStart.Z-Here.Z+Offset.Z+PivotLift+PairCentre.Z+
        Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-45.;
    const double LimitedPitch = FreeGaze::ArmPitch(Aim.Pitch,DropRoom,BoomLength);
    const FVector Pivot = PrimaryStart + PairCentre + Offset + Ahead + FVector::UpVector*PivotLift;
    const auto ThirdAt = [&](double Body, double Pitch, double Yaw, double Side)
    {
        const FRotator Bearing(FreeGaze::PitchAtWeight(Pitch,Body),Yaw,0.);
        return Pivot+Bearing.RotateVector(ThirdSocket+FVector(-BoomLength,(1.-PairWeight)*(Side+Sway),0.));
    };
    const FVector Third = ThirdAt(EyeWeight,LimitedPitch,Aim.Yaw,FramedShoulder);
    const auto* Gear = Outfit.Get();
    const auto* Capsule = Pawn->GetCapsuleComponent();
    const double Limit = FMath::Max(0.,double(Capsule->GetScaledCapsuleRadius())-4.);
    const double Reach = FMath::Clamp(Gear ? double(Gear->EyeLead) : 0.,0.,FMath::Min(32.,Limit));
    // The neutral eye follows posture, not an animated skull. Read only
    // the local walker's already evaluated pose, in mesh space so terrain
    // and world translation don't introduce a second vertical impulse.
    const auto* Movement = Pawn->GetCharacterMovement();
    if (Snap || !Movement) EyeMotion = {};
    const double MotionWeight = 1.-OpticalWeight;
    FreeGaze::FGaitPose Pose;
    if (!Snap && Movement && (HeadMotion>0.f || RunMotion>0.f || LateralSway>0.f) &&
        EyeWeight>0. && MotionWeight>0. &&
        Speed>10. && Movement->IsMovingOnGround())
    {
        if (const auto* Body = Pawn->GetMesh())
        {
            static const FName Pelvis(TEXT("pelvis")), Left(TEXT("foot_l")), Right(TEXT("foot_r"));
            const auto& Bones = Body->GetComponentSpaceTransforms();
            const int32 P = Body->GetBoneIndex(Pelvis), L = Body->GetBoneIndex(Left), R = Body->GetBoneIndex(Right);
            if (Bones.IsValidIndex(P) && Bones.IsValidIndex(L) && Bones.IsValidIndex(R))
                Pose = {Bones[P].GetLocation().Z,Bones[L].GetLocation().Z,Bones[R].GetLocation().Z};
        }
    }
    const double HeightLag = FMath::Clamp(Offset.Z*.4,-5.,5.);
    const FVector FacingBody = Pawn->GetActorForwardVector();
    const FVector BodyRight = Pawn->GetActorRightVector();
    const FVector Across = FRotator(0.,Aim.Yaw,0.).RotateVector(FVector::RightVector);
    // Use the walking basis throughout the orbit. A shoulder turn can
    // otherwise preload a false sidestep before V or during its reversal.
    const FVector StrideRight=Orbit.Yaw!=0. ?
        FRotator(0.,TravelYaw,0.).RotateVector(FVector::RightVector) : Across;
    FreeGaze::FStepContext Context{RunMotion,LateralSway,AccelerationMotion};
    Context.Seat=Sitting;
    Context.Advancing=Travel.SizeSquared2D()>1.e-6;
    Context.InWater=Gear && Gear->bWaterContact;
    if (Gear && Gear->bHasSample)
    {
        const auto& Plant=Gear->LastFooting;
        if (Plant.bHasEnvironment) Context.Foot={Plant.ServerSeconds,Plant.WaterDepthCm,Plant.bLeft};
        else Context.Foot.Ready=true;
#if WITH_EDITOR
        if (bProbeDryStep) Context.Foot={};
#endif
    }
    if (Movement && Movement->IsMovingOnGround() && Speed>10.)
    {
        // Signed slope along actual travel, not the look direction. Reuse
        // the walkable floor instead of measuring capsule step corrections.
        const auto& Floor = Movement->CurrentFloor;
        const FVector N = Floor.HitResult.ImpactNormal;
        if (Floor.IsWalkableFloor() && N.Z>.2)
            Context.Grade=-(Velocity.X*N.X+Velocity.Y*N.Y)/(Speed*N.Z);
        Context.Strafe=FVector::DotProduct(StrideRight,Velocity)/Speed;
    }
    if (Aboard!=WasAboard) EyeMotion={};
    const double StepMotion = Snap || !Movement ? 0. :
        EyeMotion.Sample(Dt,Speed,Velocity.Z,Aboard || Movement->IsMovingOnGround(),!Aboard && Movement->IsFalling(),
                         HeadMotion,Breathing,Landing,Pose,Velocity.X,Velocity.Y,Travel.Z,Context);
    const double Bob = StepMotion-EyeMotion.Touchdown(HeightLag,Landing);
    const FVector Drift(EyeMotion.DriftX,EyeMotion.DriftY,0.);
    const double Paddle=Snap ? 0. : Ride.Stroke*LateralSway*1.6;
    const FVector WeightShift = BodyRight*(EyeMotion.Sway(LateralSway)+Paddle)+Drift+
        StrideRight*(EyeMotion.Balance*FreeGaze::FEyeMotion::Strength(LateralSway));
    const double Height = FMath::Clamp(double(Pawn->BaseEyeHeight),0.,
        FMath::Max(0.,double(Capsule->GetScaledCapsuleHalfHeight())-2.));
    const FVector Forward = FRotator(0.,Aim.Yaw,0.).Vector();
    // Only adjust the swept target. Upper and the emergency fallback below
    // still use Height, inside the physical capsule at the current instant.
    const double Sight=(Pawn->bIsCrouched || Lowering>0.) ?
        Defaults->BaseEyeHeight+CentreLoss-EyeTravel*Lowering : Height;
    const double EyeZ = Sight-Drop+HeightLag;
    const double ExploreReach = Immediate || Modal ? Reach : FreeGaze::ViewReach(Reach,Aim.Pitch,Drop/76.);
    const double Down = FMath::SmoothStep(52.,82.,-Aim.Pitch);
    double Room = 0.;
    if (Down>0. && EyeWeight>0. && OpticalWeight<1. && Drop<1. && !Modal && !Immediate)
    {
        // Read only the last evaluated collar position. No pose refresh,
        // skull rotation, pitch filtering or additional collision trace.
        static const FName Collar(TEXT("neck_01"));
        const auto* Body = Pawn->GetMesh();
        if (Body && Body->GetBoneIndex(Collar)!=INDEX_NONE)
        {
            const FVector Neck = Body->GetSocketLocation(Collar)-Here;
            Room = FreeGaze::CollarClearance(FVector::DotProduct(Neck,Forward),EyeZ+Bob-Neck.Z,ExploreReach);
        }
    }
    LeanRoom = Snap ? Room : FreeGaze::Approach(LeanRoom,Room,Room>LeanRoom ? 35. : 12.,Dt);
    // Reserve the original reach for the instrument. Compose exploration
    // only over the non-optical part of the eye path, including forecasts.
    const FVector RigEye = Here + FVector::UpVector*EyeZ + Forward*Reach;
    // Forward push-off must never leak into screen-side sway when the
    // player looks across the direction of travel, including after a stop.
    const auto StepReach = [&](const FVector& Bearing)
    {
        // The stopping impulse already carries the eye forward. Count
        // only the remaining portion of the running lean in that direction.
        const double Brake=FMath::Max(0.,FVector::DotProduct(Bearing,Drift));
        const double Drive=EyeMotion.Lean*(6.-Brake);
        return EyeMotion.Inhale*.78+FVector::DotProduct(Bearing,FacingBody)*(EyeMotion.Rock+Drive);
    };
    const double InhaleReach = StepReach(Forward)*(1.-Down);
    const FVector Personal = WeightShift + Forward*InhaleReach + FVector::UpVector*Bob +
        Forward*(ExploreReach-Reach+LeanRoom*Down);
    const FVector Eye = RigEye + Personal*MotionWeight;
    const bool Exchanging = Raised && Exchange.Weight()<1.;
    const FVector PreviousLensVector = PriorOptical>0. ? Aim.RotateVector(RenderedOptics.EyeOffset) : FVector::ZeroVector;
    // Only a new token with different optics needs an exchange. Live zoom
    // and focus updates on the incumbent instrument remain immediate.
    const double ExchangeSeconds = FMath::Min(.12,double(SwitchSeconds));
    if (Raised)
    {
        const double T = Exchange.Advance(true,Dt,ExchangeSeconds,Snap);
        RenderedOptics = FGazeLensSample::Mix(PriorLens,FGazeLensSample::From(Optics),T);
    }
    // Pass to the chosen side of the head, so the face leaves through
    // the edge of the frame before the owner-only clothing takes over.
    const FVector LensVector = OpticalWeight>0. ? Aim.RotateVector(RenderedOptics.EyeOffset) : FVector::ZeroVector;
    struct FPosture { double Drop, Pair; FVector Centre; };
    const auto PathAt = [&](double Body, double Lens, const FVector& LensArm, double Side,
                            const FRotator* Direction=nullptr, const FreeGaze::FShoulderMotion* FramingState=nullptr,
                            const FPosture* Posture=nullptr)
    {
        FVector ArmPose = Third, EyePose = RigEye, Shift = Personal, Right = Across, Glass = LensArm;
        if (Direction)
        {
            // A rotating boom describes an arc even with zero pawn motion.
            // Evaluate its old and predicted bearings before extrapolating
            // the remaining translation. Keep this frame's posture and lag.
            const FRotator Level(0.,Direction->Yaw,0.);
            const FVector Facing = Level.Vector();
            Right = Level.RotateVector(FVector::RightVector);
            const double Lower=Posture ? Posture->Drop : Drop;
            if (FramingState || Posture)
            {
                const auto& Shoulder=FramingState ? *FramingState : ShoulderMotion;
                const double FullLength=Distance+Shoulder.Pullback(Distance);
                const double Pair=Posture ? Posture->Pair : PairWeight;
                FVector Correction=FVector::ZeroVector;
                if (Posture)
                {
                    Correction=Posture->Centre-PairCentre;
                    Correction.Z+=(12.-PivotHeightCm)*(Pair-PairWeight)-.62*(Lower-Drop);
                    EyePose.Z+=Drop-Lower;
                }
                const double ArmLength=FMath::Lerp(FullLength,FMath::Min(FullLength,PairDistance),Pair);
                const double Angle = FreeGaze::ArmPitch(Direction->Pitch,DropRoom+Correction.Z,ArmLength);
                const FRotator Bearing(FreeGaze::PitchAtWeight(Angle,Body),Direction->Yaw,0.);
                ArmPose = Pivot+Correction+Bearing.RotateVector(ThirdSocket+FVector(-ArmLength,
                    (1.-Pair)*(Side+Shoulder.Sway(Distance)),0.));
            }
            else ArmPose = ThirdAt(Body,FreeGaze::ArmPitch(Direction->Pitch,DropRoom,BoomLength),Direction->Yaw,Side);
            EyePose += (Facing-Forward)*Reach;
            if (Body!=Lens)
            {
                const double Extension = FreeGaze::ViewReach(Reach,Direction->Pitch,Lower/76.);
                const double Tilt = FMath::SmoothStep(52.,82.,-Direction->Pitch);
                Shift = WeightShift + FVector::UpVector*Bob + Facing*(Extension-Reach+LeanRoom*Tilt+StepReach(Facing)*(1.-Tilt));
            }
            if (Lens>0.) Glass = Direction->RotateVector(Aim.UnrotateVector(LensArm));
        }
        else if (Side!=FramedShoulder || (Aim.Pitch>0. && Body!=EyeWeight))
            ArmPose = ThirdAt(Body,LimitedPitch,Aim.Yaw,Side);
        return FMath::Lerp(ArmPose,EyePose,Body) + Shift*(Body-Lens) +
            Right*FreeGaze::ShoulderArc(Body,Side) + Glass*Lens +
            FVector::UpVector*(72.*Body*(1.-Body));
    };
    const FVector Target = PathAt(EyeWeight,OpticalWeight,LensVector,FramedShoulder);
    // The existing arm provides the stock fallback. Its straight-back result
    // cannot certify the offset shoulder, raised eye or a free-look ray.
    FHitResult Hit;
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(FreeGaze_Sweep);
        CSV_SCOPED_TIMING_STAT_GLOBAL(GazeSweep);
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(FreeGaze),false,Pawn);
        const auto Probe = FCollisionShape::MakeSphere(FMath::Clamp(Boom->ProbeSize,12.f,24.f));
        auto Sweep = [&](FVector From)
        {
            CSV_CUSTOM_STAT_GLOBAL(GazeSweeps,1,ECsvCustomStatOp::Accumulate);
            Start = From;
            Hit = FHitResult();
            Pawn->GetWorld()->SweepSingleByChannel(Hit,From,Target,FQuat::Identity,Boom->ProbeChannel,Probe,Query);
        };
        Sweep(Start);
        // A displaced boom can start inside a low ceiling or camera blocker.
        // Do not repeat the same centre ray. A penetrating trace's zero
        // distance is not a valid camera centre.
        if (Hit.bStartPenetrating && !Start.Equals(Here,.01)) Sweep(Here);
        const FVector Upper = Here+FVector::UpVector*(Height*.75);
        if (Hit.bStartPenetrating && !Start.Equals(Upper,.01)) Sweep(Upper);
        if (Hit.bStartPenetrating)
        {
            // The engine's minimum separation is only a candidate. Limit
            // it to the walker and re-sweep in case a second face blocks it.
            const double Depth = Hit.PenetrationDepth;
            const double Cap = Capsule->GetScaledCapsuleHalfHeight()-Probe.GetSphereRadius()-1.;
            const FVector Escaped = Start+Hit.Normal*(Depth+1.);
            if (Depth>0. && Depth<Limit && Hit.Normal.IsNormalized() &&
                !Escaped.ContainsNaN() && FMath::Abs(Escaped.Z-Here.Z)<=Cap)
                Sweep(Escaped);
            else if (Cap>Height*.75+.01)
                Sweep(Here+FVector::UpVector*Cap);
        }
        if (Hit.bStartPenetrating)
        {
            // The normal anchors are enclosed. Reuse a safe recent view
            // only on this walker, never across a cut or a fresh possession.
            auto Clear = [&](const FVector& Centre)
            {
                CSV_CUSTOM_STAT_GLOBAL(GazeOverlaps,1,ECsvCustomStatOp::Accumulate);
                return !Centre.ContainsNaN() && !Pawn->GetWorld()->OverlapBlockingTestByChannel(
                    Centre,FQuat::Identity,Boom->ProbeChannel,Probe,Query);
            };
            if (!Clear(View.Location))
            {
                if (!bReset && !CameraOwner->bGameCameraCutThisFrame &&
                    Last.Frame!=0 && Last.Frame+1==GFrameCounter &&
                    Travel.SizeSquared()<FMath::Square(45.) && Clear(Last.Location))
                    View.Location = Last.Location;
                else
                {
                    // No safe arm or recent sample. Keep the local eye within the
                    // pawn instead of carrying a stale view through a solid volume.
                    View.Location = Here+FVector::UpVector*(Height-Drop);
                    if (!Clear(View.Location))
                    {
                        CSV_CUSTOM_STAT_GLOBAL(GazeEnclosed,1,ECsvCustomStatOp::Accumulate);
                        // No clear camera centre. Suppress a view through the
                        // blocker only on this player's frame. The HUD remains.
                        View.PostProcessSettings.bOverride_SceneColorTint = true;
                        View.PostProcessSettings.SceneColorTint = FLinearColor::Black;
                        View.PostProcessBlendWeight = 1.f;
                    }
                }
            }
            ClearSightline();
            Cancel();
            bReset = true;
            const double Z = FMath::Clamp(View.Location.Z-Here.Z,-Height,Height+12.);
            Present((View.Location-Here-FVector::UpVector*Z).SizeSquared()<FMath::Square(67.));
            View.PerspectiveNearClipPlane = FMath::Min(4.f,View.GetFinalPerspectiveNearClipPlane());
            // Never refresh an emergency sample's age. Revalidate next tick.
            Last = {};
            return false;
        }
    }
    // Keep the existing profile and inspection multiplier. The field
    // viewfinder owns its own zoom and compensation while the menu is open.
    const double UserFov = Profile && Profile->Options.FieldOfView ? Profile->Options.FieldOfView : 90.;
    const double Normal = Submitted ? BaseFov : 90.;
    const double Framing = Normal*UserFov/90.;
    const double EyeScale = !Modal && EyeFov>=65.f && EyeFov<=110.f ? EyeFov/Framing : 1.;
    const auto LensAt = [&](double BaseView, double Run, double Body, double Lens, float LensFov)
    {
        const double Multiplier = FMath::Lerp(1.+Run*SprintDegrees/Framing,EyeScale,Body);
        return float(FMath::Lerp(FMath::Clamp(BaseView*Multiplier,5.,120.),double(LensFov),Lens));
    };
    const double BaseView = View.FOV;
    View.FOV = LensAt(BaseView,Sprint,EyeWeight,OpticalWeight,RenderedOptics.HorizontalFov);
    if (OpticalWeight>0.)
    {
        // Only the numeric lens values carry through the return. Ownership
        // and capture readiness end immediately, even on component teardown.
        View.AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
        const auto& Grade = RenderedOptics;
        // A missing field blends out to the live scene. Fields sharing a
        // weight use one layer, as on the normal photographic path.
        TArray<float,TInlineAllocator<5>> Amounts;
        for (float Amount : {Grade.SensorMm.Influence,Grade.Kelvin.Influence,Grade.FocusCm.Influence,
                             Grade.FStop.Influence,Grade.ExposureEV.Influence})
            if (Amount>0.f) Amounts.AddUnique(Amount);
        auto ApplyLens = [&](FPostProcessSettings& Post, float Amount)
        {
            if (Grade.SensorMm.Influence==Amount) { Post.bOverride_DepthOfFieldSensorWidth=true; Post.DepthOfFieldSensorWidth=Grade.SensorMm.Value; }
            if (Grade.Kelvin.Influence==Amount) { Post.bOverride_WhiteTemp=true; Post.WhiteTemp=Grade.Kelvin.Value; }
            if (Grade.FocusCm.Influence==Amount) { Post.bOverride_DepthOfFieldFocalDistance=true; Post.DepthOfFieldFocalDistance=Grade.FocusCm.Value; }
            if (Grade.FStop.Influence==Amount)
            {
                Post.bOverride_DepthOfFieldMinFstop = true;
                Post.DepthOfFieldMinFstop = 1.8f;
                Post.bOverride_DepthOfFieldFstop = true;
                Post.DepthOfFieldFstop = Grade.FStop.Value;
            }
            if (Grade.ExposureEV.Influence==Amount)
            {
                // Read today's local daylight compensation, not the one
                // when the camera was raised. Never write back to Wayfinder.
                Post.bOverride_AutoExposureBias = true;
                Post.AutoExposureBias = View.PostProcessSettings.AutoExposureBias+Grade.ExposureEV.Value;
            }
        };
        for (float Amount : Amounts)
        {
            if (OpticalWeight==1. && Amount==1.f)
            {
                ApplyLens(View.PostProcessSettings,Amount);
                View.PostProcessBlendWeight = 1.f;
            }
            else
            {
                FPostProcessSettings GradeLayer;
                ApplyLens(GradeLayer,Amount);
                CameraOwner->AddCachedPPBlend(GradeLayer,float(OpticalWeight)*Amount,VTBlendOrder_Override);
            }
        }
    }

    const FVector Ray = Target-Start;
    const double Wanted = Ray.Size();
    const double Safe = Hit.bBlockingHit ? FMath::Max(0.,double(Hit.Distance)-1.) : Wanted;
    // A near-eye sweep restarted above a blocker has a different origin.
    // Its short ray length cannot safely describe an arm from the waist.
    const bool Relocated = !Start.Equals(PrimaryStart,.01);
    const bool NewEyeOrigin = EyeWeight>=.99 && Relocated!=bRelocated;
    bRelocated = Relocated;
    const double Length = Clearance.Solve(Wanted,Safe,Dt,RecoveryRate,Snap || NewEyeOrigin);
    if (Hit.bBlockingHit) bHorizontalFace = FMath::Abs(Hit.Normal.Z)>.85;
    else if (!Clearance.Limited) bHorizontalFace = false;
    View.Location = Start+Ray.GetSafeNormal()*Length;
    // Anchor the line of sight in the body too. Pure translation is
    // almost invisible against distant terrain. Keep roll and yaw exact.
    // The viewfinder, equipment lens and steep downward view stay steady.
    const double Level = 1.-FMath::SmoothStep(40.,72.,FMath::Abs(Aim.Pitch));
    // Reduce the angular displacement as the inspection lens magnifies it.
    const double Inspection = Submitted ? FMath::Clamp(Inspect/BaseFov,0.,1.) : 1.;
    const double Nod = EyeMotion.Nod(FVector::DotProduct(Forward,Drift))*
        PitchMotion*Level*Inspection*Inspection*(EyeWeight-OpticalWeight);
    View.Rotation = Aim;
    View.Rotation.Pitch += Nod;
    if (Ride.Weight>0. && !Snap)
    {
        const auto Tilt=Ride.Tilt(Forward.X,Forward.Y,
            PitchMotion*Level*Inspection*Inspection*(1.-OpticalWeight)*(.5+.5*EyeWeight));
        View.Rotation.Pitch+=Tilt.Pitch;
        View.Rotation.Roll+=Tilt.Roll;
    }

    // Distance to the torso/head axis, not arm length. The eye itself is
    // taller than a 60 cm arm. A wider exit threshold avoids repeated swaps.
    auto TorsoGap = [&]()
    {
        const double Z = FMath::Clamp(View.Location.Z-Here.Z,-Height,Height+12.);
        return (View.Location-Here-FVector::UpVector*Z).Size();
    };
    // A boom starting at capsule centre hits a flush wall at back height.
    // Lift onto the eye path as it compresses, without bypassing the corner.
    const double Lost = Wanted-Length;
    if (Lost>.01 && (EyeWeight<1. || OpticalWeight<1.) && TorsoGap()<92.)
    {
        const double Lift = (1.-FMath::SmoothStep(32.,92.,TorsoGap()))*FMath::SmoothStep(0.,20.,Lost);
        const FVector Rear = FMath::Lerp(View.Location,Eye,Lift);
        // At full eye weight the diagonal sweep may compress a forward
        // lean against a wall. Retain its safe XY and try the original
        // height. A ceiling or overhang can still veto the entire lift.
        // For a floor or low roof keep the safe height and recover forward
        // reach instead, so the fitted collar does not move into the eye.
        // Hold that axis during hysteresis. The new sweep still has veto.
        const FVector Upright = bHorizontalFace ? FVector(Target.X,Target.Y,View.Location.Z)
            : FVector(View.Location.X,View.Location.Y,Target.Z);
        const FVector Close = FMath::Lerp(Rear,Upright,FreeGaze::EyeHeightWeight(EyeWeight,OpticalWeight));
        CSV_SCOPED_TIMING_STAT_GLOBAL(GazeSweep);
        CSV_CUSTOM_STAT_GLOBAL(GazeSweeps,1,ECsvCustomStatOp::Accumulate);
        FHitResult Block;
        const auto Probe = FCollisionShape::MakeSphere(FMath::Clamp(Boom->ProbeSize,12.f,24.f));
        Pawn->GetWorld()->SweepSingleByChannel(Block,Start,Close,FQuat::Identity,Boom->ProbeChannel,Probe,
            FCollisionQueryParams(SCENE_QUERY_STAT(FreeGaze),false,Pawn));
        if (!Block.bBlockingHit) View.Location = Close;
    }
    const double Gap = TorsoGap();
    Present(EyeWeight>=.99 || Gap<(bNearBody ? 67. : 54.));
    // Leave the global near clip untouched. Constrain the close camera
    // locally so that the near corners stay inside the swept 12 cm probe
    // for a landscape viewport up to 120 degrees horizontal FOV.
    const double NearGoal = Hit.bBlockingHit || Clearance.Limited ? 1. :
        FMath::Max(EyeWeight,1.-FMath::SmoothStep(60.,125.,Gap));
    NearBlend = Snap || NearGoal>=NearBlend ? NearGoal :
        FMath::Lerp(NearBlend,NearGoal,FreeGaze::Alpha(16.,Dt));
    if (NearBlend>.0001)
    {
        const float Original = View.GetFinalPerspectiveNearClipPlane();
        const float Close = FMath::Min(Original,4.f);
        View.PerspectiveNearClipPlane = FMath::Lerp(Original,Close,float(NearBlend));
    }

    // Use the actual swept view. Full first person and photographic
    // overrides must never see a clearing intended for a shoulder view.
    if (auto* Publisher=SightOwner.Get())
    {
        const double Amount = Modal || Raised || OpticalWeight>0. || bNearBody ? 0. :
            (1.-FMath::SmoothStep(.0,.65,EyeWeight))*FMath::SmoothStep(72.,125.,Gap);
        Publisher->Sightline.Update(*PC,View.Location,Here+FVector::UpVector*(48.-Drop),Amount);
    }

    const FGazeView Before = Last;
    Last = {View.Location, View.Rotation, View.FOV, GFrameCounter, Length < Wanted-.01};
    // Cache the player's aim, before breathing, footfall, landing and
    // support tilt. Feeding rendered motion back into a pose would make
    // the camera follow its own movement. Exclude the recenter animation.
    bHasObservation=bHeld && !Modal && !Raised && OpticalWeight==0. &&
        (EyeWeight==0. || EyeWeight==1.) && PairWeight==0. && !Orbit.IsNearlyZero();
    if (bHasObservation) Observation=Aim;
    bReady = Raised && Orbit.IsZero() && !Last.bObstructed && OpticalWeight==1. && EyeWeight==1. && Exchange.Weight()==1.;
    Intent = {};
    Intent.Current = Intent.Predicted = Last;
    Intent.Destination = First || Raised ? RigEye+(Raised ? Aim.RotateVector(Optics.EyeOffset) : Personal) :
        (SideMoving || (Aim.Pitch>0. && EyeWeight>0.) ?
            ThirdAt(0.,LimitedPitch,Aim.Yaw,ShoulderGoal) : Third);
    Intent.EyeWeight = float(EyeWeight);
    Intent.bEquipment = Raised;
    Intent.bTowardEye = First || Raised;
    if (Raised) Intent.OutputPixels = Optics.OutputPixels;
    Intent.bCut = bReset || Aboard!=WasAboard || Dt<=0.f || FMath::Abs(Turn.Yaw)>60. || FMath::Abs(Turn.Pitch)>45. ||
        CameraOwner->bGameCameraCutThisFrame || (View.Location-Before.Location).Size()>180.;
    if (!Intent.bCut)
    {
        constexpr double Horizon = .10;
        const FVector2D Rate = FVector2D(Turn.Yaw,Turn.Pitch)/double(Dt);
        Intent.OrbitDegreesPerSecond = Rate.GetClampedToMaxSize(360.);
        Intent.Predicted.Rotation.Yaw += Intent.OrbitDegreesPerSecond.X*Horizon;
        Intent.Predicted.Rotation.Pitch = FMath::Clamp(View.Rotation.Pitch+Intent.OrbitDegreesPerSecond.Y*Horizon,-89.9,89.9);
        // Preview the same bounded V and optical curves without advancing
        // either one. Do not extrapolate an obstruction correction through a wall.
        auto FutureEye = Blend;
        auto FutureOptics = Raise;
        FRotator PreviewOrbit = Orbit;
        const double EyeHorizon=AdvanceLook(PreviewOrbit,FutureEye,Horizon);
        const double NextEye = FutureEye.Advance(Entering,EyeHorizon,SwitchSeconds,Snap);
        const double NextOptical = FreeGaze::AlignedOptics(FutureOptics,FutureEye,Raised,Horizon,
            SwitchSeconds,Snap,EyeWeight,PreviewOrbit.Yaw,PreviewOrbit.Pitch);
        if (HoldEye)
        {
            Intent.Predicted.Rotation.Pitch=View.Rotation.Pitch-Aim.Pitch+
                FreeGaze::HeldPitch(Aim.Pitch,Intent.OrbitDegreesPerSecond.Y*Horizon);
            // Do not extend the automatic part of a wide return past the
            // supported angle. The current, predicted and fitted views all
            // use the same held direction once the eye limit is reached.
            const double Correction=Orbit.Yaw-PreviousOrbit.Yaw;
            const double Manual=Correction==0. ? Intent.OrbitDegreesPerSecond.X :
                (Turn.Yaw-Correction)/double(Dt);
            const double Future=FreeGaze::HeldEntryYaw(PreviewOrbit.Yaw,Manual*Horizon);
            const double Change=FMath::Clamp(Future-Orbit.Yaw,-360.*Horizon,360.*Horizon);
            Intent.Predicted.Rotation.Yaw=FRotator::NormalizeAxis(Aim.Yaw+Change);
        }
        if (Aligning)
        {
            // Separate the finite turn from continuing look input. Otherwise
            // the last few degrees of braking predict a turn past the subject.
            const FRotator Input = (Turn-(Orbit-PreviousOrbit)).GetNormalized();
            const FVector2D AutoTurn(PreviewOrbit.Yaw-Orbit.Yaw,PreviewOrbit.Pitch-Orbit.Pitch);
            const FVector2D Change = (FVector2D(Input.Yaw,Input.Pitch)*(Horizon/Dt)+AutoTurn)
                .GetClampedToMaxSize(360.*Horizon);
            Intent.Predicted.Rotation.Yaw = Aim.Yaw+Change.X;
            Intent.Predicted.Rotation.Pitch = FMath::Clamp(View.Rotation.Pitch+Change.Y,-89.9,89.9);
        }
        // Remove this tick's filtered response from the apparent velocity.
        // Only advance a copy, and only while a seat or pair is contributing.
        auto NextRide=Ride;
        if (Ride.Weight>0.)
        {
            NextRide.Advance(Linked ? SeatInput : FreeGaze::FSeatSample{},Horizon,Snap,HorizonStabilization);
            const FVector NextFacing=FRotator(0.,Intent.Predicted.Rotation.Yaw,0.).Vector();
            const auto Tilt=NextRide.Tilt(NextFacing.X,NextFacing.Y,
                PitchMotion*Level*Inspection*Inspection*(1.-NextOptical)*(.5+.5*NextEye));
            Intent.Predicted.Rotation.Roll=Tilt.Roll;
            Intent.Predicted.Rotation.Pitch+=Tilt.Pitch-(View.Rotation.Pitch-Aim.Pitch-Nod);
        }
        FVector FutureLensVector = LensVector;
        float FutureFov = RenderedOptics.HorizontalFov;
        if (Exchanging)
        {
            auto Forecast = Exchange;
            const double T = Forecast.Advance(true,Horizon,ExchangeSeconds,Snap);
            FutureLensVector = Aim.RotateVector(FMath::Lerp(PriorLens.EyeOffset,Optics.EyeOffset,T));
            FutureFov = FMath::Lerp(PriorLens.HorizontalFov,Optics.HorizontalFov,float(T));
        }
        if (!Last.bObstructed && !Before.bObstructed)
        {
            const FVector Step = Last.Location-Before.Location;
            // An offset-only live update moves the lens once. It does
            // not imply sustained travel by the observer.
            // The shoulder follows immediately on the outward path. Use
            // the same arc in the preview, including a mid-switch release.
            const bool Tracking = !Entering;
            auto PreviewShoulder = ShoulderMotion;
            if (Tracking)
            {
                const double TurnAhead=FRotator::NormalizeAxis(Intent.Predicted.Rotation.Yaw-Aim.Yaw);
                PreviewShoulder.Advance(TurnAhead,Speed,Horizon,HorizontalRate,Snap);
#if WITH_EDITOR
                if (bProbeFixedShoulder) PreviewShoulder={};
#endif
            }
            const bool MovingPosture=PairWeight>0. || PriorPair>0. || PriorSeatDrop!=Ride.Drop;
            const FPosture OldPose{FMath::Max(76.*Rest,PriorSeatDrop),PriorPair,PriorCentre};
            FPosture NextPose{FMath::Max(76.*Rest,NextRide.Drop),PairWeight,PairCentre};
            if (PairWeight>0. || Together>0.)
            {
                const double Response=FreeGaze::Alpha(8.,Horizon);
                NextPose.Pair+=Response*(Together-PairWeight);
                NextPose.Centre+=Response*(Companion*Together-PairCentre);
            }
            // Subtract this frame's actual lateral travel before predicting
            // the remaining shift. A copied spring cannot advance the live rig.
            auto PreviewFollow = ShoulderFollow;
            double NextSide = FramedShoulder;
            const double NextPitch = Intent.Predicted.Rotation.Pitch;
            if (ToolSight && !First && NextPitch!=Aim.Pitch && ToolShoulder(NextPitch)!=ShoulderGoal)
            {
                // The forecast may cross the pitch ramp before the live
                // spring moves. Sample each half interval at its midpoint.
                if (SideRate==0.) NextSide=ToolShoulder(NextPitch);
                else
                {
                    NextSide=FollowSide(PreviewFollow,NextSide,.5*Horizon,ToolShoulder(FMath::Lerp(Aim.Pitch,NextPitch,.25)));
                    NextSide=FollowSide(PreviewFollow,NextSide,.5*Horizon,ToolShoulder(FMath::Lerp(Aim.Pitch,NextPitch,.75)));
                }
            }
            else if (SideMoving) NextSide=FollowSide(PreviewFollow,NextSide,Horizon,ShoulderGoal);
            const bool Turning=Tracking || Aligning || HoldEye || MovingPosture;
            const bool Changing = Turning || Exchanging || PreviousLensVector!=LensVector ||
                PriorSide!=FramedShoulder || NextSide!=FramedShoulder ||
                PriorEye!=EyeWeight || PriorOptical!=OpticalWeight ||
                NextEye!=EyeWeight || NextOptical!=OpticalWeight;
            const FVector Shift = Changing ? FreeGaze::ForecastShift(Step,
                PathAt(PriorEye,PriorOptical,PreviousLensVector,PriorSide,Turning ? &Before.Rotation : nullptr,
                    Tracking ? &PriorShoulder : nullptr,MovingPosture ? &OldPose : nullptr),
                Target,PathAt(NextEye,NextOptical,FutureLensVector,NextSide,Turning ? &Intent.Predicted.Rotation : nullptr,
                    Tracking ? &PreviewShoulder : nullptr,MovingPosture ? &NextPose : nullptr),
                Horizon/Dt) : Step*(Horizon/Dt);
            Intent.Predicted.Location += Shift.GetClampedToMaxSize(180.);
        }
        // Only Core supplies the authoritative inspection goal. Without
        // its submission hold the upstream lens at the current reading.
        const double PreviewInspect = FreeGaze::Approach(Inspect,InspectTarget,11.,Horizon);
        const double PreviewView = Submitted ? FMath::Clamp(IncomingFov*PreviewInspect/BaseFov,20.,120.) : BaseView;
        const double PreviewRun = Immediate || Modal ? 0. : FreeGaze::Approach(Sprint,Running,8.,Horizon);
        Intent.Predicted.HorizontalFov = LensAt(PreviewView,PreviewRun,NextEye,NextOptical,FutureFov);
    }
    if (PriorOptical>0. && OpticalWeight==0.) RenderedOptics = {};
    bProjectionDirty = false;
    bReset = false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Only the registered offscreen review may rotate the final POV. Keep the
    // resolved eye and ordinary intention above, including all sweep results.
    if (const auto* ReviewPC=Cast<AHorizonController>(PC);
        ReviewPC && ReviewPC->CanopyReviewFrame==GFrameCounter && ReviewPC->CanopyReviewLand.IsValid() &&
        First && !Modal && !Raised && EyeWeight==1. && !FParse::Param(FCommandLine::Get(),TEXT("CanopySight")))
        View.Rotation=FRotator(90.,View.Rotation.Yaw,0.);
#endif
    return false;
}

bool UFreeGazeCamera::ReadHeldObservation(const ACharacter& OwnerPawn, FRotator& WorldAim) const
{
    WorldAim=FRotator::ZeroRotator;
    // Character evaluation may precede this frame's camera update. Accept
    // at most the most recent committed frame, only while still held.
    if (!IsInGameThread() || !bHasObservation || !bHeld || bReset || bProjectionDirty ||
        Intent.bCut || GFrameCounter-Last.Frame>1 || Instrument.IsValid() ||
        Walker.Get()!=&OwnerPawn || ActiveWalker()!=&OwnerPawn) return false;
    const auto* LocalController=CameraOwner->GetOwningPlayerController();
    if (!LocalController->IsInputKeyDown(EKeys::LeftAlt)) return false;
    WorldAim=Observation;
    return true;
}

bool UFreeGazeCamera::ReadIntent(FGazeIntent& Out, FSceneViewProjectionData& Projection) const
{
    // On demand only, after the camera cache has been committed. Per-view
    // output resolution is independent of any requested capture dimensions.
    Out = {};
    Projection = {};
    if (bReset || bProjectionDirty || !Walker.IsValid() || Walker.Get()!=ActiveWalker() || Last.Frame!=GFrameCounter)
        return false;
    // The instrument may have been removed after ModifyCamera committed
    // this view. Do not advertise its optics or predicted frustum again.
    if (Intent.bEquipment && (!Instrument.IsValid() || !Instrument->IsRegistered() ||
        Instrument->GetOwner()!=Walker.Get())) return false;
    const auto& Cached = CameraOwner->GetCameraCacheView();
    if (!Cached.Rotation.Equals(Last.Rotation,.01) ||
        !FMath::IsNearlyEqual(Cached.FOV,Last.HorizontalFov,.01f)) return false;
    auto* Local = CameraOwner->GetOwningPlayerController()->GetLocalPlayer();
    FSceneViewProjectionData Actual;
    if (!Local || !Local->ViewportClient || !Local->ViewportClient->Viewport ||
        !Local->GetProjectionData(Local->ViewportClient->Viewport,Actual) ||
        !Actual.IsValidViewRectangle() || !Actual.ViewOrigin.Equals(Last.Location,.1)) return false;
    Projection = Actual;
    Out = Intent;
    return true;
}

bool UFreeGazeCamera::ReadFrusta(FGazeIntent& Out, FreeGaze::FViewPair& Views) const
{
    Out = {};
    Views = {};
    FSceneViewProjectionData Actual;
    FGazeIntent Sample;
    if (!ReadIntent(Sample,Actual) || !Actual.IsPerspectiveProjection()) return false;

    const auto Fill = [](FreeGaze::FCameraFrustum& To, const FSceneViewProjectionData& From)
    {
        const FVector P = From.ViewOrigin;
        const FMatrix VP = From.ComputeViewProjectionMatrix();
        return To.Set(VP.M,{P.X,P.Y,P.Z});
    };
    FreeGaze::FViewPair Pair;
    if (!Fill(Pair.Current,Actual)) return false;
    Pair.Frame = Sample.Current.Frame;
    Pair.Cut = Sample.bCut;
    if (Pair.Cut)
    {
        Sample.Predicted = Sample.Current;
        Pair.Predicted = Pair.Current;
    }
    else
    {
        FSceneViewProjectionData Future = Actual;
        Future.ViewOrigin = Sample.Predicted.Location;
        Future.ViewRotationMatrix = FInverseRotationMatrix(Sample.Predicted.Rotation)*
            FRotationMatrix(Sample.Current.Rotation)*Actual.ViewRotationMatrix;
        const double Scale = FreeGaze::ZoomScale(Sample.Current.HorizontalFov,Sample.Predicted.HorizontalFov);
        if (!(Scale>0.)) return false;
        Future.ProjectionMatrix.M[0][0] *= Scale;
        Future.ProjectionMatrix.M[1][1] *= Scale;
        if (!Fill(Pair.Predicted,Future)) return false;
    }
    Out = Sample;
    Views = Pair;
    return true;
}
