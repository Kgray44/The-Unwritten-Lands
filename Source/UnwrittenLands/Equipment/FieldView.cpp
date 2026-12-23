#include "FieldCamera.h"
#include "FieldSubject.h"
#if __has_include("../Landscape/LivingLandscape.h")
#include "../Landscape/LivingLandscape.h"
#endif
#if __has_include("../Wildlife/LivingWilds.h")
#include "FieldObserver.h"
#endif
#if WITH_EDITOR
#include "FieldMeter.h"
#endif
#include "../Horizon.h"
#include "../UI/WayfinderPreferences.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Components/SkeletalMeshComponent.h"
#include "Sound/SoundWave.h"
#if __has_include("../Camera/FreeGazeCamera.h")
#include "../Camera/FreeGazeCamera.h"
#define FIELD_HAS_COORDINATOR 1
#else
#define FIELD_HAS_COORDINATOR 0
#endif
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Components/StaticMeshComponent.h"
#include "UnrealClient.h"
#include "Misc/App.h"

namespace
{
const TCHAR* FieldFormatName(FieldKit::PrintShape Value)
{
    using FieldKit::PrintShape;
    switch (Value)
    {
        case PrintShape::Landscape: return TEXT("3:2");
        case PrintShape::Classic: return TEXT("4:3");
        case PrintShape::Square: return TEXT("1:1");
        case PrintShape::Wide: return TEXT("16:9");
        default: return TEXT("Full frame");
    }
}
}

UFieldOpticalTrial::UFieldOpticalTrial() { Priority=240; }

bool UFieldOpticalTrial::ModifyCamera(float,FMinimalViewInfo& View)
{
    auto* Kit=Owner.Get();
    if (!Kit || !CameraOwner || CameraOwner->GetViewTarget()!=Kit->GetOwner() || !Kit->Lens.Valid()) return false;
    const auto& Lens=Kit->Lens;
    View.FOV=Lens.Degrees();
    View.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
    View.PostProcessBlendWeight=1.f;
    auto& Post=View.PostProcessSettings;
    Post.bOverride_DepthOfFieldSensorWidth=true;
    Post.DepthOfFieldSensorWidth=Lens.SensorMm;
    Post.bOverride_DepthOfFieldFocalDistance=true;
    Post.DepthOfFieldFocalDistance=Lens.FocusCm;
    Post.bOverride_DepthOfFieldFstop=true;
    Post.DepthOfFieldFstop=Lens.FStop;
    Post.bOverride_DepthOfFieldMinFstop=true;
    Post.DepthOfFieldMinFstop=1.8f;
    if (Lens.Bias!=0.)
    {
        Post.bOverride_AutoExposureBias=true;
        Post.AutoExposureBias+=Lens.Bias;
    }
    if (Lens.Kelvin)
    {
        Post.bOverride_WhiteTemp=true;
        Post.WhiteTemp=Lens.Kelvin;
    }
#if WITH_EDITOR
    // Offline sensitometry only. No temporal or live meter claims.
    static const bool Calibrate=FParse::Param(FCommandLine::Get(),TEXT("FieldCalibration")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")) && FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest"));
    if (Calibrate && Kit->GetWorld()->WorldType==EWorldType::PIE && Kit->GetNetMode()==NM_Standalone)
    {
        static const FieldKit::ExposureSetting Plates[]={
            {4.,.25,1600.},{4.,.25,3200.},{4.,.125,3200.},
            {std::sqrt(32.),.125,3200.},{std::sqrt(32.),.25,3200.},{4.,.25,1600.}
        };
        const auto& Plate=Plates[FMath::Clamp(Kit->VerifiedPrints,0,5)];
        Kit->Lens.FStop=Plate.FStop;
        Kit->Lens.Bias=Kit->VerifiedPrints==5 ? 1. : 0.;
        Post.DepthOfFieldFstop=Plate.FStop;
        Post.bOverride_AutoExposureMethod=true;
        Post.AutoExposureMethod=AEM_Manual;
        Post.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
        Post.AutoExposureApplyPhysicalCameraExposure=true;
        Post.bOverride_CameraISO=true;
        Post.CameraISO=Plate.ISO;
        Post.bOverride_CameraShutterSpeed=true;
        Post.CameraShutterSpeed=1./Plate.Seconds;
        Post.bOverride_AutoExposureBiasCurve=true;
        Post.AutoExposureBiasCurve=nullptr;
        Post.bOverride_AutoExposureBias=true;
        Post.AutoExposureBias=Kit->Lens.Bias;
    }
#endif
    Kit->OpticalFrame=GFrameCounter;
    Kit->Applied=true;
    return false;
}

bool UFieldCamera::HasLightDials() const
{
#if WITH_EDITOR && defined(FREE_GAZE_PHYSICAL_EXPOSURE) && FREE_GAZE_PHYSICAL_EXPOSURE
    static const bool TrialEnabled=FParse::Param(FCommandLine::Get(),TEXT("FieldManualLight")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("FieldCalibration")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("FieldTimeStudy"));
    return TrialEnabled && LightProbe.IsValid() && GazeId && Coordinator.IsValid();
#else
    return false;
#endif
}

bool UFieldCamera::LightMatches(const FPostProcessSettings& Settings) const
{
#if WITH_EDITOR
    if (ConfirmedLightFrame!=GFrameCounter) return false;
#endif
    return HasLightDials() && LightDials.Valid() &&
        Settings.bOverride_AutoExposureMethod && Settings.AutoExposureMethod==AEM_Manual &&
        Settings.bOverride_AutoExposureApplyPhysicalCameraExposure && Settings.AutoExposureApplyPhysicalCameraExposure &&
        Settings.bOverride_CameraShutterSpeed && Settings.CameraShutterSpeed==float(LightDials.Hz) &&
        Settings.bOverride_CameraISO && Settings.CameraISO==float(LightDials.ISO) &&
        Settings.bOverride_DepthOfFieldFstop && FMath::IsNearlyEqual(Settings.DepthOfFieldFstop,float(Lens.FStop),.0001f) &&
        Settings.bOverride_AutoExposureBias && FMath::IsNearlyEqual(Settings.AutoExposureBias,float(Lens.Bias),.0001f) &&
        Settings.bOverride_AutoExposureBiasCurve && !Settings.AutoExposureBiasCurve;
}

bool UFieldCamera::Gaze(AHorizonController& PC,bool Initial)
{
#if FIELD_HAS_COORDINATOR
    auto* Camera=UFreeGazeCamera::Find(&PC);
    if (!Camera || !Lens.Valid()) return false;
    FGazeRequest Spec;
    Spec.HorizontalFov=Lens.Degrees();
    Spec.FocusCm=Lens.FocusCm;
    Spec.FStop=Lens.FStop;
    Spec.ExposureEV=Lens.Bias;
#if WITH_EDITOR && defined(FREE_GAZE_PHYSICAL_EXPOSURE) && FREE_GAZE_PHYSICAL_EXPOSURE
    if (ManualExposure)
    {
        if (!HasLightDials() || !LightDials.Valid()) return false;
        Spec.ShutterHz=float(LightDials.Hz);
        Spec.ISO=float(LightDials.ISO);
    }
#endif
    Spec.SensorMm=Lens.SensorMm;
    if (Lens.Kelvin) Spec.Kelvin=Lens.Kelvin;
    if (auto* Client=GetWorld()->GetGameViewport(); Client && Client->Viewport)
        Spec.OutputPixels=Client->Viewport->GetRenderTargetTextureSizeXY();
    FGazeToken Token{Camera,GazeId};
    if (Initial)
    {
        if (Camera->Request(this,Spec,Token)==EGazePhase::Rejected) return false;
        Coordinator=Camera;
        GazeId=Token.Generation;
        AwaitSince=FPlatformTime::Seconds();
        Applied=false;
        return true;
    }
    if (Camera!=Coordinator.Get()) return false;
    FGazeView Effective;
    const auto State=Camera->Observe(this,Token,Effective);
    if (State==EGazePhase::Rejected)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("FieldLatency")))
            UE_LOG(LogTemp,Display,TEXT("FIELD_RELEASE reason=revoked frame=%llu"),GFrameCounter);
        return false;
    }
    Applied=State==EGazePhase::Ready && !Effective.bObstructed;
    if (Applied) AwaitSince=FPlatformTime::Seconds();
    const double Age=FPlatformTime::Seconds()-AwaitSince;
    const bool Valid=Age<1.5 && Camera->Update(this,Token,Spec);
    if (!Valid && FParse::Param(FCommandLine::Get(),TEXT("FieldLatency")))
        UE_LOG(LogTemp,Display,TEXT("FIELD_RELEASE reason=%s frame=%llu age=%.4f"),
            Age>=1.5 ? TEXT("timeout") : TEXT("update"),GFrameCounter,Age);
    return Valid;
