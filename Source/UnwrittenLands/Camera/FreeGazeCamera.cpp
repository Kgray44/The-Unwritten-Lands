#include "FreeGazeCamera.h"
#include "../Horizon.h"
#include "../Character/ExplorerGear.h"
#include "../Character/ExplorerWardrobe.h"
#include "Components/SkeletalMeshComponent.h"
#include "../UI/WayfinderHUD.h"
#include "../UI/WayfinderPreferences.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/SpringArmComponent.h"

bool UFreeGazeLocal::ShouldCreateSubsystem(UObject* Outer) const
{
    return Super::ShouldCreateSubsystem(Outer) && FParse::Param(FCommandLine::Get(), TEXT("FreeGaze")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("Embodiment"));
}

void UFreeGazeLocal::PlayerControllerChanged(APlayerController* PC)
{
    if (Manager.IsValid())
    {
        if (auto* Old = Cast<UFreeGazeCamera>(Manager->FindCameraModifierByClass(UFreeGazeCamera::StaticClass())))
        {
            Old->Discontinuity();
            Manager->RemoveCameraModifier(Old);
        }
        Manager.Reset();
    }
    if (Cast<AHorizonController>(PC) && PC->PlayerCameraManager && PC->GetLocalPlayer()==GetLocalPlayer())
    {
        Manager = PC->PlayerCameraManager;
        Manager->AddNewCameraModifier(UFreeGazeCamera::StaticClass());
    }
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
    return IsValid(PC) && PC->IsLocalController() && PC->PlayerCameraManager ?
        Cast<UFreeGazeCamera>(PC->PlayerCameraManager->FindCameraModifierByClass(StaticClass())) : nullptr;
}