#else
    return false;
#endif
}

bool UFieldCamera::HasFieldWindow() const
{
    // Offscreen and paired automation have no interactive foreground owner.
    // The regression fixture can simulate losing it without changing OS focus.
#if WITH_EDITOR
    if (TestBackground) return false;
#endif
    if (FApp::IsUnattended()) return true;
    auto* Client=GetWorld()->GetGameViewport();
    return Client && Client->Viewport && Client->Viewport->IsForegroundWindow();
}

bool UFieldCamera::FrameReady(AHorizonController& PC)
{
    if (!HasFieldWindow()) return false;
    if (PC.GetPawn()!=GetOwner() || PC.GetViewTarget()!=GetOwner() || !PC.PlayerCameraManager ||
        PC.IsPaused() || PC.bShowMouseCursor || Action.State!=FieldKit::Phase::Capturing) return false;
    const auto* HUD=Cast<AWaymarkHUD>(PC.GetHUD());
    if (!HUD || HUD->CaptureFrame!=GFrameCounter || FinderFrame!=GFrameCounter) return false;
#if FIELD_HAS_COORDINATOR
    if (GazeId)
    {
        auto* Camera=Cast<UFreeGazeCamera>(Coordinator.Get());
        FGazeView View;
        return Camera && Camera->Observe(this,{Camera,GazeId},View)==EGazePhase::Ready &&
            View.Frame==GFrameCounter && !View.bObstructed &&
            FMath::IsNearlyEqual(View.HorizontalFov,float(Lens.Degrees()),.05f);
    }
#endif
    return Trial.IsValid() && Applied && OpticalFrame==GFrameCounter;
}

void UFieldCamera::EndGaze()
{
#if FIELD_HAS_COORDINATOR
    if (auto* Camera=Cast<UFreeGazeCamera>(Coordinator.Get())) Camera->Release(this,{Camera,GazeId});
#endif
    Coordinator.Reset();
    GazeId=0;
}

bool UFieldCamera::Acquire(AHorizonController& PC)
{
    if (!PC.PlayerCameraManager || Trial.IsValid()) return false;
    CanvasOwner=GetWorld()->GetGameViewport();
    if (!CanvasOwner.IsValid()) return false;
#if WITH_EDITOR
    StartLightProbe();
#endif
    BeforeHUD=CanvasOwner->OnBeginDraw().AddUObject(this,&UFieldCamera::BeginFinderFrame);
    AfterHUD=CanvasOwner->OnEndDraw().AddUObject(this,&UFieldCamera::EndFinderFrame);
    if (AHorizonController::FieldTrial()) return Gaze(PC,true);
    RestoreThird=!PC.LocalWalkState().bFirstPerson;
    if (RestoreThird) PC.ToggleView();
    if (!PC.LocalWalkState().bFirstPerson) { RestoreThird=false; return false; }
    Trial=Cast<UFieldOpticalTrial>(PC.PlayerCameraManager->AddNewCameraModifier(UFieldOpticalTrial::StaticClass()));
    Applied=false;
    if (!Trial.IsValid()) { Release(); return false; }
    Trial->Owner=this;
    return true;
}

// Scoped to a single draw, so changes to the saved clean-view preference
// between frames (P) and the help overlay (H) remain authoritative.
void UFieldCamera::BeginFinderFrame()
{
    EndFinderFrame();
    auto* PC=Driver.Get();
    if (!PC || !Looking() || !CanvasOwner.IsValid() || PC->GetGameInstance()->GetLocalPlayers().Num()!=1) return;
    // The wide lens can see the owner's separate sleeves and accessories.
    // Mask the photographer for this local draw only, preserving any mask
    // another system already owns and all other players' views.
    if (PC->GetPawn()!=GetOwner() || PC->GetViewTarget()!=GetOwner()) return;
    if (!PC->HiddenActors.Contains(GetOwner()))
    {
        PC->HiddenActors.Add(GetOwner());
        MaskedBody=GetOwner();
        MaskOwner=PC;
    }
    FinderFrame=GFrameCounter;
    if (FPlatformTime::Seconds()>=NextHint)
    {
        NextHint=FPlatformTime::Seconds()+.15;
        RefreshIntent(false);
    }
    auto* HUD=Cast<AWaymarkHUD>(PC->GetHUD());
    if (HUD && !HUD->GuideOpen && !HUD->CleanView && HUD->CaptureFrame!=GFrameCounter)
    {
        Suppressed=HUD;
        HUD->CleanView=true;
    }
}

void UFieldCamera::EndFinderFrame()
{
    if (auto* PC=MaskOwner.Get(); PC && MaskedBody.IsValid())
        PC->HiddenActors.RemoveSingle(MaskedBody.Get());
    MaskedBody.Reset();
    MaskOwner.Reset();
    if (Suppressed.IsValid()) Suppressed->CleanView=false;
    Suppressed.Reset();
}

void UFieldCamera::Release()
{
    NextFocus=0.;
    AssistMeter.Invalidate();
    ManualExposure=false;
    TrackedWorld.Invalidate();
    EyeChoice=INDEX_NONE;
    SubjectMotion={};
    FocusHold=RingKey=FKey();
    CloseReview();
#if WITH_EDITOR
    StopLightProbe();
    StopStudy();
#endif
    EndFinderFrame();
    if (CanvasOwner.IsValid())
    {
        CanvasOwner->OnBeginDraw().Remove(BeforeHUD);
        CanvasOwner->OnEndDraw().Remove(AfterHUD);
        CanvasOwner.Reset();
    }
    EndGaze();
    auto* PC=Driver.Get();
    if (Trial.IsValid())
    {
        Trial->Owner.Reset();
        if (PC && PC->PlayerCameraManager) PC->PlayerCameraManager->RemoveCameraModifier(Trial.Get());
        Trial.Reset();
    }
    if (RestoreThird && PC && PC->GetPawn()==GetOwner() && PC->GetCharacter()->GetMesh()->bOwnerNoSee)
        PC->ToggleView();
    RestoreThird=Applied=false;
}

double UFieldCamera::PortraitDepth(AHorizonController& PC,const FVector& Direction,double Limit,int32* SelectedEye) const
{
    const auto& View=PC.PlayerCameraManager->GetCameraCacheView();
    const auto* State=GetWorld()->GetGameState();
    if (!State) return Limit;
    auto Consider=[&](const FVector& Point,double Radius)
    {
        const FVector Relative=Point-View.Location;
        const double Depth=FVector::DotProduct(Relative,Direction);
        if (Depth<30. || Depth>=Limit) return;
        if ((Relative-Direction*Depth).SizeSquared()>Radius*Radius) return;
        Limit=Depth;
        if (SelectedEye) *SelectedEye=INDEX_NONE;
    };
    for (const auto& Player : State->PlayerArray)
    {
        auto* Person=IsValid(Player.Get()) ? Cast<ACharacter>(Player->GetPawn()) : nullptr;
        if (!IsValid(Person) || Person==GetOwner() || Person->IsHidden() || PC.HiddenActors.Contains(Person)) continue;
        const auto* Other=Person->FindComponentByClass<UFieldCamera>();
        if (Other && IsValid(Other->Prop) && Other->Prop->IsVisible())
            Consider(Other->Prop->GetComponentLocation(),6.);
        const auto* Mesh=Person->GetMesh();
        if (!Mesh || !Mesh->IsVisible()) continue;
        for (FName Bone : {FName(TEXT("head")),FName(TEXT("spine_03")),FName(TEXT("pelvis"))})
            if (Mesh->DoesSocketExist(Bone))
                Consider(Mesh->GetSocketLocation(Bone),Bone==TEXT("head") ? 11. : 17.);
        if (SelectedEye && Definition && Definition->bFocusPortraitEyes)
            Limit=PortraitEye(PC,*Person,View.Location,Direction,Limit,*SelectedEye);
    }
    return Limit;
}