ACharacter* UFreeGazeCamera::ActiveWalker() const
{
    auto* PC = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
    if (!IsValid(PC) || !PC->IsLocalController() || !PC->GetLocalPlayer() ||
        PC->GetViewTarget()!=PC->GetPawn()) return nullptr;
    const auto* HUD = Cast<AWayfinderHUD>(PC->GetHUD());
    return HUD && HUD->IsFieldMenuOpen() ? nullptr : PC->GetCharacter();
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

bool UFreeGazeCamera::Matches(UActorComponent* Owner, FGazeToken Token) const
{
    return Token.Camera.Get()==this && Token.Generation==Generation && IsValid(Owner) &&
        Owner==Instrument.Get() && Owner->IsRegistered() && Walker.IsValid() &&
        Owner->GetOwner()==Walker.Get() && Walker.Get()==ActiveWalker();
}

EGazePhase UFreeGazeCamera::Request(UActorComponent* Owner, const FGazeRequest& Spec, FGazeToken& Out)
{
    if (!IsValid(Owner) || !Owner->IsRegistered() || Instrument.IsValid() || !Spec.Valid() ||
        !Walker.IsValid() || Walker.Get()!=ActiveWalker() || Owner->GetOwner()!=Walker.Get())
        return EGazePhase::Rejected;
    Instrument = Owner;
    Out = {this, ++Generation};
    Optics = Spec;
    bReady = false;
    return EGazePhase::Accepted;
}

bool UFreeGazeCamera::Update(UActorComponent* Owner, FGazeToken Token, const FGazeRequest& Spec)
{
    if (!Spec.Valid() || !Matches(Owner, Token)) return false;
    Optics = Spec;
    bReady = false;
    return true;
}

EGazePhase UFreeGazeCamera::Observe(UActorComponent* Owner, FGazeToken Token, FGazeView& Out) const
{
    if (!Matches(Owner, Token)) return EGazePhase::Rejected;
    Out = Last;
    return bReady && Last.Frame+1>=GFrameCounter ? EGazePhase::Ready : EGazePhase::Accepted;
}

bool UFreeGazeCamera::Release(UActorComponent* Owner, FGazeToken Token)
{
    if (!Matches(Owner, Token)) return false;
    Cancel();
    return true;
}

void UFreeGazeCamera::Cancel()
{
    Instrument.Reset();
    Optics = {};
    bReady = false;
}

void UFreeGazeCamera::Discontinuity()
{
    if (bPresentation) Present(Arm.IsValid() && Arm->TargetArmLength<=.01f);
    bPresentation = false;
    Cancel();
    Walker.Reset();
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
    const bool bStockNear = Arm.IsValid() && Arm->TargetArmLength<=.01f;
    bPresentation = bStockNear!=bNear;
    if (Pawn->GetMesh()->bOwnerNoSee==bNear) return;
    Pawn->GetMesh()->SetOwnerNoSee(bNear);
    auto* Gear = Pawn->FindComponentByClass<UExplorerGear>();
    const bool bLocalBody = Gear && Gear->ShowNearBody(bNear);
    if (auto* Dress = Pawn->FindComponentByClass<UExplorerWardrobe>())
        Dress->View(bNear,bLocalBody);
}

bool UFreeGazeCamera::ProcessViewRotation(AActor* Target, float, FRotator& Rotation, FRotator& Delta)
{
    bHeld = false;
    auto* Pawn = ActiveWalker();
    if (!Pawn || Target!=Pawn || Pawn!=Walker.Get() || !Arm.IsValid() ||
        Arm->TargetArmLength<=0.f || Instrument.IsValid()) return false;
    auto* PC = CameraOwner->GetOwningPlayerController();
    if (!PC->IsInputKeyDown(EKeys::LeftAlt)) return false;

    // The device-specific delta already went through Enhanced Input and
    // Wayfinder. Only divert look while held, leaving the travel basis intact.
    bHeld = true;
    Orbit.Yaw = FRotator::NormalizeAxis(Orbit.Yaw+Delta.Yaw);
    const double Pitch = FRotator::NormalizeAxis(Rotation.Pitch);
    Orbit.Pitch = FMath::Clamp(Pitch+Orbit.Pitch+Delta.Pitch,-84.,75.)-Pitch;
    Delta.Yaw = Delta.Pitch = 0.;
    return false;
}

bool UFreeGazeCamera::ModifyCamera(float Dt, FMinimalViewInfo& View)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(FreeGaze_Resolve);
    auto* Pawn = ActiveWalker();
    if (!IsValid(Pawn) || !FMath::IsFinite(Dt) || Dt<0.f)
    {
        Discontinuity();
        return false;
    }
    const FVector Here = Pawn->GetActorLocation();
    if (Walker.Get()!=Pawn || !Arm.IsValid() || Dt>.5f ||
        (Here-Previous).SizeSquared()>FMath::Square(120.+1200.*Dt))
    {
        Discontinuity();
        Walker = Pawn;
        Arm = Pawn->FindComponentByClass<USpringArmComponent>();
    }
    if (!Arm.IsValid()) return false;
    if (Instrument.IsStale() || (Instrument.IsValid() && (!Instrument->IsRegistered() || Instrument->GetOwner()!=Pawn))) Cancel();

    auto* PC = CameraOwner->GetOwningPlayerController();
    auto* Profile = PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>();
    const bool Immediate = Profile && Profile->Options.ReducedMotion;
    const double Scale = Profile ? Profile->Options.Distance*.01 : 1.;
    const auto* Boom = Arm.Get();
    const bool First = Boom->TargetArmLength <= .01f;
    const bool Raised = Instrument.IsValid();
    const FVector Travel = Here-Previous;
    Previous = Here;
    if (First && !Raised)
    {
        // Stock eye anchor, body and toggle. Keep the live look and RMB lens.
        Orbit = FRotator::ZeroRotator;
        bReset = true;
        Last = {View.Location, View.Rotation, View.FOV, GFrameCounter, false};
        return false;
    }

    if (!bHeld || Raised)
        Orbit *= Immediate || Raised ? 0. : 1.-FreeGaze::Alpha(14.,Dt);
    FRotator Aim = (PC->GetControlRotation()+Orbit).GetNormalized();
    Aim.Pitch = FMath::Clamp(Aim.Pitch,-84.,75.);
    Aim.Roll = 0.;
    const bool Snap = bReset || Immediate;
    const double Goal = FMath::Clamp(Boom->TargetArmLength*Scale,150.,600.);
    Distance = Snap ? Goal : Distance + (Goal-Distance)*FreeGaze::Alpha(12.,Dt);
    if (Snap) Offset = FVector::ZeroVector;
    else if (Dt>0.f)
    {
        Offset.X = FreeGaze::Lag(Offset.X,Travel.X,HorizontalRate,Dt,38.);
        Offset.Y = FreeGaze::Lag(Offset.Y,Travel.Y,HorizontalRate,Dt,38.);
        Offset.Z = FreeGaze::Lag(Offset.Z,Travel.Z,VerticalRate,Dt,16.);
        Offset = Offset.GetClampedToMaxSize2D(38.);
    }
    const FVector Start = Boom->GetComponentLocation()+Boom->TargetOffset;
    FVector Target = Start + Offset + FVector::UpVector*PivotHeightCm +
        Aim.RotateVector(Boom->SocketOffset+FVector(-Distance,ShoulderCm,0.));
    if (Raised)
    {
        Target = Here + FVector::UpVector*Pawn->BaseEyeHeight +
            FRotator(0.,Aim.Yaw,0.).Vector()*24. + Aim.RotateVector(Optics.EyeOffset);
        View.AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
        View.FOV = Optics.HorizontalFov;
        auto& Post = View.PostProcessSettings;
        if (Optics.SensorMm) { Post.bOverride_DepthOfFieldSensorWidth=true; Post.DepthOfFieldSensorWidth=*Optics.SensorMm; }
        if (Optics.Kelvin) { Post.bOverride_WhiteTemp=true; Post.WhiteTemp=*Optics.Kelvin; }
        if (Optics.FocusCm) { Post.bOverride_DepthOfFieldFocalDistance=true; Post.DepthOfFieldFocalDistance=*Optics.FocusCm; }
        if (Optics.FStop) { Post.bOverride_DepthOfFieldMinFstop=true; Post.DepthOfFieldMinFstop=1.8f; Post.bOverride_DepthOfFieldFstop=true; Post.DepthOfFieldFstop=*Optics.FStop; }
        if (Optics.ExposureEV) { Post.bOverride_AutoExposureBias=true; Post.AutoExposureBias+=*Optics.ExposureEV; }
        if (Optics.FocusCm || Optics.FStop || Optics.ExposureEV || Optics.SensorMm || Optics.Kelvin) View.PostProcessBlendWeight=1.f;
    }

    // The stock arm remains available for fallback. Its collision result
    // cannot certify the shifted shoulder ray, so sweep the composed pose.
    const FVector Ray = Target-Start;
    const double Wanted = Ray.Size();
    FHitResult Hit;
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(FreeGaze_Sweep);
        FCollisionQueryParams Query(SCENE_QUERY_STAT(FreeGaze),false,Pawn);
        Pawn->GetWorld()->SweepSingleByChannel(Hit,Start,Target,FQuat::Identity,Boom->ProbeChannel,
            FCollisionShape::MakeSphere(FMath::Clamp(Boom->ProbeSize,12.f,24.f)),Query);
    }
    const double Safe = Hit.bBlockingHit ? FMath::Max(0.,double(Hit.Distance)-1.) : Wanted;
    const double Length = Clearance.Solve(Wanted,Safe,Dt,RecoveryRate,Snap);
    View.Location = Start+Ray.GetSafeNormal()*Length;
    Present(Raised || Length < 60.);
    View.Rotation = Aim;
    bReset = false;
    Last = {View.Location, View.Rotation, View.FOV, GFrameCounter, Length < Wanted-.01};
    bReady = Raised && !Last.bObstructed;
    return false;
}