bool UFieldCamera::ClearSubject(AHorizonController& PC,const FVector& Centre) const
{
    const FVector Eye=PC.PlayerCameraManager->GetCameraLocation();
    const FVector ToSubject=Centre-Eye;
    const double Range=ToSubject.Size();
    return PortraitDepth(PC,ToSubject.GetSafeNormal(),Range)>=Range &&
        !GetWorld()->LineTraceTestByChannel(Eye,Centre,ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(FieldWildlife),true,GetOwner()));
}

// Focus runs before the view and wildlife finish moving. Use the presented
// position at draw time for the finder and review, without refocusing or
// acquiring a different animal. The shutter frame skips the HUD draw.
TOptional<FVector2D> UFieldCamera::PresentedMark(AHorizonController& PC,int32 W,int32 H) const
{
#if __has_include("../Wildlife/LivingWilds.h")
    if (!TrackedWorld.IsValid() || TrackWindow.Waiting || FocusHold.IsValid() || ManualFocus || !PC.PlayerCameraManager ||
        W<=0 || H<=0) return {};
    const auto* Wild=GetWorld()->GetSubsystem<UWildlifeWorld>();
    if (!Wild) return {};
    const auto Animals=Wild->Subjects();
    const auto* Current=Wild && TrackWindow.SamePresentation(Wild->PresentationFor(TrackedWorld))
            ? FieldKit::UniqueSubject(Animals,TrackedWorld,TrackedId,TrackedSpecies) : nullptr;
    if (!Current) return {};
    const auto& View=PC.PlayerCameraManager->GetCameraCacheView();
    if (!FMath::IsNearlyEqual(View.FOV,float(Lens.Degrees()),.05f)) return {};
    const FVector P=View.Rotation.UnrotateVector(Current->Center-View.Location);
    const auto Gate=FieldKit::PrintGate::Fit(PrintFormat,W,H);
    const auto Point=FieldKit::SubjectRay::Project(P.X,P.Y,P.Z,Current->RadiusCm,Lens.Mm,double(W)/H,true,
        double(Gate.Width)/W,double(Gate.Height)/H);
    if (Point.Depth>0. && FieldKit::VisibleMember(*Wild,View.Location,*Current,GetOwner()))
    {
#if WITH_EDITOR
        if (SubjectMotion.Active && SubjectMotion.Frame==GFrameCounter &&
            FParse::Param(FCommandLine::Get(),TEXT("FieldSwim")))
        {
            const auto& Settings=View.PostProcessSettings;
            UE_LOG(LogTemp,Display,TEXT("FIELD_SWIM_DEPTH id=%u frame=%llu mm=%.1f iris=%.3f measured=%.6f presented=%.6f lens=%.6f override=%d post=%.6f"),
                TrackedId,GFrameCounter,Lens.Mm,Lens.FStop,SubjectMotion.Last,Point.Depth,Lens.FocusCm,
                int(Settings.bOverride_DepthOfFieldFocalDistance && Settings.bOverride_DepthOfFieldFstop &&
                    View.PostProcessBlendWeight==1.f && FMath::IsNearlyEqual(Settings.DepthOfFieldFstop,float(Lens.FStop),.001f)),
                double(Settings.DepthOfFieldFocalDistance));
        }
#endif
        return FVector2D(Point.U,Point.V);
    }
#endif
    return {};
}

// Zero means the subject is too close. A miss uses a sentinel beyond
// the lens range. Neither is a distance to suggest in manual focus.
double UFieldCamera::CentreSurface(AHorizonController& PC,double* FlowerCm,int32* SelectedEye) const
{
    int32 Ignored=INDEX_NONE;
    if (SelectedEye) *SelectedEye=INDEX_NONE;
    if (FlowerCm) *FlowerCm=0.;
    const auto& View=PC.PlayerCameraManager->GetCameraCacheView();
    const FVector Ray=View.Rotation.Vector();
    FHitResult Hit;
    const bool Blocked=GetWorld()->LineTraceSingleByChannel(Hit,View.Location,View.Location+Ray*1000000.,
        ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(FieldFocus),true,GetOwner()));
    if (Blocked && (Hit.bStartPenetrating || Hit.Distance<30.)) return 0.;
    // Other explorers and their cameras have no visibility collision.
    const double Surface=PortraitDepth(PC,Ray,Blocked ? double(Hit.Distance) : 1000001.,SelectedEye ? SelectedEye : &Ignored);
#if __has_include("../Landscape/LivingLandscape.h")
    if constexpr (FieldKit::HasBloomDepth<ULivingLandscape,FVector>)
    {
        const auto* Stand=GetWorld()->GetSubsystem<ULivingLandscape>();
        const double Depth=FieldKit::FocusBloom(Stand,View.Location,Ray,Surface);
#if WITH_EDITOR
        if (!FlowerCm && Depth<Surface && FParse::Param(FCommandLine::Get(),TEXT("FieldBloom")))
            UE_LOG(LogTemp,Display,TEXT("FIELD_BLOOM cm=%.4f surface=%.4f manual=%d"),Depth,Surface,int(ManualFocus));
#endif
        if (SelectedEye && Depth<Surface) *SelectedEye=INDEX_NONE;
        if (FlowerCm && Depth<Surface) *FlowerCm=Depth;
        return Depth;
    }
#endif
    return Surface;
}

FieldKit::Optics::Correction UFieldCamera::RingAssist(AHorizonController& PC,double Now)
{
    using Cue=FieldKit::Optics::Correction;
    if (!PC.PlayerCameraManager || !Applied || Action.State!=FieldKit::Phase::Viewing) return Cue::None;
    const auto& View=PC.PlayerCameraManager->GetCameraCacheView();
    if (!FMath::IsNearlyEqual(View.FOV,float(Lens.Degrees()),.05f)) return Cue::None;
    // Only the visible manual finder asks for a reading. Re-evaluate
    // ring and aperture immediately, without tracing on every detent.
    using Step=FieldKit::RingMeter::Step;
    const FVector Direction=View.Rotation.Vector();
    const bool Aligned=View.Location.Equals(AssistOrigin,.1) &&
        (Direction-AssistDirection).SizeSquared()<=FMath::Square(.003*36./Lens.Mm);
    const Step Decision=AssistMeter.Update(Now,Aligned);
    if (Decision==Step::Anchor)
    {
        AssistOrigin=View.Location;
        AssistDirection=Direction;
        return Cue::None;
    }
    if (Decision==Step::Hide) return Cue::None;
    if (Decision==Step::Measure)
    {
        AssistCm=CentreSurface(PC);
#if __has_include("../Wildlife/LivingWilds.h")
        // Use only bodies directly under the centre, never a previously
        // tracked animal to the side. No identity or acquisition changes.
        if (const auto* Wild=GetWorld()->GetSubsystem<UWildlifeWorld>())
        {
            const FWildSubject* Pick=nullptr;
            for (const FWildSubject& Animal : Wild->Subjects())
            {
                const FVector Delta=Animal.Center-View.Location;
                const double Depth=FVector::DotProduct(Delta,Direction);
                if (!Animal.World.IsValid() || Depth<30. || Depth>25000. || Depth>=AssistCm ||
                    !(Animal.RadiusCm>0. && Animal.RadiusCm<=1000.) ||
                    (Delta-Direction*Depth).SizeSquared()>FMath::Square(double(Animal.RadiusCm))) continue;
                Pick=&Animal;
                AssistCm=Depth;
            }
            if (Pick && !ClearSubject(PC,Pick->Center)) AssistCm=0.;
        }
#endif
    }
    const Cue Result=Lens.Assist(AssistCm);
#if WITH_EDITOR
    if (Decision==Step::Measure && FParse::Param(FCommandLine::Get(),TEXT("FieldAssist")))
        UE_LOG(LogTemp,Display,TEXT("FIELD_RING cue=%d lens=%.5f centre=%.5f"),int(Result),Lens.FocusCm,AssistCm);
#endif
    return Result;
}

void UFieldCamera::Focus(AHorizonController& PC,bool Explicit)
{
    if (Action.State!=FieldKit::Phase::Viewing || !Applied || ReviewWanted) return;
    const uint32 Id=Explicit ? Action.Start(FieldKit::Phase::Focusing) : 0;
    if (Explicit && !Id) return;
    const double SampleTime=FPlatformTime::Seconds();
    NextFocus=SampleTime+.15;
    ManualFocus=false;
#if __has_include("../Wildlife/LivingWilds.h")
    const auto& View=PC.PlayerCameraManager->GetCameraCacheView();
    // A slot can be reused across presentations. Resolve the complete key
    // before retaining focus or drawing the mark.
    const auto* Wild=GetWorld()->GetSubsystem<UWildlifeWorld>();
    const auto Animals=Wild ? Wild->Subjects() : TConstArrayView<FWildSubject>();
    int32 W=0,H=0;
    if (Animals.Num()) PC.GetViewportSize(W,H);
    const auto Gate=FieldKit::PrintGate::Fit(PrintFormat,W,H);
    const FQuat LensOrientation=View.Rotation.Quaternion();
    auto Project=[&](const FWildSubject& Animal,bool Following)
    {
        const FVector P=LensOrientation.UnrotateVector(Animal.Center-View.Location);
        return FieldKit::SubjectRay::Project(P.X,P.Y,P.Z,Animal.RadiusCm,Lens.Mm,
            H>0 ? double(W)/H : 0.,Following,W>0 ? double(Gate.Width)/W : 0.,H>0 ? double(Gate.Height)/H : 0.);
    };
    auto Follow=[&](const FWildSubject& Animal,const FieldKit::SubjectRay& Point,[[maybe_unused]] bool Retained)
    {
        EyeChoice=INDEX_NONE;
        Lens.FocusCm=Point.Depth;
        DistantFocus=false;
        NextFocus=SampleTime+.06;
        if (!Explicit && Definition->bFollowSubjectMotion)
        {
            Lens.FocusCm=SubjectMotion.Measure(Point.Depth,Animal.RadiusCm,Lens.FocusRange().NearCm,
                GetWorld()->GetDeltaSeconds(),GFrameCounter,Retained && !TrackWindow.Waiting);
            if (SubjectMotion.Active) NextFocus=SampleTime;
        }
        else SubjectMotion={};
#if WITH_EDITOR
        if (FParse::Param(FCommandLine::Get(),TEXT("FieldFlock")))
            UE_LOG(LogTemp,Display,TEXT("FIELD_SUBJECT species=%s id=%u retained=%d cm=%.2f u=%.5f v=%.5f"),
                *Animal.Species.ToString(),Animal.Id,int(Retained),Point.Depth,Point.U,Point.V);
#endif
        TrackedSpecies=Animal.Species;
        TrackedId=Animal.Id;
        TrackedWorld=Animal.World;
        TrackWindow.Seen(SampleTime,Wild->PresentationFor(Animal.World));
    };
    if (TrackedWorld.IsValid())
    {
        bool Missing=false;
        const auto* Current=Wild && TrackWindow.SamePresentation(Wild->PresentationFor(TrackedWorld))
            ? FieldKit::UniqueSubject(Animals,TrackedWorld,TrackedId,TrackedSpecies,&Missing) : nullptr;
        if (Missing && !Explicit && TrackWindow.Obscured(SampleTime))
        {
            SubjectMotion={};
            NextFocus=TrackWindow.Retry(SampleTime);
            return;
        }
        if (Current && Current->Species==TrackedSpecies && TrackWindow.CanResume(SampleTime))
        {
            const auto Point=Project(*Current,true);
            if (Point.Depth>0.)
            {
                if (FieldKit::VisibleMember(*Wild,View.Location,*Current,GetOwner()))
                {
                    Follow(*Current,Point,true);
                    if (Explicit) Action.Finish(Id);
                    return;
                }
                // Brief obstruction. Keep the last clear setting, never
                // sample depth or draw a bracket through the obstacle.
                if (!Explicit && TrackWindow.Obscured(SampleTime))
                {
                    if (SubjectMotion.Active) Lens.FocusCm=SubjectMotion.Last;
                    SubjectMotion={};
                    NextFocus=TrackWindow.Retry(SampleTime);
                    return;
                }
            }
        }
        TrackedWorld.Invalidate();
        SubjectMotion={};
    }
#endif
    const double Surface=CentreSurface(PC,nullptr,&EyeChoice);
    DistantFocus=!(Surface>=30. && Surface<=1000000.);
    Lens.FocusCm=DistantFocus ? Lens.DistantCm() : Surface;
    // Only acquire a new subject through the narrow centre gate.
#if __has_include("../Wildlife/LivingWilds.h")
    if (Animals.Num() && Surface>=30.)
    {
        FieldKit::SubjectRay Best;
        FieldKit::SubjectChoice Choice;
        const double CentreDepth=FMath::Min(Surface,25001.);
        for (const FWildSubject& Animal : Animals)
        {
            if (!Animal.World.IsValid() || Animal.Species.IsNone()) continue;
            const auto Point=Project(Animal,false);
            if (Point.Eligible(false,CentreDepth) && Choice.Consider(Animal,Point.Depth))
            {
                Best=Point;
            }
        }
        if (const auto* Candidate=Choice.Resolve(Animals); Candidate && FieldKit::VisibleMember(*Wild,View.Location,*Candidate,GetOwner()))
            Follow(*Candidate,Best,false);
    }
#endif
    // The live brackets and distance already distinguish lock, centre AF
    // and distant AF. A timed message can outlive the actual focus mode.
    if (Explicit) Action.Finish(Id);
}

void UFieldCamera::UpdateInput(AHorizonController& PC)
{
    using namespace FieldKit;
    // Enhanced Input's forced-key route submits IE_Pressed on every
    // held frame. Consume a single edge until the corresponding release.
    for (auto It=Latched.CreateIterator(); It; ++It)
        if (!PC.IsInputKeyDown(*It) && !PC.WasInputKeyJustPressed(*It)) It.RemoveCurrent();
    auto Press=[&](FKey Key)
    {
        if (!PC.WasInputKeyJustPressed(Key) || Latched.Contains(Key)) return false;
        // A forced key can report its last press and release together.
        // Retire it on a neutral sample, never before testing that edge.
        Latched.Add(Key);
        PadHints=Key.IsGamepadKey();
        return true;
    };
    const auto& D=*Definition;
    const FKey EquipKey=CoreBindings ? EKeys::B : D.Equip;
    // Avoid a native window lookup on ordinary unequipped frames.
    if (Action.State!=Phase::Stowed || WindowGate.AwaitNeutral ||
        PC.WasInputKeyJustPressed(EquipKey) || PC.WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up))
    {
        bool Replayed=false;
        if (WindowGate.AwaitNeutral)
        {
            for (const FKey& Key : {EquipKey,CoreBindings ? EKeys::LeftMouseButton : D.Shutter,
                EKeys::RightMouseButton,EKeys::Gamepad_DPad_Up,EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_RightTrigger})
                if (PC.IsInputKeyDown(Key) || PC.WasInputKeyJustPressed(Key)) { Replayed=true; break; }
        }
        const auto Decision=WindowGate.Sample(HasFieldWindow(),Replayed);
        if (Decision==ForegroundGate::Decision::Cancel)
        {
            Interrupt();
            Latched.Reset();
        }
        if (Decision!=ForegroundGate::Decision::Process) return;
    }
#if WITH_EDITOR
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence"));
    if (Audit)
        for (FKey Key : {D.Equip,EKeys::RightMouseButton,D.Shutter})
            if (PC.WasInputKeyJustPressed(Key) || PC.WasInputKeyJustReleased(Key))
                UE_LOG(LogTemp,Display,TEXT("FIELD_EDGE %s press=%d release=%d down=%d prior=%d goal=%d"),
                    *Key.ToString(),PC.WasInputKeyJustPressed(Key),PC.WasInputKeyJustReleased(Key),
                    PC.IsInputKeyDown(Key),Latched.Contains(Key),int(Action.Goal));
#endif
    auto Free=[&](FKey Key)
    {
        if (!Key.IsValid()) return false;
        for (const auto& Row : PC.Bindings())
            if (Row.Original==Key || PC.BoundKey(Row.Original)==Key) return false;
        return true;
    };
    auto Fresh=[&](FKey Key){return Press(Key) && Free(Key);};
    // A registered action arrives as its logical key after Core remapping.
    // Never perform a second physical-key test on that routed event.
    auto Routed=[&](FKey Logical,FKey TrialKey){return CoreBindings ? Press(Logical) : Fresh(TrialKey);};
    if ((Routed(EKeys::B,D.Equip) || Press(EKeys::Gamepad_DPad_Up)) && !PC.GrappleInHand())
    {
        if (Action.Goal!=Intent::Stowed) Select(Intent::Stowed);
        else if (PC.LocalWalkState().bReady && !HandsOccupied())
        {
            if (auto* Pref=PC.GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>())
            {
                Reduced=Pref->Options.ReducedMotion;
                Grid=Pref->Options.Grid;
            }
            ShownEquip=true;
            Display=0;
            FirstHintUntil=NextFocus=0.;
            Select(Intent::Held);
        }
        return;
    }
    if (Action.Goal==Intent::Stowed)
    {
        if (!ShownEquip && PC.LocalWalkState().bReady && !HandsOccupied())
        {
            FirstHintUntil=FPlatformTime::Seconds()+12.;
            ShownEquip=true;
        }
        return;
    }
    // Core already routes the remapped physical Inspect key to logical RMB.
    if (Trial.IsValid() && !PC.GetCharacter()->GetMesh()->bOwnerNoSee)
    {
        RestoreThird=false;
        Select(Intent::Held);
        return;
    }
    // A momentary raise must never lose its only release to another action.
    if (!D.bToggleRaise && (PC.WasInputKeyJustReleased(EKeys::RightMouseButton) ||
                            PC.WasInputKeyJustReleased(EKeys::Gamepad_LeftTrigger)))
    {
        Select(Intent::Held);
        return;
    }
    // Only an accepted press can start a lock. Never re-arm on a held key
    // after changing perspectives, visiting the gallery or losing focus.
    if (FocusHold.IsValid() && (!PC.IsInputKeyDown(FocusHold) || ReviewWanted))
    {
        FocusHold=FKey();
        NextFocus=0.;
    }
    if (RingKey.IsValid() && (!PC.IsInputKeyDown(RingKey) || ReviewWanted))
        RingKey=FKey();
    const bool Reviewing=ReviewWanted;
    if (Action.State==Phase::Viewing && Applied && (Routed(EKeys::PageUp,D.ReviewLast) || Press(EKeys::Gamepad_RightThumbstick)))
    {
        if (Reviewing) CloseReview();
        else OpenReview();
        return;
    }
    if (Reviewing)
    {
        if (Press(EKeys::BackSpace) || Press(EKeys::Gamepad_FaceButton_Right) ||
            Routed(EKeys::LeftMouseButton,D.Shutter) || Press(EKeys::Gamepad_RightTrigger))
        {
            CloseReview();
            return;
        }
        if (ReviewTexture && (Routed(EKeys::I,D.LastHistogram) || Press(EKeys::Gamepad_FaceButton_Top)))
        {
            ToggleReviewMarks();
            return;
        }
        if (ReviewCentre && !ReviewMarked)
        {
            const bool In=Press(EKeys::MouseScrollUp) || Press(EKeys::Gamepad_DPad_Right);
            const bool Out=Press(EKeys::MouseScrollDown) || Press(EKeys::Gamepad_DPad_Left);
            if (In!=Out)
            {
                InspectCentre=In;
#if WITH_EDITOR
                if (FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
                    UE_LOG(LogTemp,Display,TEXT("FIELD_LOUPE detail=%d mm=%.1f"),int(InspectCentre),Lens.Mm);
#endif
            }
        }
        if (!ReviewTexture && FPlatformTime::Seconds()>ReviewDeadline)
        {
            CloseReview();
            Notice(TEXT("Preview unavailable"),true);
        }
    }
    if (!Reviewing && Action.State==Phase::Viewing && Applied && Routed(EKeys::I,D.LastHistogram))
    {
        if (LatestPrint.IsSet() && LatestPrint->Histogram.Pixels) ShowHistogram=!ShowHistogram;
        else Notice(TEXT("No recent field photograph"));
    }
    if (Press(EKeys::BackSpace) || Press(EKeys::Gamepad_FaceButton_Right))
    {
        Select(Intent::Held);
        return;
    }
    if (Press(EKeys::RightMouseButton) || Press(EKeys::Gamepad_LeftTrigger))
    {
        Select(Action.Goal==Intent::Raised && D.bToggleRaise ? Intent::Held : Intent::Raised);
        return;
    }
    if (Reviewing || Action.State!=Phase::Viewing || !Applied) return;
    const bool IrisHeld=PC.IsInputKeyDown(EKeys::LeftControl) || PC.IsInputKeyDown(EKeys::Gamepad_LeftShoulder);
    const bool ExposureHeld=PC.IsInputKeyDown(EKeys::RightShift) || PC.IsInputKeyDown(EKeys::Gamepad_RightShoulder);
    if (Routed(EKeys::Tab,D.Display) || Press(EKeys::Gamepad_FaceButton_Top))
    {
        if (IrisHeld && !ExposureHeld && SupportsPrintGate<AHorizonController,FIntRect>)
        {
            PrintFormat=NextShape(PrintFormat);
            NextFocus=0.;
            Notice(FieldFormatName(PrintFormat));
        }
        else if (ExposureHeld && HasLightDials())
        {
            ManualExposure=!ManualExposure;
            Notice(ManualExposure ? TEXT("Manual exposure   /   Light only") : TEXT("Auto exposure"));
        }
        else Display=(Display+1)%3;
    }
    if (Press(EKeys::Insert)) Grid=!Grid;
    if (Routed(EKeys::M,D.ToggleSound) || Press(EKeys::Gamepad_DPad_Down))
    {
        bSilentShutter=!bSilentShutter;
        if (bSilentShutter) Notice(TEXT("Silent shutter"));
        else Notice(Click ? TEXT("Shutter sound on") : TEXT("Shutter sound unavailable"));
    }
    if (Routed(EKeys::Home,D.Reset)) { PrintFormat=PrintShape::Full; Lens=Optics{}; ManualExposure=false; LightDials={}; TrackedWorld.Invalidate(); FocusHold=RingKey=FKey(); EyeChoice=INDEX_NONE; ManualFocus=DistantFocus=false; NextFocus=NextHint=0.; }
    if (Routed(EKeys::End,D.WhiteBalance)) Lens.Kelvin=Lens.Kelvin==0 ? 3200 : Lens.Kelvin==3200 ? 5600 : Lens.Kelvin==5600 ? 7000 : 0;
    const int Step=int(Press(EKeys::MouseScrollUp)||Press(EKeys::Gamepad_DPad_Right))-
                   int(Press(EKeys::MouseScrollDown)||Press(EKeys::Gamepad_DPad_Left));
    const double OldMm=Lens.Mm,OldAperture=Lens.FStop;
    if (Step)
    {
        NextHint=0.;
        if (ManualExposure && ExposureHeld && (IrisHeld || PC.IsInputKeyDown(EKeys::Gamepad_RightShoulder)))
            LightDials.Turn(Step,IrisHeld);
        else if (IrisHeld)
            Lens.FStop=FMath::Clamp(Lens.FStop*FMath::Pow(2.,Step/6.),1.8,16.);
        else if (ExposureHeld)
            Lens.Bias=FMath::Clamp(Lens.Bias+Step/3.,-5.,5.);
        else Lens.Mm=FMath::Clamp(Lens.Mm+Step*5.,24.,200.);
    }
    const bool FocusPress=D.bAllowAutofocus && Routed(EKeys::F,D.Focus);
    const bool PadFocus=D.bAllowAutofocus && Press(EKeys::Gamepad_FaceButton_Left);
    const bool Snap=Routed(EKeys::LeftMouseButton,D.Shutter) || Press(EKeys::Gamepad_RightTrigger);
    int Manual=int(Routed(EKeys::X,D.Farther))-int(Routed(EKeys::Z,D.Nearer));
    if (Manual && ManualExposure && ExposureHeld && !IrisHeld)
    {
        // X selects a faster shutter. Keep the existing Shift + wheel EV.
        LightDials.Turn(-Manual,false);
        RingKey=FKey();
        Manual=0;
    }
    if (Manual)
    {
#if WITH_EDITOR
        if (!ManualFocus && FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
            UE_LOG(LogTemp,Display,TEXT("FIELD_MANUAL startCm=%.6f"),Lens.FocusCm);
#endif
        if (!ManualFocus) AssistMeter.Invalidate();
        ManualFocus=true;
        TrackedWorld.Invalidate();
        DistantFocus=false;
        FocusHold=FKey();
        RingKey=Manual>0 ? (CoreBindings ? EKeys::X : D.Farther) : (CoreBindings ? EKeys::Z : D.Nearer);
        RingDirection=Manual;
        RingStart=RingSample=FPlatformTime::Seconds()+.28;
        if (PC.IsInputKeyDown(EKeys::LeftControl)) Lens.FineFocus(RingDirection);
        else Lens.FocusCm=FMath::Clamp(Lens.FocusCm*(Manual>0 ? Optics::RingRatio : 1./Optics::RingRatio),30.,1000000.);
    }
    else if (FocusPress || PadFocus)
    {
        RingKey=FKey();
        Focus(PC,true);
        FocusHold=PadFocus ? EKeys::Gamepad_FaceButton_Left : (CoreBindings ? EKeys::F : D.Focus);
    }
    else if (ManualFocus && RingKey.IsValid())
    {
        const double Now=FPlatformTime::Seconds();
        if (Now>RingStart)
        {
            const double Seconds=RingDirection*FMath::Clamp(Now-RingSample,0.,.05);
            if (PC.IsInputKeyDown(EKeys::LeftControl))
                Lens.FineFocus(.32*Seconds/std::log2(Optics::FineRatio));
            else Lens.FocusCm=FMath::Clamp(Lens.FocusCm*FMath::Pow(2.,2.4*Seconds),30.,1000000.);
            RingSample=Now;
        }
    }
    else if (D.bAllowAutofocus && !ManualFocus && !FocusHold.IsValid() &&
        (Lens.Mm!=OldMm || Lens.FStop!=OldAperture || Snap || FPlatformTime::Seconds()>=NextFocus))
        Focus(PC,false);
    if (Snap) Shutter(PC);
}

void UFieldCamera::Notice(const FString& Text,bool IsError)
{
    MessageIsError=IsError;
    Message=Text;
    MessageUntil=FPlatformTime::Seconds()+1.4;
    UE_LOG(LogTemp,Display,TEXT("FIELD_CAMERA %s"),*Text);
}

void UFieldCamera::Draw(AHUD* HUD,UCanvas* Canvas)
{
    const double Now=FPlatformTime::Seconds();
    const bool Held=Action.State==FieldKit::Phase::Held;
    const bool EquipHint=Action.State==FieldKit::Phase::Stowed && FirstHintUntil>Now && !HandsOccupied();
    if (!Looking() && !Held && !EquipHint && MessageUntil<=Now) return;
    auto* PC=Driver.Get();
    auto* Overlay=Cast<AWaymarkHUD>(HUD);
    // Minimal mode hides the live instruments. An explicit review and a
    // failed shutter still need a visible response. Never change Display here.
    const bool Minimal=Looking() && Display==2;
    const bool ShowReview=ReviewWanted && !PendingId && LatestPrint.IsSet();
    const bool Quiet=Minimal && !ShowReview && !(MessageIsError && MessageUntil>Now);
    const bool DebugShot=FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")) && !PendingId;
    if (!PC || !Canvas || !Overlay || PC->GetHUD()!=HUD || !PC->GetLocalPlayer() ||
        PC->GetGameInstance()->GetLocalPlayers().Num()!=1 || (Overlay->CleanView && Suppressed.Get()!=Overlay) || Overlay->GuideOpen ||
        Overlay->CaptureFrame==GFrameCounter || (Quiet && PrintFormat==FieldKit::PrintShape::Full) ||
        (!DebugShot && FScreenshotRequest::IsScreenshotRequested()) || PC->bShowMouseCursor || !GEngine) return;
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const auto Gate=FieldKit::PrintGate::Fit(PrintFormat,Canvas->SizeX,Canvas->SizeY);
    if (Looking() && !ReviewWanted && PrintFormat!=FieldKit::PrintShape::Full && Gate.Valid())
    {
        // Keep the exact image boundary visible even with the guides hidden.
        // The shutter and O both suppress this entire draw.
        const FLinearColor Mat(.002f,.004f,.004f,.89f);
        const float Right=float(Gate.Left+Gate.Width),Bottom=float(Gate.Top+Gate.Height);
        if (Gate.Left) HUD->DrawRect(Mat,0,0,Gate.Left,H);
        if (Right<W) HUD->DrawRect(Mat,Right,0,W-Right,H);
        if (Gate.Top) HUD->DrawRect(Mat,Gate.Left,0,Gate.Width,Gate.Top);
        if (Bottom<H) HUD->DrawRect(Mat,Gate.Left,Bottom,Gate.Width,H-Bottom);
    }
    if (Quiet) return;
    const auto* Pref=PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>();
    const float Scale=FMath::Min(W/580.f,FMath::Clamp(H/800.f,.85f,2.f)*(Pref ? Pref->Options.Scale*.01f : 1.f));
    auto Text=[&](const FString& Value,float X,float Y)
    {
        auto* Font=GEngine->GetMediumFont();
        const auto Color=Pref && Pref->Options.HighContrast ? FLinearColor::White : FLinearColor(1.f,.86f,.59f);
        HUD->DrawText(Value,FLinearColor::Black,X+1.f,Y+1.f,Font,Scale);
        HUD->DrawText(Value,Color,X,Y,Font,Scale);
    };
    const auto Key=[&](const FKey& Logical,const FKey& Fallback)
    {
        return CoreBindings ? PC->KeyLabel(Logical) : Fallback.GetDisplayName(false).ToString();
    };
    // Measure each row using the font that draws it, including rebound keys.
    // All panels share the clean-view and shutter gates above.
    const float Margin=H*.043f;
    const auto Row=[&](const FString& Label,float Top,bool Accent)
    {
        if (Label.IsEmpty()) return;
        auto* Font=GEngine->GetMediumFont();
        float Width=0,Height=0;
        HUD->GetTextSize(Label,Width,Height,Font,1.f);
        const float K=FMath::Min(Scale*1.2f,(W-2*Margin-32*Scale)/FMath::Max(Width,1.f));
        if (K<=0.f) return;
        const float X=Margin+8*Scale;
        HUD->DrawRect({.009f,.018f,.019f,.88f},X,Top,Width*K+24*Scale,30*Scale);
        if (Accent) HUD->DrawRect({.94f,.69f,.30f,.98f},X,Top,2*Scale,30*Scale);
        const auto Shade=Accent && !(Pref && Pref->Options.HighContrast)
            ? FLinearColor(1.f,.84f,.51f) : FLinearColor::White;
        HUD->DrawText(Label,Shade,X+12*Scale,Top+(30*Scale-Height*K)*.5f,Font,K);
    };
    if (Held || EquipHint)
    {
        const FString Equip=PadHints ? TEXT("D-pad up") : Key(EKeys::B,Definition->Equip);
        const FString Raise=PadHints ? TEXT("LT") : PC->KeyLabel(EKeys::RightMouseButton);
        const auto Prompt=Held ? FString::Printf(TEXT("Field camera     [ %s ]  %s     [ %s ]  Stow"),*Raise,
            Definition->bToggleRaise ? TEXT("Raise") : TEXT("Hold to raise"),*Equip)
            : FString::Printf(TEXT("[ %s ]  Equip field camera"),*Equip);
        Row(Prompt,Margin,true);
    }
    if (Looking() && (!Minimal || ShowReview))
    {
        const FLinearColor Ink(1.f,.86f,.59f,.91f);
        const float X=W*.5f,Y=H*.5f,Pad=H*.043f;
        if (ShowReview)
        {
            if (!ReviewTexture) { Text(TEXT("Opening photograph"),Pad,Pad); return; }
            const auto& Last=LatestPrint.GetValue();
            const float Fit=FMath::Min(.82f*W/Last.Pixels.X,.72f*H/Last.Pixels.Y);
            const bool bShowCentre=!ReviewMarked && InspectCentre && ReviewCentre!=nullptr;
            const int32 CW=bShowCentre ? ReviewCentre->GetSizeX() : 1,CH=bShowCentre ? ReviewCentre->GetSizeY() : 1;
            // Integer bounds and nearest sampling keep each original pixel a 2 by 2 square.
            const int32 Columns=FMath::Min(CW,FMath::Max(1,FMath::FloorToInt(W*.41f)));
            const int32 Lines=FMath::Min(CH,FMath::Max(1,FMath::FloorToInt(H*.36f)));
            const float A=bShowCentre ? 2.f*Columns : Last.Pixels.X*Fit,B=bShowCentre ? 2.f*Lines : Last.Pixels.Y*Fit;
            const float L=FMath::RoundToFloat(X-.5f*A),T=FMath::RoundToFloat(Y-.5f*B-9*Scale);
            const bool Notes=!bShowCentre && !ReviewMarked && T+B+57*Scale<=H-Margin;
            HUD->DrawRect({.012f,.018f,.020f,.92f},L-6*Scale,T-6*Scale,A+12*Scale,B+(Notes ? 57 : 35)*Scale);
            if (bShowCentre)
            {
                // Smaller windows can display only part of the retained tile.
                // Re-centre within it when the tile touched a photo edge.
                int32 StartX=(CW-Columns)/2,StartY=(CH-Lines)/2;
                if (LatestBracket.IsSet())
                {
                    const auto Start=[&](int32 Extent,int32 Stored,int32 Shown,double Offset)
                    {
                        return FieldKit::SubjectRay::DetailStart(Extent,Shown,Last.Pixels.X,Offset)-
                            FieldKit::SubjectRay::DetailStart(Extent,Stored,Last.Pixels.X,Offset);
                    };
                    StartX=Start(Last.Pixels.X,CW,Columns,LatestBracket->X);
                    StartY=Start(Last.Pixels.Y,CH,Lines,LatestBracket->Y);
                }
                HUD->DrawTexture(ReviewCentre,L,T,A,B,float(StartX)/CW,float(StartY)/CH,
                    float(Columns)/CW,float(Lines)/CH,FLinearColor::White,BLEND_Opaque);
            }
            else
                HUD->DrawTexture(ReviewMarked ? ReviewEdges.Get() : ReviewTexture.Get(),L,T,A,B,0,0,1,1,FLinearColor::White,BLEND_Opaque);
            FString Caption=ReviewMarked ? FString(TEXT("Cyan   Strong edges     /     Red   Channel at max")) :
                Last.ManualLight.IsSet() ? FString::Printf(TEXT("%.0f mm    f/%.1f    %s"),Last.Lens.Mm,
                    Last.Lens.FStop,*FFieldPrint::LightLabel(*Last.ManualLight,Last.Lens.Bias)) :
                FString::Printf(TEXT("%.0f mm    f/%.1f    %+.1f EV"),Last.Lens.Mm,Last.Lens.FStop,Last.Lens.Bias);
            if (ReviewCentre && !ReviewMarked)
                Caption+=FString::Printf(TEXT("      [ %s ]  %s"),PadHints ?
                    (bShowCentre ? TEXT("D-pad left") : TEXT("D-pad right")) : (bShowCentre ? TEXT("Wheel down") : TEXT("Wheel up")),
                    bShowCentre ? TEXT("Full photo") : LatestBracket.IsSet() ? TEXT("Subject 2x") : TEXT("Centre 2x"));
            Caption+=FString::Printf(TEXT("      [ %s ]  %s"),PadHints ? TEXT("Y") : *Key(EKeys::I,Definition->LastHistogram),
                ReviewMarked ? (InspectCentre ? TEXT("Detail") : TEXT("Photo")) : TEXT("Edges"));
            Caption+=FString::Printf(TEXT("      [ %s ]  Back"),PadHints ? TEXT("B") : *Key(EKeys::PageUp,Definition->ReviewLast));
            float Width=0,Height=0;
            HUD->GetTextSize(Caption,Width,Height,GEngine->GetMediumFont(),1.f);
            const float K=FMath::Min(Scale,A/FMath::Max(1.f,Width));
            HUD->DrawText(Caption,FLinearColor::White,L,T+B+(29*Scale-Height*K)*.5f,GEngine->GetMediumFont(),K);
            if (Notes)
            {
                // These are the conditions at release, even if the climate has changed since.
                FString Conditions=FString::Printf(TEXT("%s UTC     Focus %s     Bearing %03d°"),
                    *Last.Utc.ToString(TEXT("%Y-%m-%d  %H:%M")),*FFieldPrint::DistanceLabel(Last.Lens,Last.Lens.FocusCm),
                    int32(FMath::RoundToInt(FRotator::ClampAxis(Last.Rotation.Yaw)))%360);
                if (Last.Rain && Last.Wind)
                    Conditions+=FString::Printf(TEXT("     Wind %.1f m/s     Rain intensity %.0f%%"),
                        Last.Wind->Size(),100.*Last.Rain.GetValue());
                HUD->GetTextSize(Conditions,Width,Height,GEngine->GetMediumFont(),1.f);
                const float FitNotes=FMath::Min(Scale,A/FMath::Max(1.f,Width));
                HUD->DrawText(Conditions,Pref && Pref->Options.HighContrast ? FLinearColor::White : Ink,L,T+B+26*Scale+(22*Scale-Height*FitNotes)*.5f,
                    GEngine->GetMediumFont(),FitNotes);
            }
            return;
        }
        auto Stroke=[&](float A,float B,float C,float D,float Alpha=1.f)
        {
            FLinearColor Light=Ink;
            Light.A*=Alpha;
            const float Width=FMath::Max(1.f,Scale);
            const float Left=FMath::Min(A,C)-(A==C ? Width*.5f : 0.f);
            const float Top=FMath::Min(B,D)-(B==D ? Width*.5f : 0.f);
            const float DX=FMath::Max(Width,FMath::Abs(C-A)),DY=FMath::Max(Width,FMath::Abs(D-B));
            HUD->DrawRect({0.f,0.f,0.f,.46f*Alpha},Left-.8f,Top-.8f,DX+1.6f,DY+1.6f);
            HUD->DrawRect(Light,Left,Top,DX,DY);
        };
        // Two small marks indicate a level ray at the centre column.
        // Free Gaze maintains the horizontal FOV for the photographic lens.
        if (Grid && PC->PlayerCameraManager)
        {
            const auto& View=PC->PlayerCameraManager->GetCameraCacheView();
            const double Pitch=FRotator::NormalizeAxis(View.Rotation.Pitch);
            if (FMath::Abs(Pitch)<85. && View.FOV>1. && View.FOV<179.)
            {
                const float Level=Y+X*FMath::Tan(FMath::DegreesToRadians(Pitch))/
                    FMath::Tan(FMath::DegreesToRadians(double(View.FOV)*.5));
                if (Level>Pad && Level<H-Pad-(Display ? 105.f : 75.f)*Scale)
                    for (int Sign : {-1,1})
                    {
                        const float Edge=X+Sign*38*Scale;
                        Stroke(Edge,Level,Edge+Sign*26*Scale,Level);
                        Stroke(Edge,Level-3*Scale,Edge,Level+3*Scale);
                    }
            }
        }
        if (Grid) for (int I=1;I<=2;++I)
        {
            const float Col=Gate.Left+Gate.Width*I/3.f,Line=Gate.Top+Gate.Height*I/3.f;
            Stroke(Col,Gate.Top,Col,Gate.Top+Gate.Height,.42f);
            Stroke(Gate.Left,Line,Gate.Left+Gate.Width,Line,.42f);
        }
        const auto Mark=PresentedMark(*PC,Canvas->SizeX,Canvas->SizeY);
        const bool Following=Mark.IsSet();
        const bool Searching=!Following && TrackedWorld.IsValid() && !FocusHold.IsValid() && !ManualFocus;
        const float SubjectX=Following ? X+float(Mark->X)*W : X;
        const float SubjectY=Following ? Y+float(Mark->Y)*W : Y;
        for (int I : {-1,1}) for (int J : {-1,1})
        {
            const bool Locked=FocusHold.IsValid();
            const float A=SubjectX+I*(Locked ? 9 : 12)*Scale,B=SubjectY+J*(Locked ? 7 : 9)*Scale;
            if (!Searching)
            {
                Stroke(A,B,A-I*(Locked ? 9 : 5)*Scale,B);
                Stroke(A,B,A,B-J*(Locked ? 7 : 4)*Scale);
            }
            if (!Display)
            {
                const float C=Gate.Left+Gate.Width*.5f+I*(Gate.Width*.5f-Pad);
                const float D=Gate.Top+Gate.Height*.5f+J*(Gate.Height*.5f-Pad);
                Stroke(C,D,C-I*Pad,D); Stroke(C,D,C,D-J*Pad);
            }
        }
        if (ShowHistogram && LatestPrint.IsSet() && LatestPrint->Histogram.Peak && W>=480 && H>=270)
        {
            const auto& Graph=LatestPrint->Histogram;
            const float Unit=FMath::Min(Scale,H/330.f);
            const float Left=W-Pad-205.f*Unit,Top=Pad+10.f*Unit;
            HUD->DrawRect({.012f,.018f,.020f,.78f},Left,Top,198.f*Unit,107.f*Unit);
            Text(TEXT("Last photo   /   Luma"),Left+10.f*Unit,Top+5.f*Unit);
            for (int32 I=0; I<Graph.Count; ++I)
            {
                const float Bar=49.f*Unit*float(Graph.Bins[I])/Graph.Peak;
                if (Bar>0.f) HUD->DrawRect(Ink,Left+(11.f+2.75f*I)*Unit,Top+77.f*Unit-Bar,2.75f*Unit,Bar);
            }
            const auto Saturation=FString::Printf(TEXT("Channel at max   %.2f%%"),100.*Graph.Saturated/Graph.Pixels);
            Text(Saturation,Left+10.f*Unit,Top+81.f*Unit);
        }
        const FString WB=Lens.Kelvin ? FString::Printf(TEXT("%d K"),Lens.Kelvin) : TEXT("Scene WB");
        const auto& D=*Definition;
        const bool Tracking=D.bAllowAutofocus && !ManualFocus;
        const TCHAR* Mode=!Tracking ? TEXT("Manual") : FocusHold.IsValid() ? TEXT("AF locked") :
            Following ? TEXT("Auto  /  Subject") : Searching ? TEXT("Auto  /  Searching") : EyeChoice!=INDEX_NONE ? TEXT("Auto  /  Eye") :
            DistantFocus ? TEXT("Auto  /  Distant") : TEXT("Auto  /  Centre");
        const auto Range=Lens.FocusRange();
        FString Distance=FFieldPrint::DistanceLabel(Lens,Lens.FocusCm);
        if (ManualFocus && !PadHints)
        {
            using Cue=FieldKit::Optics::Correction;
            const Cue Hint=RingAssist(*PC,Now);
            if (Hint!=Cue::None)
            {
                const bool Near=Hint==Cue::Nearer || Hint==Cue::FineNearer;
                const bool Fine=Hint==Cue::FineNearer || Hint==Cue::FineFarther;
                const FString Button=Near ? Key(EKeys::Z,D.Nearer) : Key(EKeys::X,D.Farther);
                Distance+=FString::Printf(TEXT("    Centre   [ %s%s ]  %s"),
                    Fine ? TEXT("L Ctrl + ") : TEXT(""),*Button,Near ? TEXT("Nearer") : TEXT("Farther"));
            }
        }
        const float Base=H-Pad-40*Scale;
        if (Display==1 && !PadHints)
        {
            const FString Lock=D.bAllowAutofocus ?
                FString::Printf(TEXT("[ %s %s ]  %s     "),FocusHold.IsValid() ? TEXT("Release") : TEXT("Hold"),
                    *Key(EKeys::F,D.Focus),FocusHold.IsValid() ? TEXT("Track focus") : TEXT("Lock focus")) : FString();
            Row(FString::Printf(TEXT("%s[ L Ctrl + %s / %s ]  Fine focus     Hold to turn ring"),
                *Lock,*Key(EKeys::Z,D.Nearer),*Key(EKeys::X,D.Farther)),Base-96*Scale,false);
        }
        FString Reading;
        if (ManualExposure)
        {
            const bool Confirmed=PC->PlayerCameraManager &&
                LightMatches(PC->PlayerCameraManager->GetCameraCacheView().PostProcessSettings);
            const FString Light=Confirmed ? FFieldPrint::LightLabel(LightDials,Lens.Bias) : FString(TEXT("Setting exposure"));
            Reading=FString::Printf(TEXT("%s    %s       %.0f mm     f/%.1f     M   %s     %s"),
                Mode,*Distance,Lens.Mm,Lens.FStop,*Light,*WB);
        }
        else Reading=FString::Printf(TEXT("%s    %s       %.0f mm     f/%.1f     %+.1f EV     %s"),
            Mode,*Distance,Lens.Mm,Lens.FStop,Lens.Bias,*WB);
        if (Display==1)
        {
            const FString FarLimit=Range.FarCm>0. ? FFieldPrint::DistanceLabel(Lens,Range.FarCm) : FString(TEXT("infinity"));
            Reading+=FString::Printf(TEXT("      Est. depth   %s to %s"),*FFieldPrint::DistanceLabel(Lens,Range.NearCm),*FarLimit);
        }
        if (PrintFormat!=FieldKit::PrintShape::Full)
            Reading+=FString::Printf(TEXT("     %s"),FieldFormatName(PrintFormat));
        Row(Reading,Base-(Display==0 ? 32.f : 64.f)*Scale,true);
        if (!Display)
        {
            const FString AF=!D.bAllowAutofocus ? FString() : FString::Printf(TEXT("[ %s ]  %s      "),
                PadHints ? TEXT("X") : *Key(EKeys::F,D.Focus),FocusHold.IsValid() ? TEXT("Release to track") : Tracking ? TEXT("Hold to lock") : TEXT("Auto focus"));
            const FString Adjust=PadHints ? TEXT("[ D-pad L/R ]  Zoom") :
                FString::Printf(TEXT("[ Wheel ]  Zoom      [ %s / %s ]  Near / Far"),*Key(EKeys::Z,D.Nearer),*Key(EKeys::X,D.Farther));
            const FString Guide=FString::Printf(TEXT("[ %s ]  Shoot      %s%s      %s[ %s ]  Lower      [ %s ]  More"),
                PadHints ? TEXT("RT") : *Key(EKeys::LeftMouseButton,D.Shutter),*AF,*Adjust,
                D.bToggleRaise ? TEXT("") : TEXT("Release "),PadHints ? TEXT("LT") : *PC->KeyLabel(EKeys::RightMouseButton),
                PadHints ? TEXT("Y") : *Key(EKeys::Tab,D.Display));
            Row(Guide,Base,false);
        }
        else
        {
            if constexpr (FieldKit::SupportsPrintGate<AHorizonController,FIntRect>)
            {
                const FString ChangeFormat=PadHints ? FString(TEXT("[ LB + Y ]  Photo format")) :
                    FString::Printf(TEXT("[ L Ctrl + %s ]  Photo format"),*Key(EKeys::Tab,D.Display));
                Row(ChangeFormat,Base-(HasLightDials() ? 160.f : 128.f)*Scale,false);
            }
            if (HasLightDials())
            {
                const FString Toggle=PadHints ? FString(TEXT("RB + Y")) :
                    FString::Printf(TEXT("R Shift + %s"),*Key(EKeys::Tab,D.Display));
                FString Change=TEXT("Manual exposure");
                if (ManualExposure)
                    Change=PadHints ? FString(TEXT("Auto exposure     [ LB + RB + D-pad L/R ]  ISO")) :
                        FString::Printf(TEXT("Auto exposure     [ R Shift + %s / %s ]  Slower / Faster     [ L Ctrl + R Shift + Wheel ]  ISO"),
                            *Key(EKeys::Z,D.Nearer),*Key(EKeys::X,D.Farther));
                Row(FString::Printf(TEXT("[ %s ]  %s"),*Toggle,*Change),Base-128*Scale,false);
            }
            if (PadHints)
            {
                Row(ManualExposure ? TEXT("[ LB / RB + D-pad L/R ]  Aperture / Shutter     [ D-pad down ]  Sound") :
                    TEXT("[ LB / RB + D-pad L/R ]  Aperture / Exposure     [ D-pad down ]  Sound"),Base-32*Scale,false);
                Row(TEXT("[ Right stick ]  Last photo      [ Y ]  Hide guides      [ Y again ]  Show guides"),Base,false);
            }
            else
            {
                Row(FString::Printf(TEXT("[ L Ctrl + Wheel ]  Aperture      [ R Shift + Wheel ]  Exposure      [ %s ]  White balance"),
                    *Key(EKeys::End,D.WhiteBalance)),Base-32*Scale,false);
                Row(FString::Printf(TEXT("[ %s ]  Last photo      [ %s ]  Histogram      [ %s ]  Grid      [ %s ]  Reset      [ %s ]  Hide guides"),
                    *Key(EKeys::PageUp,D.ReviewLast),*Key(EKeys::I,D.LastHistogram),
                    *PC->KeyLabel(EKeys::Insert),*Key(EKeys::Home,D.Reset),*Key(EKeys::Tab,D.Display)),Base,false);
            }
        }
    }
    if (MessageUntil>Now) Row(Message,Margin+(Held || EquipHint ? 32*Scale : 0.f),true);
}
