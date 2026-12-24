#include "KestrelPractice.h"
#include "LaunchSurvey.h"
#include "ExpeditionRoute.h"
#include "LandingCorridor.h"
#if UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "../Atmosphere/LivingField.h"
#include "../Equipment/FieldCamera.h"
#include "../Equipment/BodyMount.h"
#include "../UI/WayfinderHUD.h"
#include "../UI/WayfinderPreferences.h"
#include "Containers/Ticker.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "InputKeyEventArgs.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "GameFramework/Character.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/WorldSettings.h"
#include "UnrealClient.h"
#include "Async/Async.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
namespace {
struct FPracticeFlightProbe
{
    TWeakObjectPtr<AHorizonController> PC;
    TWeakObjectPtr<AWayfinderHUD> HUD;
    TWeakObjectPtr<UKestrelPractice> Practice;
    double Start=FPlatformTime::Seconds(),StepAt=0,MaxLift=0;
    int Stage=0,MotionShots=0;double LastMotionAt=0;
    FVector Launch=FVector::ZeroVector;
    bool LowJump=false,LowJumpAir=false,LowJumpLoaded=false,LowJumpReleased=false,LowJumpLanded=false;
    double LowJumpPeak=0,LowJumpOpen=0,LowJumpLandingAt=0;
    FString Dir,Root,Signal;
    bool CollisionProbe=false,CollisionPlaced=false;double CollisionStart=0.;TWeakObjectPtr<AActor> ThinObstacle;
    bool SwoopTrial=false,HighDiveTrial=false,SwoopDiveReleased=false,SwoopDivePressed=false,SwoopInput=false,SwoopReleased=false,SwoopTrimReleased=false;double SwoopDiveReleaseAt=0.;double SwoopStart=0.,SwoopStartSpeed=0.,SwoopLowZ=0.,SwoopRise=0.,SwoopClimb=0.,SwoopMinSpeed=1.e9,SwoopRetainedRise=0.,SwoopRetainedSpeed=0.;
    bool CalmCruise=false,NeutralCruise=false,Cruise=false,CruiseWing=false,CruiseAir=false,FlareProbe=false,FlareRequested=false,FlareSeen=false,BankProbe=false;
    double CalmPeakVertical=0.;int32 CalmSamples=0,FlareOrdinal=0;
    double HitchRequest=0.;bool HitchInjected=false,HitchRecovered=false;
    int CruiseDivePhase=0;double CruiseDiveAt=0.,CruiseDivePitch=0.;
    bool PlayerBankProbe=false;double PlayerRiskSeconds=0.,PlayerBankWitnessLast=0.,PlayerBankMinSpeed=1.e9;int BankPhase=0;bool CenterChecked=false,HandlingMenuDone=false;double ReleaseBank=0.;double BankStart=0,InitialBankYaw=0,MaxYawChange=0,MaxHeadingError=0,MaxNormalError=0,MaxAnchorGap=0;
    double RightBank=0,LeftBank=0,ProbeWarmAt=0,DeckWarmAt=0,LeftStartYaw=0,RightYawChange=0,LeftYawChange=0;
    bool Wearable=false,WearSample=false,MouseProbe=false,Natural=false,AirSurvey=false,CanopySurvey=false,CanopyRequested=false,CanopyReturned=false,CueSurvey=false,LivingSoar=false,ThermalTrial=false,SustainTrial=false,OrbitTrial=false;
    double WearStart=0,WearMotion=0,WearSpeed=0,WalkMotion=0,RunMotion=0,CameraMotion=0,WinchMotion=0,CrouchReadyAt=0.;
    FVector WearReference{},WearOrigin{};
    FTransform WearReferenceMount=FTransform::Identity;
    TArray<FVector> WearStrapReference;double WearStrapMotion=0.,WalkStrapMotion=0.,RunStrapMotion=0.,CrouchStrapMotion=0.,CrouchMountMotion=0.;
    bool AltitudeGroundSeen=false,AltitudeAirSeen=false;
    bool CheckAltitude(ACharacter* C,bool Air){
        double Displayed=0.;
        if(!HUD->ProbeAltitude(Displayed))return false;
        AIsland* Land=nullptr;for(TActorIterator<AIsland> It(C->GetWorld());It;++It)if(It->Ready){Land=*It;break;}
        if(!Land)return false;
        const double Expected=(C->GetActorLocation().Z-Land->GetActorLocation().Z-C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight())*.01;
        if(FMath::Abs(Displayed-Expected)>3.)return false;
        bool& Seen=Air?AltitudeAirSeen:AltitudeGroundSeen;
        if(!Seen)UE_LOG(LogTemp,Display,TEXT("WAYFINDER_ALTITUDE PASS air=%d rendered_m=%.2f expected_m=%.2f"),Air,Displayed,Expected);
        Seen=true;return true;
    }
    void BeginWear(ACharacter& C,int Next){Stage=Next;WearStart=C.GetWorld()->GetTimeSeconds();WearSample=false;WearMotion=WearSpeed=WearStrapMotion=0.;WearStrapReference.Reset();WearOrigin=C.GetActorLocation();}
    bool TickWear(ACharacter* C){
        const double T=C->GetWorld()->GetTimeSeconds(),Elapsed=T-WearStart;
        auto* Camera=C->FindComponentByClass<UFieldCamera>();
        const auto W=PC->BoundKey(EKeys::W),Sprint=PC->BoundKey(EKeys::LeftShift);
        const auto Capture=[](const TCHAR* Name){if(!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false,false);};
        if(Stage==30||Stage==31||Stage==39){
            FTransform Mount,Expected;if(!Practice->ProbeWornMount(Mount)||!BodyMount::Delta(*C,TEXT("spine_03"),Expected))return End(false,TEXT("missing fitted glider torso"));
            if(FVector::Dist(Mount.GetLocation(),Expected.GetLocation())>15.)return End(false,TEXT("glider detached from moving spine"));
            if(!WearSample){WearReferenceMount=Mount;WearSample=true;}
            WearMotion=FMath::Max(WearMotion,FVector::Dist(Mount.GetLocation(),WearReferenceMount.GetLocation())+FMath::RadiansToDegrees(Mount.GetRotation().AngularDistance(WearReferenceMount.GetRotation()))*.5);
            WearSpeed=FMath::Max(WearSpeed,C->GetVelocity().Size2D());
            TArray<FVector> Strap;
            if(!Practice->ProbeStrapVertices(Strap))return End(false,TEXT("missing actual four-strap mesh"));
            if(WearStrapReference.IsEmpty())WearStrapReference=Strap;
            if(Strap.Num()!=WearStrapReference.Num())return End(false,TEXT("strap topology changed in motion"));
            for(int32 I=0;I<Strap.Num();++I)WearStrapMotion=FMath::Max(WearStrapMotion,FVector::Dist(Strap[I],WearStrapReference[I]));
            if(Elapsed<1.35)return true;
            UE_LOG(LogTemp,Display,TEXT("KESTREL_WEARABLE_STAGE stage=%d strap_cm=%.3f mount=%.3f speed=%.2f distance=%.2f crouched=%d"),Stage,WearStrapMotion,WearMotion,WearSpeed,FVector::Dist(C->GetActorLocation(),WearOrigin),int(C->bIsCrouched));
            if(WearStrapMotion<.35||WearStrapMotion>80.)return End(false,TEXT("strap mesh rigid or unstable against animated body"));
            if(WearMotion<.5||WearSpeed<(Stage==30?120.:Stage==31?400.:65.)||FVector::Dist(C->GetActorLocation(),WearOrigin)<50.)return End(false,TEXT("real walk/run did not animate worn glider"));
            if(Stage==30){WalkMotion=WearMotion;WalkStrapMotion=WearStrapMotion;Capture(TEXT("KestrelWearableWalk.png"));PressThroughViewport(Sprint,false);BeginWear(*C,31);return true;}
            if(Stage==31){RunMotion=WearMotion;RunStrapMotion=WearStrapMotion;Capture(TEXT("KestrelWearableRun.png"));ReleaseKey(W);ReleaseKey(Sprint);CrouchReadyAt=0.;BeginWear(*C,38);return true;}
            if(!C->bIsCrouched)return End(false,TEXT("crouched walk stood up unexpectedly"));
            CrouchMountMotion=WearMotion;CrouchStrapMotion=WearStrapMotion;Capture(TEXT("KestrelWearableCrouch.png"));ReleaseKey(W);PressThroughViewport(PC->BoundKey(EKeys::C));BeginWear(*C,32);return true;
        }
        if(Stage==38){
            if(Elapsed<.35)return true;
            if(!WearSample){PressThroughViewport(PC->BoundKey(EKeys::C));WearSample=true;}
            if(!C->bIsCrouched){if(Elapsed>3.)return End(false,TEXT("ordinary viewport crouch refused"));return true;}
            if(CrouchReadyAt==0.)CrouchReadyAt=T;
            // The authored stance takes 220 ms to settle. Measure the gait
            // after the actual crouch pose has been reached, not during it.
            if(T-CrouchReadyAt<.4)return true;
            Capture(TEXT("KestrelWearableCrouchReady.png"));
            PressThroughViewport(W,false);BeginWear(*C,39);return true;
        }
        if(Stage==32){
            if(C->bIsCrouched){if(Elapsed>3.)return End(false,TEXT("ordinary viewport stand refused"));return true;}
            if(Elapsed<.35)return true;
            if(!PressThroughViewport(PC->BoundKey(EKeys::F3))||Practice->Armed())return End(false,TEXT("wearable stow on ground"));
            PressThroughViewport(PC->BoundKey(EKeys::B));BeginWear(*C,33);return true;
        }
        if(Stage==33){
            FVector Left,Right;float Weight=0;
            if(!Camera||!Camera->GripTargets(Left,Right,Weight)){if(Elapsed>4.)return End(false,TEXT("camera did not equip"));return true;}
            PressThroughViewport(W,false);BeginWear(*C,34);return true;
        }
        if(Stage==34||Stage==36){
            CheckAltitude(C,false);
            FVector Left,Right;float Weight=0;TOptional<FQuat> Retained;
            const bool Ready=Stage==34?Camera&&Camera->GripTargets(Left,Right,Weight):PC->GrappleGrip(Left,Right,Retained);
            if(!Ready)return End(false,TEXT("equipped tool grip disappeared while walking"));
            const auto Local=C->GetActorTransform().InverseTransformPosition((Left+Right)*.5);
            if(!WearSample){WearReference=Local;WearSample=true;}
            WearMotion=FMath::Max(WearMotion,FVector::Dist(Local,WearReference));WearSpeed=FMath::Max(WearSpeed,C->GetVelocity().Size2D());
            if(Elapsed<1.6)return true;
            if(WearMotion<.35||WearSpeed<120.||FVector::Dist(C->GetActorLocation(),WearOrigin)<50.)return End(false,TEXT("equipped tool did not move relative to capsule"));
            ReleaseKey(W);
            if(Stage==34){CameraMotion=WearMotion;Capture(TEXT("KestrelWearableCamera.png"));PressThroughViewport(PC->BoundKey(EKeys::B));BeginWear(*C,35);return true;}
            WinchMotion=WearMotion;Capture(TEXT("KestrelWearableWinch.png"));BeginWear(*C,37);return true;
        }
        if(Stage==35){
            if(Camera&&Camera->CameraPhase()!=0){if(Elapsed>4.)return End(false,TEXT("camera did not stow"));return true;}
            if(!WearSample){PressThroughViewport(PC->BoundKey(EKeys::Six));WearSample=true;}
            if(!PC->GrappleInHand()){if(Elapsed>4.)return End(false,TEXT("winch did not equip"));return true;}
            PressThroughViewport(W,false);BeginWear(*C,36);return true;
        }
        if(Stage==37&&Elapsed>.35){
            if(!AltitudeGroundSeen)return End(false,TEXT("altitude did not render during ordinary walk with glider stowed"));
            PressThroughViewport(PC->BoundKey(EKeys::Six));
            UE_LOG(LogTemp,Display,TEXT("KESTREL_WEARABLE PASS ground walk mount motion=%.3f run=%.3f camera_grip_cm=%.3f winch_grip_cm=%.3f strap_walk_cm=%.3f strap_run_cm=%.3f crouch_mount_cm=%.3f crouch_strap_cm=%.3f"),WalkMotion,RunMotion,CameraMotion,WinchMotion,WalkStrapMotion,RunStrapMotion,CrouchMountMotion,CrouchStrapMotion);
            return End(true,TEXT("actual normal equipment walk/run and both body-following tools"));
        }
        return true;
    }

    bool BaseOrient=false,BaseDesired=false,BaseYaw=false,BasePitch=false,BaseRoll=false;
    FTransform BaseMesh=FTransform::Identity;
    bool CarrierAligned(){
        const double Heading=Practice->PilotHeadingErrorDegrees(),Normal=Practice->PilotNormalErrorDegrees(),Anchor=Practice->PilotAnchorGapCm();
        MaxHeadingError=FMath::Max(MaxHeadingError,Heading);MaxNormalError=FMath::Max(MaxNormalError,Normal);MaxAnchorGap=FMath::Max(MaxAnchorGap,Anchor);
        const bool Aligned=Heading<=.5&&Normal<=.5&&Anchor<=1.;
        if(!Aligned)UE_LOG(LogTemp,Error,TEXT("KESTREL_CARRIER_GAP heading_deg=%.6f normal_deg=%.6f anchor_cm=%.6f rear_cm=%.6f open=%.3f"),Heading,Normal,Anchor,Practice->RearLinkGapCm(),Practice->OpenFraction());
        return Aligned;
    }
    bool Restored(ACharacter* C){
        const auto* M=C->GetCharacterMovement();
        const bool Mesh=C->GetMesh()&&C->GetMesh()->GetRelativeTransform().Equals(BaseMesh,.01);
        const bool Orient=M->bOrientRotationToMovement==BaseOrient,Desired=M->bUseControllerDesiredRotation==BaseDesired,Yaw=C->bUseControllerRotationYaw==BaseYaw,Pitch=C->bUseControllerRotationPitch==BasePitch,Roll=C->bUseControllerRotationRoll==BaseRoll;
        UE_LOG(LogTemp,Display,TEXT("KESTREL_CARRIER_RESTORE mesh=%d orient=%d desired=%d yaw=%d pitch=%d roll=%d"),int(Mesh),int(Orient),int(Desired),int(Yaw),int(Pitch),int(Roll));
        const bool Volume=M&&M->UpdatedComponent&&M->UpdatedComponent->GetPhysicsVolume()==C->GetWorld()->GetDefaultPhysicsVolume();
        UE_LOG(LogTemp,Display,TEXT("KESTREL_VOLUME_RESTORE default_volume=%d"),int(Volume));
        return Mesh&&Orient&&Desired&&Yaw&&Pitch&&Roll&&Volume;
    }
    double MaxVisibleFlap=0,MinVisibleFlap=0,MaxSpinePitch=0,MinSignedPitch=9.,MaxSignedPitch=-9.,FlareInputAt=0,FlareArmZ=0,MaxFlareRise=0,MinFlareSpeed=1e9;
    FVector LastAirVelocity=FVector::ZeroVector;
    double TouchdownVz=0,TouchdownNormal=0;
    FVector CourseStart{},CourseHeading{},CourseTakeoff{},CourseDeckCenter{};
    TWeakObjectPtr<AActor> LaunchPlatform;
    TWeakObjectPtr<AIsland> CourseIsland;
    float NormalAirControl=0,NormalFallBrake=0,NormalFallFriction=0;
    double CruiseStart=0,AirStart=0,CruiseLast=0,StableSeconds=0,LoadedSeconds=0,BaseRange=0,BaseTime=0,BaseLaunchSpeed=0,FlightLaunchSpeed=0;
    double CourseMaxPitch=0,CourseMaxLift=0,CourseLastLog=0,LastCruiseShot=0,MaxGroundYawError=0.;int GroundYawSamples=0;
    int CruiseShots=0;uint32 CruiseRecoverySerial=0;
    bool CruiseWarmCaptureRequested=false,CruiseWarmCaptureDone=false;double CruiseWarmCaptureAt=0.;
    FDelegateHandle CruiseCaptureHandle;
    TFuture<bool> CruiseCaptureWrite;
    bool CruiseCaptureFailed=false,CruiseCaptureReceived=false;
    bool CaptureIdle(){
        if(CruiseCaptureReceived&&CruiseCaptureHandle.IsValid()){UGameViewportClient::OnScreenshotCaptured().Remove(CruiseCaptureHandle);CruiseCaptureHandle.Reset();CruiseCaptureReceived=false;}
        if(CruiseCaptureWrite.IsValid()&&CruiseCaptureWrite.IsReady()){
            if(!CruiseCaptureWrite.Get())CruiseCaptureFailed=true;
            CruiseCaptureWrite=TFuture<bool>();
        }
        return !CruiseCaptureHandle.IsValid()&&!CruiseCaptureWrite.IsValid()&&!FScreenshotRequest::IsScreenshotRequested();
    }
    // Only this private probe intercepts a screenshot it requests. Preserve
    // the actual rendered pixels; move PNG compression/disk I/O off the game
    // thread, and require every asynchronous write to finish before PASS.
    bool RequestCruiseCapture(const FString& Path){
        if(!CaptureIdle()||CruiseCaptureFailed)return false;
        auto& OnCapture=UGameViewportClient::OnScreenshotCaptured();
        if(OnCapture.IsBound())return false;
        const double RequestedAt=FPlatformTime::Seconds();
        CruiseCaptureHandle=OnCapture.AddLambda([this,Path,RequestedAt](int32 W,int32 H,const TArray<FColor>& Pixels){
            if(CruiseCaptureReceived)return;CruiseCaptureReceived=true;
            UE_LOG(LogTemp,Display,TEXT("KESTREL_CAPTURE_READBACK wall_ms=%.2f size=%dx%d"),(FPlatformTime::Seconds()-RequestedAt)*1000.,W,H);
            if(W<=0||H<=0||int64(W)*H!=Pixels.Num()){CruiseCaptureFailed=true;return;}
            TArray<FColor> Copy=Pixels;
            CruiseCaptureWrite=Async(EAsyncExecution::ThreadPool,[Path,W,H,Copy=MoveTemp(Copy)]() mutable {
                TArray64<uint8> Png;FImageUtils::PNGCompressImageArray(W,H,TArrayView64<const FColor>(Copy.GetData(),Copy.Num()),Png);
                const bool Saved=Png.Num()>0&&FFileHelper::SaveArrayToFile(Png,*Path);
                UE_LOG(LogTemp,Display,TEXT("KESTREL_CAPTURE_WRITE %s %s"),Saved?TEXT("PASS"):TEXT("FAIL"),*FPaths::GetCleanFilename(Path));
                return Saved;
            });
        });
        FScreenshotRequest::RequestScreenshot(Path,false,false,false);
        return true;
    }

    void ReleaseKey(FKey Key){
        auto* V=PC->GetGameInstance()->GetGameViewportClient();
        const auto D=IPlatformInputDeviceMapper::Get().GetPrimaryInputDeviceForUser(PC->GetLocalPlayer()->GetPlatformUserId());
        V->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Released,0.f,-1,D,false,V->Viewport));
    }
    TArray<Kestrel::LaunchCandidate> NaturalSites;
    bool Expedition=false,ExpeditionTurn=false,ExpeditionTurnStarted=false,ExpeditionTurnDone=false;
    TArray<FVector> WalkRoute;int32 WalkIndex=1,WalkReplans=0;double WalkAt=0.,WalkDistance=0.;FVector WalkLast{};
    double ExpeditionYaw=0.;
    int NaturalIndex=-1,NaturalTrials=0;
    uint32 NaturalRecoverySerial=0;
    int32 SoarArm=0;double SoarEpoch=0.;bool SoarExitCommand=false;int32 SoarExitBank=0;
    bool StallTrial=false,StallTurn=false,StallWReleased=false,StallBankStarted=false,StallBankReleased=false; double StallAfterRelease=0.,StallZero=0.,StallWorstAlpha=0.,StallBankPeak=0.,StallRecoveryPeak=0.;
    bool CircleInput=false,CircleReleased=false;double CircleYaw=0.,CircleLastYaw=0.,CircleLostSeconds=0.,CircleTargetRadius=0.,CircleGuideAt=0.;
    uint64 CircleCoreId=0;int32 CircleDirection=1,CircleBankInput=0;FVector CircleCenter{};
    struct SoarMetrics {double HeightAt6=-1e6,Time=0.,Loaded=0.,Range=0.,MaxLiftAir=0.,MinLiftAir=0.,LoadedStartHeight=0.,LoadedStartSpeed=0.,HeightAfter10=-1e6,SpeedAfter10=0.,ThermalSeconds=0.,PeakThermal=0.,CircleDegrees=0.,CircleCoreSeconds=0.;uint64 ThermalId=0;bool SawLoaded=false,LeftThermal=false;};
    std::array<SoarMetrics,4> Soar{};

    FVector NaturalStart{},NaturalJump{},NaturalDeparture{};
    double NaturalTime=0.,NaturalLoaded=0.,NaturalLast=0.;
    double ThermalOpportunity(const Kestrel::LaunchCandidate& R,AIsland* Land,double& Epoch){
        double best=0.;Epoch=0.;const auto Pose=Land->GetActorTransform();
        // Controlled solar forcing and initial atmospheric time, real terrain
        // and deterministic field; do not inject an updraft or move a column.
        for(double time:{120.,180.,240.,300.,360.,420.,480.,540.,600.,660.,720.})for(double d:{8.,12.,16.,25.,35.,45.,55.,65.,85.}){
            if(!OrbitTrial&&(time==180.||time==300.||time==420.||time==540.||time>600.||d==8.||d==16.||d==35.||d==55.||d==85.))continue;
            const auto local=R.Jump+R.Heading*d;
            FVector pos=Pose.TransformPosition(FVector(local.x*100.,local.y*100.,(R.Jump.z+5.-.08*d)*100.));
            auto c=Land->SampleEnvironment(pos);if(!c.bValid)continue;
            c.ServerSeconds=time+d/12.;c.Wind=Land->WindAt(c.ServerSeconds);c.Gust=Land->GustAt(pos,c.ServerSeconds);c.Climate.Elevation=90.f;c.Climate.CloudCover=-1.f;c.Rain=0.;c.Wetness=0.;
            const auto Air=Land->SampleAtmosphere(pos,c);if(!Air.Valid)continue;
            double Score=Air.ThermalMs;
            if(OrbitTrial){if(!Air.PrimaryThermalId||Air.PrimaryThermalRadiusM<26.||Air.ThermalMs<.35)continue;
                const double Dist=std::hypot(pos.X*.01-Air.PrimaryThermalCenterM.x,pos.Y*.01-Air.PrimaryThermalCenterM.y);
                Score=Air.ThermalMs*(1.+std::max(0.,1.-Dist/Air.PrimaryThermalRadiusM))+.015*Air.PrimaryThermalRadiusM;
            }
            if(Score>best){best=Score;Epoch=time;}
        }
        return best;
    }
    Kestrel::ExpeditionRoute NativeExpeditionPath(ACharacter* C,AIsland* Land,Kestrel::Vec Origin,Kestrel::Vec Goal){
        const auto& Pose=Land->GetActorTransform();const double Half=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),Radius=C->GetCapsuleComponent()->GetScaledCapsuleRadius();
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(KestrelExpeditionWalk),false,C);
        const auto Sample=[&](Kestrel::Vec P){
            FVector World=Pose.TransformPosition(FVector(P.x*100.,P.y*100.,0.));FVector Normal;const auto S=Land->SampleContact(World,&Normal);
            if(!S.bValid)return Kestrel::LaunchGround{};
            const bool Dry=!S.Water.Valid||S.Water.SurfaceZ<=S.FloorZ+10.;
            World.Z=S.FloorZ+Half+12.;const bool Clear=!C->GetWorld()->OverlapBlockingTestByChannel(World,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Radius+8.,FMath::Max(Radius+8.,Half-2.)),Params);
            return Kestrel::LaunchGround{true,Dry,Normal.Z>=.76&&Clear,(S.FloorZ-Land->GetActorLocation().Z)*.01};
        };
        return Kestrel::FindExpeditionRoute(Origin,Goal,Sample);
    }
    bool SetupNatural(ACharacter* C,AIsland* Island){
        CourseIsland=Island;
        const auto From=Island->GetActorLocation();
        const auto Air=Island->SampleEnvironment(C->GetActorLocation());
        const auto LocalWind=Island->GetActorTransform().InverseTransformVectorNoScale(FVector(Air.Wind,0.));
        const Kestrel::Vec Wind{LocalWind.X,LocalWind.Y,0.};
        const double Radius=FMath::Clamp(double(Island->Recipe.Radius),256.,1024.);
        const auto Local=[&](Kestrel::Vec P){return Island->GetActorTransform().TransformPosition(FVector(P.x*100.,P.y*100.,0.));};
        const auto Floor=[&](Kestrel::Vec P,double& H){double Cm=0.;if(!Island->FloorAt(Local(P),Cm))return false;H=Cm*.01;return true;};
        const auto Sample=[&](Kestrel::Vec P){
            FVector Normal;const auto S=Island->SampleContact(Local(P),&Normal);
            return Kestrel::LaunchGround{S.bValid,S.bValid&&(!S.Water.Valid||S.Water.SurfaceZ<=S.FloorZ+10.),S.bValid&&Normal.Z>=.76,(S.FloorZ-From.Z)*.01};
        };
        // Bounded deterministic coarse search. Real triangular floors first;
        // only promising candidates get expensive environmental checks.
        const double Extent=FMath::Min(420.,Radius*.74);
        const double Step=FMath::Max(16.,Extent/18.);
        for(double X=-Extent;X<=Extent;X+=Step)for(double Y=-Extent;Y<=Extent;Y+=Step){
            if(std::hypot(X,Y)>Extent)continue;
            const Kestrel::Vec StartPoint{X,Y,0.};double First=0.;
            if(!Floor(StartPoint,First)||First<12.)continue;
            for(int I=0;I<16;++I){
                const double Yaw=I*Kestrel::Pi/8.;
                const Kestrel::Vec Heading{std::cos(Yaw),std::sin(Yaw),0.};double Jump=0.,Ten=0.,Far=0.;
                if(!Floor(StartPoint+Heading*8.,Jump)||!Floor(StartPoint+Heading*18.,Ten)||!Floor(StartPoint+Heading*33.,Far)||
                   std::abs(Jump-First)>4.8||Jump-Ten<3.||Jump-Far<8.)continue;
                const auto R=Kestrel::SurveyLaunch(StartPoint,Yaw,Wind,Sample);
                if(R.Valid)NaturalSites.Add(R);
            }
        }
        NaturalSites.Sort([](const auto& A,const auto& B){return A.Score>B.Score;});
        if(LivingSoar){
            if(!ThermalTrial){
                // The 237 headwind launch gained 15.704 m in six seconds from
                // actual vertical air, but reversing it became a tailwind
                // launch below usable airspeed. Compare along the ridge with
                // mostly crosswind so both wind directions can load the wing.
                const double MaxAlong=FMath::Max(1.5,Wind.Length()*.35);
                NaturalSites.RemoveAll([&](const auto& R){return FMath::Abs(R.Heading.Dot(Wind))>MaxAlong;});
            }
            // Rank only a bounded set of already walkable, dry surveyed routes
            // by real broad-flow opportunities, not by a synthetic lift value.
            const int32 Count=FMath::Min(ThermalTrial&&!OrbitTrial?40:80,NaturalSites.Num());
            if(NaturalSites.Num()>Count)NaturalSites.SetNum(Count);
            for(auto& R:NaturalSites){double lift=0.;int32 known=0;for(double d:{12.,30.,50.,75.}){
                const auto at=R.Jump+R.Heading*d;FVector pos=Local(at);pos.Z=From.Z+(R.Jump.z+8.-.10*d)*100.;
                const auto air=Island->SampleAtmosphere(pos);if(air.Valid&&air.TerrainAvailable){lift+=air.RidgeMs;++known;}}
                if(known)R.Score+=35.*lift/known;
                if(!ThermalTrial){
                    if(SustainTrial){
                        // Repeat the observed 238/240 sustained-lift route
                        // using actual surveyed terrain, then the now-proven
                        // ordinary inland bank exit instead of a coast dive.
                        const Kestrel::Vec Prior{-231.5,-105.2,0.};const double Near=std::hypot(R.Start.x-Prior.x,R.Start.y-Prior.y);
                        const double Yaw=std::atan2(R.Heading.y,R.Heading.x)*180./Kestrel::Pi;
                        R.Score+=1000./(1.+Near+std::abs(FMath::FindDeltaAngleDegrees(Yaw,112.5)));
                    }
                    R.Score-=10.*FMath::Abs(R.Heading.Dot(Wind));
                    const double Distance=std::hypot(R.Start.x,R.Start.y);
                    if(Distance>20.)R.Score+=110.*R.Heading.Dot(Kestrel::Vec{-R.Start.x/Distance,-R.Start.y/Distance,0.});
                    // 238 confirmed lift and a +9.51 m ten-second window, but
                    // its crosswind exit drifted to the ocean. Score both wind
                    // directions for an inland landing corridor, not lift alone.
                    const Kestrel::Vec Across{-R.Heading.y,R.Heading.x,0.};
                    const double Cross=std::abs(Across.Dot(Wind));int DryCount=0,Total=0;
                    for(double d:{45.,70.,100.,130.,160.,190.})for(double Sign:{-1.,1.}){
                        const double Drift=.5*Cross*d/12.;
                        const auto G=Sample(R.Jump+R.Heading*d+Across*(Sign*Drift));
                        ++Total;if(G.Valid&&G.Dry)++DryCount;
                    }
                    R.Score+=150.*double(DryCount)/double(Total);
                    if(DryCount!=Total)R.Score-=60.;
                }
                if(ThermalTrial){double Epoch=0.;R.Score+=100.*ThermalOpportunity(R,Island,Epoch);}
            }
            NaturalSites.Sort([](const auto& A,const auto& B){return A.Score>B.Score;});
            if(StallTurn){
                // Actual packaged 269 struck a tree during the bank even
                // though its initial six-metre approach was clear. Rank
                // real landing sites by a broad rightward flight corridor.
                // This is a survey, never a forced trajectory or permission
                // to touch obstacles. All actual native flight gates remain.
                FCollisionQueryParams Query(SCENE_QUERY_STAT(KestrelBankSurvey),false,C);
                for(auto& R:NaturalSites){
                    const Kestrel::Vec Across{-R.Heading.y,R.Heading.x,0.};
                    int Blocked=0,Valid=0;double MinClearance=1.e6;
                    for(double D:{4.,8.,12.,18.,24.,30.,36.,42.,48.}){
                        const double Turn=FMath::Max(0.,D-16.);
                        const double Side=.018*Turn*Turn;
                        auto P=R.Jump+R.Heading*D+Across*Side;
                        FVector World=Local(P);World.Z=From.Z+(R.Jump.z+2.7-.12*D)*100.;
                        const auto Tangent=R.Heading+Across*(.036*Turn);
                        const auto Direction=Island->GetActorTransform().TransformVectorNoScale(FVector(Tangent.x,Tangent.y,0.)).GetSafeNormal2D();
                        double Ground=0.;
                        if(!Island->FloorAt(World,Ground)){++Blocked;continue;}
                        ++Valid;MinClearance=FMath::Min(MinClearance,(World.Z-Ground)*.01);
                        // Actual scene geometry; a conservative survey-box hit
                        // penalises this lane but never changes the world.
                        if(World.Z-Ground<170.||C->GetWorld()->OverlapBlockingTestByChannel(World,Direction.Rotation().Quaternion(),ECC_Visibility,FCollisionShape::MakeBox(FVector(125.,380.,105.)),Query))++Blocked;
                    }
                    R.Score+=35.*FMath::Clamp(MinClearance,0.,10.)-350.*Blocked-100.*(9-Valid);
                    UE_LOG(LogTemp,Display,TEXT("LIVING_STALL_BANK_LANE start=(%.1f,%.1f) samples=%d blocked=%d clearance_m=%.2f"),R.Start.x,R.Start.y,Valid,Blocked,MinClearance);
                }
                NaturalSites.Sort([](const auto& A,const auto& B){return A.Score>B.Score;});
            }
        }

        UE_LOG(LogTemp,Display,TEXT("KESTREL_NATURAL survey candidates=%d"),NaturalSites.Num());
        if(Expedition){
            const auto LocalStart=Island->GetActorTransform().InverseTransformPosition(C->GetActorLocation())*.01;
            const Kestrel::Vec Origin{LocalStart.X,LocalStart.Y,0.};
            NaturalSites.RemoveAll([&](const auto& R){return Kestrel::ExpeditionLaunchRank(R,Origin,Wind)< -1.e8;});
            NaturalSites.Sort([&](const auto& A,const auto& B){return Kestrel::ExpeditionLaunchRank(A,Origin,Wind)>Kestrel::ExpeditionLaunchRank(B,Origin,Wind);});
            for(int I=0;I<FMath::Min(12,NaturalSites.Num());++I){
                const auto& Candidate=NaturalSites[I];const auto Path=NativeExpeditionPath(C,Island,Origin,Candidate.Start);
                if(!Path.Valid||Path.DistanceM<4.)continue;
                NaturalIndex=I;NaturalTrials=1;NaturalRecoverySerial=PC->ShoreRecoverySerial;
                const auto& Pose=Island->GetActorTransform();
                for(const auto& P:Path.Points){const FVector World=Pose.TransformPosition(FVector(P.x*100.,P.y*100.,P.z*100.));WalkRoute.Add(World);
                    UE_LOG(LogTemp,Display,TEXT("LIVING_EXPEDITION_WAYPOINT local_m=(%.2f,%.2f,%.2f)"),P.x,P.y,P.z);}
                CourseHeading=Pose.TransformVectorNoScale(FVector(Candidate.Heading.x,Candidate.Heading.y,0.)).GetSafeNormal2D();
                NaturalJump=Pose.TransformPosition(FVector(Candidate.Jump.x*100.,Candidate.Jump.y*100.,Candidate.Jump.z*100.));
                if(Practice->Armed())Practice->Stop();WalkLast=C->GetActorLocation();WalkAt=NaturalTime=C->GetWorld()->GetTimeSeconds();Stage=45;
                UE_LOG(LogTemp,Display,TEXT("LIVING_EXPEDITION_START spawn_local=(%.2f,%.2f) goal_local=(%.2f,%.2f) route_m=%.2f launch_yaw=%.2f branch=%d"),Origin.x,Origin.y,Candidate.Start.x,Candidate.Start.y,Path.DistanceM,CourseHeading.Rotation().Yaw,int(ExpeditionTurn));
                if(WalkRoute.Num()<2)return End(false,TEXT("expedition route has no next waypoint"));
                PC->SetControlRotation((WalkRoute[1]-C->GetActorLocation()).GetSafeNormal2D().Rotation());
                return PressThroughViewport(PC->BoundKey(EKeys::W),false);
            }
            return End(false,TEXT("no bounded dry-foot path from the actual spawn to a surveyed launch"));
        }
        return NextNatural(C);
    }
    bool NextNatural(ACharacter* C){
        auto* Land=CourseIsland.Get();auto* M=C->GetCharacterMovement();
        if(!Land||!M)return false;
        ReleaseKey(PC->BoundKey(EKeys::W));ReleaseKey(PC->BoundKey(EKeys::SpaceBar));ReleaseKey(PC->BoundKey(EKeys::LeftShift));ReleaseKey(PC->BoundKey(EKeys::D));ReleaseKey(PC->BoundKey(EKeys::A));
        if(Practice->Armed())Practice->Stop();
        const double Half=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),Radius=C->GetCapsuleComponent()->GetScaledCapsuleRadius();
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(KestrelNaturalApproach),false,C);
        const auto& Transform=Land->GetActorTransform();
        while(++NaturalIndex<NaturalSites.Num()&&NaturalIndex<40&&NaturalTrials<(StallTurn?4:LivingSoar?2:4)){
            const auto R=NaturalSites[NaturalIndex];
            double ThermalEpoch=0.;if(ThermalTrial&&ThermalOpportunity(R,Land,ThermalEpoch)<.30)continue;
            const auto StartPosition=Transform.TransformPosition(FVector(R.Start.x*100.,R.Start.y*100.,R.Start.z*100.));
            const auto JumpPosition=Transform.TransformPosition(FVector(R.Jump.x*100.,R.Jump.y*100.,R.Jump.z*100.));
            CourseHeading=Transform.TransformVectorNoScale(FVector(R.Heading.x,R.Heading.y,0.)).GetSafeNormal2D();
            bool Clear=true;
            for(int I=0;I<=4;++I){
                const auto Pos=StartPosition+CourseHeading*(I*200.);
                const auto S=Land->SampleEnvironment(Pos);const FVector Ground(Pos.X,Pos.Y,S.FloorZ+Half+30.);
                if(!S.bValid||C->GetWorld()->OverlapBlockingTestByChannel(Ground,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Radius,Half),Params)){Clear=false;break;}
            }
            if(Clear&&StallTurn){
                // Bank-stall trials 257 struck a real trunk or rising terrain
                // during unfolding, before an aerodynamic bank was possible.
                // Screen the actual initial native wing envelope at each
                // metre of approach; never clear/remove the obstacle itself.
                const auto Rotation=CourseHeading.Rotation().Quaternion();
                for(int I=0;I<=6;++I){
                    auto P=JumpPosition+CourseHeading*(I*100.);
                    P.Z=JumpPosition.Z+240.+I*22.;
                    if(C->GetWorld()->OverlapBlockingTestByChannel(P,Rotation,ECC_Visibility,
                        FCollisionShape::MakeBox(FVector(115.,400.,90.)),Params)){Clear=false;break;}
                }
                if(!Clear)UE_LOG(LogTemp,Display,TEXT("LIVING_STALL_BANK_LAUNCH_SCREEN rejected=%d actual_wing_clearance=0"),NaturalIndex);
            }
            if(!Clear)continue;
            // Only position on the actual surveyed terrain before the trial;
            // no synthetic deck, jump impulse or airborne velocity injection.
            NaturalStart=StartPosition+FVector(0,0,Half+5.);
            NaturalJump=JumpPosition;M->StopMovementImmediately();PC->SetControlRotation(CourseHeading.Rotation());
            if(!C->SetActorLocationAndRotation(NaturalStart,CourseHeading.Rotation(),false,nullptr,ETeleportType::TeleportPhysics))continue;
            M->SetMovementMode(MOVE_Walking);
            ++NaturalTrials;NaturalTime=C->GetWorld()->GetTimeSeconds();Stage=40;
            NaturalRecoverySerial=PC->ShoreRecoverySerial;
            if(LivingSoar){Soar={};SoarArm=OrbitTrial?2:(SustainTrial||StallTrial)?1:0;StallWReleased=StallBankStarted=StallBankReleased=false;StallAfterRelease=StallZero=StallWorstAlpha=StallBankPeak=StallRecoveryPeak=0.;SoarExitCommand=false;SoarExitBank=0;SoarEpoch=ThermalTrial?ThermalEpoch:NaturalTime;CircleInput=CircleReleased=false;CircleYaw=CircleLastYaw=CircleLostSeconds=CircleGuideAt=0.;CircleBankInput=0;CircleCoreId=0;}

            UE_LOG(LogTemp,Display,TEXT("KESTREL_NATURAL candidate=%d start_local_m=(%.1f,%.1f,%.1f) yaw=%.1f drop10=%.2f drop25=%.2f"),NaturalIndex,R.Start.x,R.Start.y,R.Start.z,CourseHeading.Rotation().Yaw,R.Drop10,R.Drop25);
            return true;
        }
        return false;
    }
    bool RetryNatural(ACharacter* C,const TCHAR* Reason){
        UE_LOG(LogTemp,Display,TEXT("KESTREL_NATURAL rejected candidate=%d reason=%s"),NaturalIndex,Reason);
        if(Expedition)return End(false,Reason); // never teleport or rescue an ordinary expedition
        return NextNatural(C)?true:End(false,Reason);
    }
    FString NaturalShot()const{return FPaths::ProjectSavedDir()/(LivingSoar?FString::Printf(TEXT("LivingSoar-%02d-arm%d.png"),NaturalIndex,SoarArm):FString::Printf(TEXT("KestrelNaturalTerrain-%02d.png"),NaturalIndex));}
    bool RestartSoar(ACharacter* C){
        auto* M=C->GetCharacterMovement();if(!M||SoarArm<0||SoarArm>3)return false;
        ReleaseKey(PC->BoundKey(EKeys::D));ReleaseKey(PC->BoundKey(EKeys::A));ReleaseKey(PC->BoundKey(EKeys::W));SoarExitCommand=false;SoarExitBank=0;CircleInput=CircleReleased=false;CircleYaw=CircleLastYaw=CircleLostSeconds=CircleGuideAt=0.;CircleBankInput=0;CircleCoreId=0;
        if(Practice->Armed())Practice->Stop();M->StopMovementImmediately();PC->SetControlRotation(CourseHeading.Rotation());
        if(!C->SetActorLocationAndRotation(NaturalStart,CourseHeading.Rotation(),false,nullptr,ETeleportType::TeleportPhysics))return false;
        M->SetMovementMode(MOVE_Walking);NaturalRecoverySerial=PC->ShoreRecoverySerial;NaturalTime=C->GetWorld()->GetTimeSeconds();Stage=40;
        return true;
    }
    bool FinishSoar(ACharacter* C){
        const auto& a=Soar[0];const auto& b=Soar[1];const auto& c=Soar[2];const auto& d=Soar[3];
        if(StallTrial){
            UE_LOG(LogTemp,Display,TEXT("LIVING_STALL_WITNESS turn=%d release=%d bank_release=%d after_s=%.3f zero_s=%.3f alpha_max=%.2f bank_max=%.2f recovery_s=%.2f vertical_air=%.3f range_m=%.2f"),int(StallTurn),int(StallWReleased),int(StallBankReleased),StallAfterRelease,StallZero,StallWorstAlpha,StallBankPeak,StallRecoveryPeak,b.MaxLiftAir,b.Range);
            if(StallWReleased&&(!StallTurn||(StallBankReleased&&StallBankPeak>12.))&&StallAfterRelease>=3.&&StallZero<=.55&&StallWorstAlpha<55.&&b.MaxLiftAir>.2&&b.Loaded>=5.&&b.Range>25.){
                UE_LOG(LogTemp,Display,TEXT("LIVING_STALL_RECOVERY PASS normal native wind flight and held-input release, dry landing"));return End(true,TEXT("native pilot release and stall envelope witness"));}
            return RetryNatural(C,TEXT("native pilot release or lift-recovery witness incomplete"));
        }
        if(SustainTrial){
            if(b.HeightAfter10>=0.&&b.SpeedAfter10>=.9*b.LoadedStartSpeed&&b.Time>12.&&b.MaxLiftAir>.2){
                UE_LOG(LogTemp,Display,TEXT("LIVING_SOAR_SUSTAINED PASS ten loaded seconds nonnegative height with retained speed and accepted native dry landing"));return End(true,TEXT("native sustained ridge and ordinary dry exit"));}
            return RetryNatural(C,TEXT("independent sustained height and airspeed target not established"));
        }
        if(OrbitTrial){
            UE_LOG(LogTemp,Display,TEXT("LIVING_THERMAL_ORBIT_RESULT degrees=%.2f core_s=%.3f exited=%d dry_landing=1"),c.CircleDegrees,c.CircleCoreSeconds,int(c.LeftThermal));
            if(c.CircleDegrees>=270.&&c.CircleCoreSeconds>=3.&&c.LeftThermal){UE_LOG(LogTemp,Display,TEXT("LIVING_THERMAL_CIRCLE PASS actual finite moving core orbit and dry exit"));return End(true,TEXT("native finite-core thermal orbit"));}
            return RetryNatural(C,TEXT("independent finite thermal orbit not established"));
        }
        if(ThermalTrial){
            const double gain=b.HeightAt6-a.HeightAt6;
            UE_LOG(LogTemp,Display,TEXT("LIVING_THERMAL_COMPARE candidate=%d delta6_m=%.3f base_s=%.3f heated_s=%.3f core_s=%.3f peak_ms=%.3f core_id=%llu circle_deg=%.2f circle_core_s=%.3f exited=%d"),NaturalIndex,gain,a.Time,b.Time,b.ThermalSeconds,b.PeakThermal,static_cast<unsigned long long>(b.ThermalId),c.CircleDegrees,c.CircleCoreSeconds,int(c.LeftThermal));
            if(a.HeightAt6< -1e5||b.HeightAt6< -1e5||gain<.5||b.ThermalSeconds<.5||!b.ThermalId)return RetryNatural(C,TEXT("controlled native thermal-source altitude gain not established"));
            UE_LOG(LogTemp,Display,TEXT("LIVING_SOAR_THERMAL PASS paired controlled solar heating over actual terrain and normal sprint/jump"));
            if(c.CircleDegrees>=270.&&c.CircleCoreSeconds>=3.&&c.LeftThermal){UE_LOG(LogTemp,Display,TEXT("LIVING_THERMAL_CIRCLE PASS banked through at least 270 degrees and departed finite core"));}
            else {UE_LOG(LogTemp,Display,TEXT("LIVING_THERMAL_CIRCLE NOT_RUN_OR_FAIL sustained circling and exit not established"));}
            return End(true,TEXT("native controlled thermal comparison; natural weather occurrence and ordinary expedition remain separate"));
        }

        const double gain=b.HeightAt6-a.HeightAt6;const bool HasReverseSix=c.HeightAt6> -1e5&&d.HeightAt6> -1e5;
        const double reverse=HasReverseSix?d.HeightAt6-c.HeightAt6:0.;
        // A valid dry landing before six seconds is not a made-up altitude
        // sample. Earlier contact with measured leeward sink can establish
        // reversal loss through endurance instead, while launch failures
        // remain excluded by the actual loaded/dry-arm gate.
        const bool ReverseLoss=d.MinLiftAir<-.2&&(HasReverseSix?reverse<gain-.3:d.Time+.5<c.Time);
        UE_LOG(LogTemp,Display,TEXT("LIVING_SOAR_COMPARE candidate=%d gain6_m=%.3f reverse_six_available=%d reverse_delta6_m=%.3f base_time=%.3f full_time=%.3f reverse_base_time=%.3f reverse_full_time=%.3f reversed_min_air_ms=%.3f loaded10_delta=%.3f loaded10_speed=%.3f"),NaturalIndex,gain,int(HasReverseSix),reverse,a.Time,b.Time,c.Time,d.Time,d.MinLiftAir,b.HeightAfter10,b.SpeedAfter10);
        if(a.HeightAt6< -1e5||b.HeightAt6< -1e5||gain<.6||!ReverseLoss||b.MaxLiftAir<.2)return RetryNatural(C,TEXT("matched ridge/reversed-source improvement not established"));
        UE_LOG(LogTemp,Display,TEXT("LIVING_SOAR_RIDGE PASS matched ordinary sprint/jump on same surveyed terrain and controls, source enabled versus zero vertical and reversed wind controls"));
        if(b.HeightAfter10>=0.&&b.SpeedAfter10>=.9*b.LoadedStartSpeed){UE_LOG(LogTemp,Display,TEXT("LIVING_SOAR_SUSTAINED PASS ten loaded seconds nonnegative height with retained speed"));}
        else {UE_LOG(LogTemp,Display,TEXT("LIVING_SOAR_SUSTAINED NOT_RUN_OR_FAIL ten-loaded-second target not established"));}
        return End(true,TEXT("matched native ridge flight diagnostic; not ordinary walk from spawn"));
    }

    bool TickNatural(ACharacter* C){
        auto* M=C->GetCharacterMovement();const auto T=C->GetWorld()->GetTimeSeconds();
        if(PC->ShoreRecoverySerial!=NaturalRecoverySerial)return RetryNatural(C,TEXT("shore recovery interrupted natural flight"));
        if(Stage==45){
            if(!M->IsMovingOnGround()||!M->CurrentFloor.IsWalkableFloor())return RetryNatural(C,TEXT("expedition walking left accepted ground"));
            const auto Now=C->GetActorLocation();WalkDistance+=FVector::Dist2D(Now,WalkLast)*.01;WalkLast=Now;
            if(WalkIndex>=WalkRoute.Num())return RetryNatural(C,TEXT("expedition walking route lost"));
            if(T-WalkAt>8.){
                if(++WalkReplans>2||!CourseIsland.IsValid())return RetryNatural(C,TEXT("expedition walking route stalled after bounded replans"));
                const auto& Pose=CourseIsland->GetActorTransform();const auto Here=Pose.InverseTransformPosition(Now)*.01,Goal=Pose.InverseTransformPosition(WalkRoute.Last())*.01;
                const auto Path=NativeExpeditionPath(C,CourseIsland.Get(),{Here.X,Here.Y,Here.Z},{Goal.X,Goal.Y,Goal.Z});
                UE_LOG(LogTemp,Display,TEXT("LIVING_EXPEDITION_REPLAN attempt=%d from=(%.2f,%.2f) goal=(%.2f,%.2f) valid=%d length_m=%.2f normal_input=1 teleport=0"),WalkReplans,Here.X,Here.Y,Goal.X,Goal.Y,int(Path.Valid),Path.DistanceM);
                if(!Path.Valid||Path.Points.size()<2)return RetryNatural(C,TEXT("expedition native collision-aware replanning failed"));
                WalkRoute.Reset();for(const auto& P:Path.Points)WalkRoute.Add(Pose.TransformPosition(FVector(P.x*100.,P.y*100.,P.z*100.)));WalkIndex=1;WalkAt=T;
            }
            if(FVector::Dist2D(Now,WalkRoute[WalkIndex])<80.){++WalkIndex;WalkAt=T;}
            if(WalkIndex>=WalkRoute.Num()){ReleaseKey(PC->BoundKey(EKeys::W));Stage=46;NaturalTime=T;return true;}
            const auto Direction=(WalkRoute[WalkIndex]-Now).GetSafeNormal2D();PC->SetControlRotation(Direction.Rotation());return true;
        }
        if(Stage==46){
            if(T-NaturalTime<.65||M->Velocity.Size2D()>40.)return true;
            if(FVector::Dist2D(C->GetActorLocation(),WalkRoute.Last())>150.)return RetryNatural(C,TEXT("expedition overshot surveyed runway"));
            PC->SetControlRotation(CourseHeading.Rotation());Stage=40;NaturalTime=T;
            UE_LOG(LogTemp,Display,TEXT("LIVING_EXPEDITION_WALK PASS distance_m=%.3f normal_input=1 teleport=0"),WalkDistance);return true;
        }
        if(Stage==40){
            if(T-NaturalTime<.75)return true;
            if(!M->IsMovingOnGround()||!M->CurrentFloor.IsWalkableFloor()||M->CurrentFloor.HitResult.GetActor()!=CourseIsland.Get())return RetryNatural(C,TEXT("not actual walkable island ground"));
            if(!PressThroughViewport(PC->BoundKey(EKeys::F3))||!Practice->Armed()||!PressThroughViewport(EKeys::LeftMouseButton)||Practice->FieldReadout().Mode!=Kestrel::ReadoutMode::GroundArmed)return RetryNatural(C,TEXT("normal equip/arm"));
            if(LivingSoar&&!Practice->ProbeAirComparison(ThermalTrial?4+SoarArm:SoarArm,SoarEpoch))return End(false,TEXT("private atmospheric comparison refused"));
            PressThroughViewport(PC->BoundKey(EKeys::LeftShift),false);PressThroughViewport(PC->BoundKey(EKeys::W),false);
            Stage=41;NaturalTime=T;return true;
        }
        if(Stage==41){
            const double Along=FVector::DotProduct(C->GetActorLocation()-NaturalJump,CourseHeading);
            if(M->IsFalling()||T-NaturalTime>4.)return RetryNatural(C,TEXT("approach blocked or left ground prematurely"));
            if(Along<0.||M->Velocity.Size2D()<480.)return true;
            if(Along>150.||!PressThroughViewport(PC->BoundKey(EKeys::SpaceBar),false))return RetryNatural(C,TEXT("missed normal launch mark"));
            UE_LOG(LogTemp,Display,TEXT("KESTREL_NATURAL jump mark offset_cm=%.1f speed_cm_s=%.1f"),Along,M->Velocity.Size2D());
            Stage=42;NaturalTime=T;return true;
        }
        if(Stage==42){
            if(!M->IsFalling()){if(T-NaturalTime>1.5)return RetryNatural(C,TEXT("jump did not leave natural ground"));return true;}
            ReleaseKey(PC->BoundKey(EKeys::SpaceBar));ReleaseKey(PC->BoundKey(EKeys::LeftShift));
            // Real soaring trials intentionally release the launch/sprint
            // control at liftoff. W in flight is nose-down, not propulsion.
            if((LivingSoar&&!StallTrial)||Expedition)ReleaseKey(PC->BoundKey(EKeys::W));
            NaturalDeparture=C->GetActorLocation();NaturalTime=NaturalLast=T;NaturalLoaded=0.;Stage=43;
            return true;
        }
        if(Stage==43){
            const double Dt=FMath::Clamp(T-NaturalLast,0.,.25);NaturalLast=T;
            if(LivingSoar&&M->IsFalling()){
                auto& Obs=Soar[SoarArm];const auto display=Practice->FieldReadout();
                Obs.MaxLiftAir=FMath::Max(Obs.MaxLiftAir,display.LocalAirVerticalMs);Obs.MinLiftAir=FMath::Min(Obs.MinLiftAir,display.LocalAirVerticalMs);
                if(StallTrial&&Practice->OpenFraction()>=.99){
                    if(!StallWReleased&&NaturalLoaded>.5){ReleaseKey(PC->BoundKey(EKeys::W));StallWReleased=true;}
                    if(StallWReleased){
                        StallAfterRelease+=Dt;
                        StallWorstAlpha=FMath::Max(StallWorstAlpha,FMath::Abs(Practice->AlphaDegrees()));
                        StallRecoveryPeak=FMath::Max(StallRecoveryPeak,Practice->StallRecoverySeconds());
                        if(Practice->LastLiftNewtons()<1.)StallZero+=Dt;
                        if(StallTurn&&!StallBankStarted&&StallAfterRelease>1.2){PressThroughViewport(PC->BoundKey(EKeys::D),false);StallBankStarted=true;}
                        if(StallBankStarted&&!StallBankReleased&&StallAfterRelease>2.0){ReleaseKey(PC->BoundKey(EKeys::D));StallBankReleased=true;}
                        StallBankPeak=FMath::Max(StallBankPeak,FMath::Abs(Practice->WingBankDegrees()));
                    }
                }
                if(ThermalTrial){
                    if(display.ThermalId&&display.ThermalContributionMs>.2){Obs.ThermalId=display.ThermalId;Obs.ThermalSeconds+=Dt;Obs.PeakThermal=FMath::Max(Obs.PeakThermal,display.ThermalContributionMs);}
                    else if(SoarArm!=2&&Obs.ThermalSeconds>.5)Obs.LeftThermal=true;
                    if(SoarArm==2){
                        const auto Pos=C->GetActorLocation()*.01;
                        if(!CircleInput&&!CircleReleased&&display.ThermalId&&display.ThermalContributionMs>.12&&display.ThermalRadiusM>5.&&NaturalLoaded>.30){
                            CircleInput=true;CircleCoreId=display.ThermalId;CircleCenter=FVector(display.ThermalCenterM.x,display.ThermalCenterM.y,display.ThermalCenterM.z);CircleTargetRadius=FMath::Clamp(display.ThermalRadiusM*(OrbitTrial?.56:.48),11.,OrbitTrial?20.:17.);
                            const auto Radial=(Pos-CircleCenter).GetSafeNormal2D();CircleLastYaw=Radial.Rotation().Yaw;
                            const double Yaw=Practice->FlightHeadingDegrees();CircleDirection=FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw,CircleLastYaw+90.))<FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw,CircleLastYaw-90.))?1:-1;
                            CircleYaw=CircleLostSeconds=0.;Obs.LeftThermal=false;
                            ReleaseKey(PC->BoundKey(EKeys::W));
                            UE_LOG(LogTemp,Display,TEXT("LIVING_THERMAL_ORBIT start id=%llu radius_m=%.2f direction=%d"),static_cast<unsigned long long>(CircleCoreId),CircleTargetRadius,CircleDirection);
                        }
                        if(CircleInput&&!CircleReleased){
                            const bool Same=display.ThermalId==CircleCoreId&&display.ThermalContributionMs>.15;
                            if(Same){CircleCenter=FVector(display.ThermalCenterM.x,display.ThermalCenterM.y,display.ThermalCenterM.z);CircleLostSeconds=0.;}else CircleLostSeconds+=Dt;
                            const auto Displacement=Pos-CircleCenter;const auto Radial=Displacement.GetSafeNormal2D();const double Angle=Radial.Rotation().Yaw;
                            if(Same&&Displacement.Size2D()<=display.ThermalRadiusM*1.1){CircleYaw=FMath::Max(0.,CircleYaw+CircleDirection*FMath::FindDeltaAngleDegrees(CircleLastYaw,Angle));Obs.CircleCoreSeconds+=Dt;}
                            CircleLastYaw=Angle;Obs.CircleDegrees=CircleYaw;
                            if(CircleYaw>=270.||CircleLostSeconds>1.){
                                ReleaseKey(PC->BoundKey(EKeys::A));ReleaseKey(PC->BoundKey(EKeys::D));CircleBankInput=0;PressThroughViewport(PC->BoundKey(EKeys::W),false);CircleReleased=true;
                                UE_LOG(LogTemp,Display,TEXT("LIVING_THERMAL_ORBIT exit degrees=%.2f core_s=%.3f"),CircleYaw,Obs.CircleCoreSeconds);
                            }else{
                                // Use normal A/D bank input to track a tangent
                                // around the actual moving core, not heading
                                // oscillations or direct velocity commands.
                                const FVector Tangent=FVector(-Radial.Y,Radial.X,0.)*double(CircleDirection);
                                const double Correction=FMath::Clamp((Displacement.Size2D()-CircleTargetRadius)/CircleTargetRadius*2.4,-.65,1.8);
                                const double Desired=(Tangent-Radial*Correction).Rotation().Yaw;
                                // Measured ground-course error, with a bounded anticipation
                                // of the changing tangent, keeps the aircraft inside instead
                                // of waiting until it has drifted outside the finite column.
                                const double GroundHeading=M->Velocity.Size2D()>100.?M->Velocity.Rotation().Yaw:Practice->FlightHeadingDegrees();
                                const double Lead=OrbitTrial?FMath::Clamp(M->Velocity.Size2D()*.01*34.4/CircleTargetRadius,8.,27.):8.;
                                const double Error=FMath::FindDeltaAngleDegrees(GroundHeading,Desired+CircleDirection*Lead);
                                const int32 Input=Error>5.?1:Error< -5.?-1:0;
                                if(T-CircleGuideAt>=.5){CircleGuideAt=T;UE_LOG(LogTemp,Display,TEXT("LIVING_THERMAL_GUIDE radius_m=%.2f target_m=%.2f angle=%.2f bank=%.2f heading=%.2f desired=%.2f error=%.2f input=%d speed=%.2f"),Displacement.Size2D(),CircleTargetRadius,CircleYaw,Practice->WingBankDegrees(),GroundHeading,Desired,Error,Input,M->Velocity.Size2D()*.01);}
                                if(Input!=CircleBankInput){ReleaseKey(PC->BoundKey(EKeys::A));ReleaseKey(PC->BoundKey(EKeys::D));if(Input)PressThroughViewport(PC->BoundKey(Input>0?EKeys::D:EKeys::A),false);CircleBankInput=Input;}
                            }
                        }
                        if(CircleReleased&&display.ThermalId!=CircleCoreId)Obs.LeftThermal=true;
                    }
                }

                if(T-NaturalTime>=6.&&Obs.HeightAt6< -1e5){Obs.HeightAt6=(C->GetActorLocation().Z-NaturalDeparture.Z)*.01;
                    UE_LOG(LogTemp,Display,TEXT("LIVING_SOAR_WINDOW arm=%d airborne6_delta_m=%.3f air_vertical_ms=%.3f airspeed_ms=%.3f"),SoarArm,Obs.HeightAt6,display.LocalAirVerticalMs,display.AirspeedMs);}
                if(Practice->OpenFraction()>=.99&&Practice->LastLiftNewtons()>100.){
                    if(!Obs.SawLoaded){Obs.SawLoaded=true;Obs.LoadedStartHeight=C->GetActorLocation().Z*.01;Obs.LoadedStartSpeed=display.AirspeedMs;}
                    if(NaturalLoaded>=10.&&Obs.HeightAfter10< -1e5){Obs.HeightAfter10=C->GetActorLocation().Z*.01-Obs.LoadedStartHeight;Obs.SpeedAfter10=display.AirspeedMs;
                        UE_LOG(LogTemp,Display,TEXT("LIVING_SOAR_WINDOW arm=%d loaded10_delta_m=%.3f speed_start_ms=%.3f speed_end_ms=%.3f"),SoarArm,Obs.HeightAfter10,Obs.LoadedStartSpeed,Obs.SpeedAfter10);}
                    // Keep the matched early approach and ten-loaded-second
                    // window neutral. Then request a normal nose-down exit on
                    // every still-airborne direct arm, to reach terrain rather
                    // than timing out while successfully riding the ridge.
                    if(NaturalLoaded>=12.&&!SoarExitCommand&&(!ThermalTrial||SoarArm<2)){SoarExitCommand=true;PressThroughViewport(PC->BoundKey(EKeys::W),false);UE_LOG(LogTemp,Display,TEXT("LIVING_SOAR_EXIT arm=%d loaded_s=%.3f ordinary_w=1"),SoarArm,NaturalLoaded);}
                    if(SoarExitCommand&&!ThermalTrial){
                        // After the matched six/ten-second observation only,
                        // steer back toward inland terrain with ordinary bank
                        // inputs. A coast-bound straight dive was invalid.
                        const auto Inland=CourseIsland->GetActorLocation()-C->GetActorLocation();
                        int32 DesiredBank=0;
                        if(Inland.Size2D()>8000.){const double Error=FMath::FindDeltaAngleDegrees(M->Velocity.Rotation().Yaw,Inland.Rotation().Yaw);DesiredBank=Error>12.?1:Error< -12.?-1:0;}
                        if(DesiredBank!=SoarExitBank){ReleaseKey(PC->BoundKey(EKeys::A));ReleaseKey(PC->BoundKey(EKeys::D));if(DesiredBank)PressThroughViewport(PC->BoundKey(DesiredBank>0?EKeys::D:EKeys::A),false);SoarExitBank=DesiredBank;}
                    }
                }
            }

            if(M->IsFalling()&&Practice->OpenFraction()>=.99&&Practice->LastLiftNewtons()>100.){
                NaturalLoaded+=Dt;
                if(ExpeditionTurn&&!ExpeditionTurnStarted&&NaturalLoaded>1.2&&Practice->HeightAboveTerrainM()>12.){
                    ExpeditionTurnStarted=true;ExpeditionYaw=Practice->FlightHeadingDegrees();PressThroughViewport(PC->BoundKey(EKeys::A),false);
                    UE_LOG(LogTemp,Display,TEXT("LIVING_EXPEDITION_TURN intent=left start_yaw=%.2f"),ExpeditionYaw);
                }
                if(ExpeditionTurnStarted&&!ExpeditionTurnDone&&FMath::Abs(FMath::FindDeltaAngleDegrees(ExpeditionYaw,Practice->FlightHeadingDegrees()))>=25.){
                    ReleaseKey(PC->BoundKey(EKeys::A));ExpeditionTurnDone=true;
                    UE_LOG(LogTemp,Display,TEXT("LIVING_EXPEDITION_TURN observed_yaw=%.2f"),Practice->FlightHeadingDegrees());
                }
                const bool Aligned=CarrierAligned();const double RearGap=Practice->RearLinkGapCm();
                if(!Aligned||RearGap>3.){
                    UE_LOG(LogTemp,Error,TEXT("KESTREL_NATURAL_ATTACHMENT aligned=%d rear_cm=%.6f location=%s bank=%.3f open=%.3f"),int(Aligned),RearGap,*C->GetActorLocation().ToCompactString(),Practice->WingBankDegrees(),Practice->OpenFraction());
                    return End(false,TEXT("natural flight attachment separated"));
                }
                if(NaturalLoaded>.8){const auto Shot=NaturalShot();if(!IFileManager::Get().FileExists(*Shot)&&!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Shot,false,false,false);}
            }
            if(M->IsMovingOnGround()){
                const auto S=CourseIsland->SampleEnvironment(C->GetActorLocation());
                const double Range=FVector::Dist2D(C->GetActorLocation(),NaturalDeparture)*.01;
                const bool Dry=S.bValid&&(!S.Water.Valid||S.Water.SurfaceZ<=S.FloorZ+10.);
                if(T-NaturalTime<2.||NaturalLoaded<1.||Range<12.||!Dry||M->CurrentFloor.HitResult.GetActor()!=CourseIsland.Get()){
                    UE_LOG(LogTemp,Display,TEXT("KESTREL_NATURAL rejected landing range_m=%.2f seconds=%.2f loaded_seconds=%.2f dry=%d terrain_contact=%d"),Range,T-NaturalTime,NaturalLoaded,int(Dry),int(M->CurrentFloor.HitResult.GetActor()==CourseIsland.Get()));
                    return RetryNatural(C,TEXT("insufficient natural glide or dry terrain contact"));
                }
                ReleaseKey(PC->BoundKey(EKeys::A));
                if(Expedition){const auto P=CourseIsland->GetActorTransform().InverseTransformPosition(C->GetActorLocation())*.01;
                    UE_LOG(LogTemp,Display,TEXT("LIVING_EXPEDITION_DESTINATION local_m=(%.3f,%.3f,%.3f) branch=%d turn_completed=%d"),P.X,P.Y,P.Z,int(ExpeditionTurn),int(ExpeditionTurnDone));}
                ReleaseKey(PC->BoundKey(EKeys::W));UE_LOG(LogTemp,Display,TEXT("KESTREL_NATURAL landing range_m=%.2f seconds=%.2f loaded_seconds=%.2f"),Range,T-NaturalTime,NaturalLoaded);
                if(LivingSoar){auto& O=Soar[SoarArm];O.Time=T-NaturalTime;O.Loaded=NaturalLoaded;O.Range=Range;UE_LOG(LogTemp,Display,TEXT("LIVING_SOAR_ARM arm=%d time=%.3f loaded=%.3f range=%.3f altitude6=%.3f air_max=%.3f"),SoarArm,O.Time,O.Loaded,O.Range,O.HeightAt6,O.MaxLiftAir);}
                Stage=44;NaturalTime=T;return true;
            }
            if(T-NaturalTime>(LivingSoar?40.:25.)||C->GetActorLocation().Z<CourseIsland->GetActorLocation().Z)return RetryNatural(C,TEXT("no valid terrain landing"));
            return true;
        }
        if(Stage==44){
            if(Practice->VisualFraction()==0.&&Practice->OpenFraction()==0.&&Practice->LastLiftNewtons()==0.){
                if(!Restored(C)||!IFileManager::Get().FileExists(*NaturalShot()))return End(false,TEXT("missing natural flight or restoration evidence"));
                if(LivingSoar){ReleaseKey(PC->BoundKey(EKeys::D));ReleaseKey(PC->BoundKey(EKeys::A));
                    if(SoarArm==1&&Soar[0].HeightAt6> -1e5&&Soar[1].HeightAt6> -1e5){const double Gain=Soar[1].HeightAt6-Soar[0].HeightAt6;
                        if(ThermalTrial&&Gain>=.5&&Soar[1].ThermalSeconds>=.5&&Soar[1].ThermalId){UE_LOG(LogTemp,Display,TEXT("LIVING_THERMAL_DIRECT PASS gain6_m=%.3f core_s=%.3f peak_ms=%.3f"),Gain,Soar[1].ThermalSeconds,Soar[1].PeakThermal);}
                        if(!ThermalTrial&&Gain>=.6&&Soar[1].MaxLiftAir>=.2){UE_LOG(LogTemp,Display,TEXT("LIVING_RIDGE_DIRECT PASS gain6_m=%.3f max_air_ms=%.3f"),Gain,Soar[1].MaxLiftAir);}}
                    if(!SustainTrial&&!OrbitTrial&&!StallTrial&&++SoarArm<(ThermalTrial?3:4))return RestartSoar(C)?true:End(false,TEXT("matched route restart failed"));return FinishSoar(C);}
                if(Expedition){if(ExpeditionTurn&&!ExpeditionTurnDone)return End(false,TEXT("intentional alternate landing turn not completed"));UE_LOG(LogTemp,Display,TEXT("LIVING_EXPEDITION PASS actual spawn walk, normal equipment/sprint/jump, dry landing and restored controls"));}
                UE_LOG(LogTemp,Display,TEXT("KESTREL_NATURAL PASS normal sprint/jump on natural terrain, loaded flight, dry terrain landing and fold"));
                return End(true,TEXT("actual natural terrain flight"));
            }
            if(T-NaturalTime>4.)return End(false,TEXT("natural flight did not fold"));
        }
        return true;
    }
    bool SetupCruise(ACharacter* C,AIsland* Island){
        // Prefer a real inland, headwind corridor. The temporary raised
        // collision deck is a test fixture only; no airborne teleport or
        // injected flying velocity. Both trials start on the same solid deck.
        CourseIsland=Island;const auto Spawn=C->GetActorLocation();
        const auto Air=Island->SampleEnvironment(Spawn);
        FVector Here=Spawn;double Best=-1e9;int32 Screened=0,Qualified=0;
        std::array<int32,static_cast<std::size_t>(Kestrel::FlareReject::Count)> Rejections{};
        const auto Reject=[&](Kestrel::FlareReject Reason){++Rejections[static_cast<std::size_t>(Reason)];};
        // Strong headwind alone chose the actual lee/uphill negative control
        // twice (230/233). Survey bounded nearby launch columns as well as
        // heading. Select an adequate-clearance, weak-sink corridor *before*
        // either matched trial. Both still use the same 45 m solid deck.
        // Separate physical landing fixture: a lower launch and an aligned
        // approach give the same control/force/landing gates a safe location.
        // The legacy held-W cruise remains its original 45 m deck.
        // In calm air a lower deck is a credible controlled approach: a
        // 100m dry runway rather than the prior 200m, high-weather corridor.
        // All ground remains native; no clearing, collision/force overrides
        // or relaxed touchdown threshold.
        const bool CalmLanding=FlareProbe&&CalmCruise;
        const auto SwoopRunway=Kestrel::SwoopCorridor(HighDiveTrial);
        const double LaunchHeight=SwoopTrial?SwoopRunway.LaunchDeckCm:FlareProbe?(CalmLanding?1800.:3200.):CalmCruise?6500.:4500.;
        const double RunoutStep=CalmLanding?500.:1000., HeightLoss=CalmLanding?100.:220.;
        const bool OrdinaryWeather=!FlareProbe&&!SwoopTrial&&!CalmCruise&&!CollisionProbe;
        const bool AlignedCruise=OrdinaryWeather&&HitchRequest==0.;
        const int Extent=(FlareProbe||SwoopTrial)?26:CalmCruise?6:OrdinaryWeather?10:5;
        const double Grid=(FlareProbe||SwoopTrial)?1900.:CalmCruise?1500.:3000.;
        const int Directions=(FlareProbe||SwoopTrial)?32:16;
        int32 BestObstacles=0,BestLandingObstacles=0;
        struct FRoute {double Score;FVector Base,Heading;int32 Obstacles,LandingObstacles;};TArray<FRoute> QualifiedFlareRoutes;
        const FCollisionQueryParams RunoutParams(SCENE_QUERY_STAT(KestrelFlareRunout),false,C);
        // 337 had the same terrain/physical grove in editor and package, but
        // the pawn-relative lattice screened 40544 versus 40256 headings.
        // In editor just one was accepted. Anchor the calm fixture in the
        // canonical island frame; refine only when no complete preflight
        // lane qualifies. Neither real weather nor any flight/collision gate
        // changes, and the live flight must still land on actual terrain.
        const auto SurveyTransform=Island->GetActorTransform();
        const FVector SurveyAnchor=CalmLanding?SurveyTransform.GetLocation():Spawn;
        const int Lattices=CalmLanding?Kestrel::CalmFlareLattices:1;
        if(CalmLanding)UE_LOG(LogTemp,Display,TEXT("KESTREL_FLARE canonical_survey anchor=%s pawn=%s grid_cm=%.1f extent=%d directions=%d max_lattices=%d"),
            *SurveyAnchor.ToCompactString(),*Spawn.ToCompactString(),Grid,Extent,Directions,Lattices);
        for(int Lattice=0;Lattice<Lattices;++Lattice){
        const int ScreenedBefore=Screened,QualifiedBefore=Qualified;
        const auto GridOffset=Kestrel::CalmFlareOffset(Lattice);
        for(int Y=-Extent;Y<=Extent;++Y)for(int X=-Extent;X<=Extent;++X){
            const FVector Local((X+GridOffset.X)*Grid,(Y+GridOffset.Y)*Grid,0.);
            FVector Base=CalmLanding?SurveyTransform.TransformPosition(Local):Spawn+Local;
            const auto Ground=Island->SampleEnvironment(Base);
            if(!Ground.bValid||(Ground.Water.Valid&&Ground.Water.SurfaceZ>Ground.FloorZ+10.))continue;
            Base.Z=Ground.FloorZ+C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.;
            const auto DeckAir=Island->SampleAtmosphere(Base+FVector(0,0,LaunchHeight));if(!DeckAir.Valid||!DeckAir.TerrainAvailable)continue;
            for(int I=0;I<Directions;++I){
                const auto Heading=FRotator(0,I*360./Directions,0).Vector();
                const double Headwind=CalmCruise?0.:-FVector::DotProduct(Heading,FVector(DeckAir.Wind.x,DeckAir.Wind.y,0.));
                if(!CalmCruise&&(Headwind<.5||(OrdinaryWeather&&!AlignedCruise&&Headwind>4.5))){Reject(Kestrel::FlareReject::Headwind);continue;} // avoid launching into a tailwind at sprint speed
                const FVector Across(-Heading.Y,Heading.X,0.);
                const double Crosswind=CalmCruise?0.:FVector::DotProduct(Across,FVector(DeckAir.Wind.x,DeckAir.Wind.y,0.));
                if(FlareProbe&&FMath::Abs(Crosswind)>2.5){Reject(Kestrel::FlareReject::Crosswind);continue;}
                if(AlignedCruise){const auto Reason=Kestrel::ScreenCruiseAlignment(Headwind,Crosswind);if(Reason!=Kestrel::FlareReject::None){Reject(Reason);continue;}}
                const auto Along=[&](int J){return Base+Heading*(J*RunoutStep)+(FlareProbe?Across*Kestrel::DriftPredictionCm(J*RunoutStep*.01,Crosswind):FVector::ZeroVector);};
                bool Dry=true;double Sink=0.,MinClearance=1e9,Rising=0.,PeakRising=0.;int Known=0,RisingKnown=0;
                for(int J=1;J<=(FlareProbe?(CalmLanding?40:20):SwoopTrial?SwoopRunway.Checkpoints:CalmCruise?10:25);++J){
                    auto Pos=Along(J);const auto S=Island->SampleEnvironment(Pos);
                    if(!S.bValid||(S.Water.Valid&&S.Water.SurfaceZ>S.FloorZ+10.)){Dry=false;break;}
                    // Native 262 reached 40m/s over rising terrain below the unchanged 80m pull-up floor.
                    // Screen the full measured acceleration corridor before selecting the actual launch.
                    if(AlignedCruise){
                        const double Drift=Kestrel::DriftPredictionCm(J*RunoutStep*.01,Crosswind);
                        for(double Offset:{Drift-300.,Drift+300.}){const auto Shoulder=Island->SampleEnvironment(Pos+Across*Offset);
                            if(!Shoulder.bValid||(Shoulder.Water.Valid&&Shoulder.Water.SurfaceZ>Shoulder.FloorZ+10.)){Dry=false;break;}}
                        if(!Dry)break;
                    }
                    if(HighDiveTrial && J<=12 && S.FloorZ-Ground.FloorZ>SwoopRunway.PreTriggerRiseMaxCm){Dry=false;break;}
                    if(SwoopTrial){for(double Offset:{-SwoopRunway.DryShoulderCm,SwoopRunway.DryShoulderCm}){
                        const auto Shoulder=Island->SampleEnvironment(Pos+Across*Offset);
                        if(!Shoulder.bValid||(Shoulder.Water.Valid&&Shoulder.Water.SurfaceZ>Shoulder.FloorZ+10.)){Dry=false;break;}
                    }if(!Dry)break;}
                    if(J<=7){Pos.Z=Base.Z+LaunchHeight-J*(FlareProbe?HeightLoss:350.);const auto Forecast=Island->SampleAtmosphere(Pos);
                        if(!Forecast.Valid||!Forecast.TerrainAvailable){Dry=false;break;}
                        if(OrdinaryWeather){Rising+=FMath::Max(0.,Forecast.Wind.z);PeakRising=FMath::Max(PeakRising,Forecast.Wind.z);++RisingKnown;}
                        Sink+=CalmCruise?0.:FMath::Max(0.,-Forecast.Wind.z);MinClearance=FMath::Min(MinClearance,(Pos.Z-S.FloorZ)*.01);++Known;}
                    if(FlareProbe&&J<=20){Pos.Z=FMath::Max(S.FloorZ+300.,Base.Z+LaunchHeight-J*HeightLoss);const auto Forecast=Island->SampleAtmosphere(Pos);
                        if(!Forecast.Valid||!Forecast.TerrainAvailable){Dry=false;break;}const double LiftAir=CalmCruise?0.:FMath::Max(0.,Forecast.Wind.z);
                        Rising+=LiftAir;PeakRising=FMath::Max(PeakRising,LiftAir);++RisingKnown;}
                }
                ++Screened;if(!Dry||Known!=7){Reject(Kestrel::FlareReject::DryRunout);continue;}
                // A route across rising ground or severe sink is not a fair
                // controlled cruise reference. Keep the failed evidence as a
                // negative control; do not relax the actual flight thresholds.
                if(MinClearance<(FlareProbe?7.:12.)){Reject(Kestrel::FlareReject::Clearance);continue;}
                if(Sink/Known>.7){Reject(Kestrel::FlareReject::Sink);continue;}
                double LandingPenalty=0.;int32 RunoutObstacles=0,LandingObstacles=0;
                // 320 chose a ridge with +1.38m/s climb and 6m/s opposed air, leaving all ordinary runs airborne after 45s. Screen vertical weather as well as sink for the matched dry landing test.
                if(OrdinaryWeather){if(RisingKnown!=7||Rising/RisingKnown>.60||PeakRising>1.0){Reject(Kestrel::FlareReject::RisingAir);continue;}LandingPenalty+=40.*Rising/RisingKnown+(AlignedCruise?Kestrel::CruiseAlignmentPenalty(Headwind,Crosswind):3.*FMath::Abs(Crosswind));}
                if(FlareProbe){
                    // Build 235's favorable ridge carried the wing >440 m
                    // beyond the nominal landing band into coastal recovery.
                    // Screen an extended dry runout and low sustained rising
                    // air before selecting this dedicated landing fixture.
                    if(RisingKnown!=20||Rising/RisingKnown>.60||PeakRising>1.5){Reject(Kestrel::FlareReject::RisingAir);continue;}
                    double PeakUphill=0.,PeakAcross=0.,SlopeSum=0.;int32 LandingKnown=0,GentleSites=0;
                    // Flare approach screens the probable wind-drift corridor
                    // plus eight metres either side (wider than the sail).
                    bool LaneValid=true;
                    const double LaneHalf=CalmLanding?500.:800.;
                    for(int J=CalmLanding?16:7;J<=(CalmLanding?34:16)&&LaneValid;J+=(CalmLanding?2:1))for(double offset:{-LaneHalf,0.,LaneHalf}){
                        FVector Normal;const auto F=Island->SampleContact(Along(J)+Across*offset,&Normal);
                        if(!F.bValid||(F.Water.Valid&&F.Water.SurfaceZ>F.FloorZ+10.)||Normal.Z<.89){LaneValid=false;break;}
                        Normal=Island->GetActorTransform().TransformVectorNoScale(Normal);
                        const double Uphill=FMath::Max(0.,-FVector::DotProduct(Normal,Heading)/FMath::Max(.3,Normal.Z));
                        const double SideSlope=FMath::Abs(FVector::DotProduct(Normal,Across)/FMath::Max(.3,Normal.Z));
                        PeakUphill=FMath::Max(PeakUphill,Uphill);PeakAcross=FMath::Max(PeakAcross,SideSlope);SlopeSum+=Uphill;++LandingKnown;
                        if(Uphill<=.12&&SideSlope<=.22)++GentleSites;}
                    Kestrel::LandingScreen Screen{Headwind,Crosswind,MinClearance,Sink/Known,Rising/RisingKnown,PeakRising,PeakUphill,PeakAcross,LandingKnown?SlopeSum/LandingKnown:0.,LaneValid,RisingKnown,LandingKnown,GentleSites,CalmCruise};
                    const auto Reason=Kestrel::ScreenFlare(Screen);if(Reason!=Kestrel::FlareReject::None){Reject(Reason);continue;}
                    LandingPenalty=55.*PeakUphill+50.*PeakAcross+20.*SlopeSum/LandingKnown+55.*Rising/RisingKnown+10.*FMath::Abs(Crosswind);
                    // 239's real panel struck a HISM obstacle at 67 m,
                    // before the original 70 m slope-only landing screen.
                    // Survey actual visibility collision in the full possible
                    // near-ground wing corridor, not just terrain elevations.
                    // Overlap adjacent 5m longitudinal and 3m vertical samples;
                    // width includes Sparrow's wider 7.6m wings and drift.
                    // This ranks risk; the live swept panel remains mandatory.
                    for(int J=CalmLanding?3:6;J<=40;++J){
                        FVector P=Base+Heading*(J*500.)+Across*Kestrel::DriftPredictionCm(J*5.,Crosswind);
                        const auto GroundAt=Island->SampleEnvironment(P);if(!GroundAt.bValid){RunoutObstacles+=3;continue;}
                        for(double Height:{300.,600.,900.,1200.}){
                            if(CalmLanding&&Height>900.)continue;
                            P.Z=GroundAt.FloorZ+Height;
                            if(C->GetWorld()->OverlapBlockingTestByChannel(P,Heading.Rotation().Quaternion(),ECC_Visibility,FCollisionShape::MakeBox(FVector(275.,500.,185.)),RunoutParams)){
                                ++RunoutObstacles;if(J>=(CalmLanding?12:8)&&J<=34)++LandingObstacles;}

                        }
                    }
                    // 240/241 hit the same real obstacle near 67 m despite an
                    // improved whole-corridor score. Prioritize open terrain
                    // in the measured touchdown band before farther obstacles.
                    // A clear dry landing corridor is a real prerequisite;
                    // retain obstructed weather routes as measured negatives,
                    // never select them in a deliberate calm fixture.
                    if(CalmCruise&&LandingObstacles>0){Reject(Kestrel::FlareReject::Obstacles);continue;}
                    LandingPenalty+=45.*RunoutObstacles+1200.*LandingObstacles;
                }
                if(SwoopTrial){
                    // Rank actual dry and collision-screened terrain in the
                    // recovered-flight landing band, not the old first 80m.
                    // Physical wing sweeps and dry touchdown remain required.
                    bool TerminalDry=true;
                    for(int J=2*SwoopRunway.LandingFirst;J<=2*SwoopRunway.LandingLast&&TerminalDry;++J){
                        for(double Offset:{-SwoopRunway.DryShoulderCm,0.,SwoopRunway.DryShoulderCm}){
                            const auto G=Island->SampleEnvironment(Base+Heading*(J*500.)+Across*Offset);
                            if(!G.bValid||(G.Water.Valid&&G.Water.SurfaceZ>G.FloorZ+10.)){TerminalDry=false;break;}
                        }
                    }
                    if(!TerminalDry){Reject(Kestrel::FlareReject::DryRunout);continue;}
                    for(int J=SwoopRunway.LandingFirst;J<=SwoopRunway.LandingLast;++J){
                        auto P=Base+Heading*(J*1000.);
                        const auto G=Island->SampleEnvironment(P);
                        if(!G.bValid){RunoutObstacles+=4;continue;}
                        for(double H:{300.,600.}){
                            P.Z=G.FloorZ+H;
                            if(C->GetWorld()->OverlapBlockingTestByChannel(P,Heading.Rotation().Quaternion(),ECC_Visibility,
                                FCollisionShape::MakeBox(FVector(500.,450.,185.)),RunoutParams))++RunoutObstacles;
                        }
                    }
                    LandingPenalty+=180.*RunoutObstacles;
                }else if(CalmCruise&&!FlareProbe){
                    // In the private calm trial no atmospheric headwind or
                    // ridge forcing applies. Provide actual open landing
                    // terrain and altitude for ordinary gravity acceleration
                    // from sprint speed, not a wind-selected obstructed lane.
                    for(int J=4;J<=16;++J){FVector P=Base+Heading*(J*500.);const auto G=Island->SampleEnvironment(P);if(!G.bValid){RunoutObstacles+=3;continue;}
                        for(double H:{350.,650.,950.}){P.Z=G.FloorZ+H;if(C->GetWorld()->OverlapBlockingTestByChannel(P,Heading.Rotation().Quaternion(),ECC_Visibility,FCollisionShape::MakeBox(FVector(230.,360.,115.)),RunoutParams))++RunoutObstacles;}}
                    LandingPenalty+=110.*RunoutObstacles;
                }
                ++Qualified;const double Score=FMath::Min(Headwind,5.)*4.+FMath::Min(MinClearance,50.)-30.*Sink/Known-.015*FVector::Dist2D(Base,SurveyAnchor)*.01-LandingPenalty;
                if(FlareProbe)QualifiedFlareRoutes.Add({Score,Base,Heading,RunoutObstacles,LandingObstacles});
                if(Score>Best){Best=Score;Here=Base;CourseHeading=Heading;BestObstacles=RunoutObstacles;BestLandingObstacles=LandingObstacles;
                    if(AlignedCruise)UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE_ALIGNED_BEST headwind_ms=%.3f crosswind_ms=%.3f rising_mean_ms=%.3f rising_peak_ms=%.3f score=%.3f"),Headwind,Crosswind,Rising/RisingKnown,PeakRising,Score);}
            }
        }
        if(CalmLanding){
            UE_LOG(LogTemp,Display,TEXT("KESTREL_FLARE canonical_lattice phase=%d offset=(%.2f,%.2f) screened=%d qualified=%d cumulative_qualified=%d"),
                Lattice,GridOffset.X,GridOffset.Y,Screened-ScreenedBefore,Qualified-QualifiedBefore,Qualified);
            // Complete each admitted lattice before ranking. Ordinary
            // FlareCalm is ordinal zero; no mid-flight lane retries.
            if(Qualified>0)break;
        }
        }
        if(FlareProbe){
            QualifiedFlareRoutes.StableSort([](const FRoute& A,const FRoute& B){return A.Score>B.Score;});
            TArray<FRoute> Distinct;for(const auto& R:QualifiedFlareRoutes){
                const bool Similar=Distinct.ContainsByPredicate([&](const FRoute& Prior){return FVector::Dist2D(R.Base,Prior.Base)<2000.&&FVector::DotProduct(R.Heading,Prior.Heading)>.92;});
                if(!Similar){Distinct.Add(R);if(Distinct.Num()==3)break;}
            }
            if(!Distinct.IsValidIndex(FlareOrdinal)){UE_LOG(LogTemp,Display,TEXT("KESTREL_FLARE no_distinct_route ordinal=%d count=%d calm=%d screened=%d dry=%d clearance=%d coverage=%d uphill=%d side_slope=%d obstacles=%d"),FlareOrdinal,Distinct.Num(),int(CalmCruise),Screened,Rejections[4],Rejections[5],Rejections[8],Rejections[9],Rejections[10],Rejections[11]);return false;}
            const auto& Choice=Distinct[FlareOrdinal];Best=Choice.Score;Here=Choice.Base;CourseHeading=Choice.Heading;BestObstacles=Choice.Obstacles;BestLandingObstacles=Choice.LandingObstacles;
            UE_LOG(LogTemp,Display,TEXT("KESTREL_FLARE selected_route ordinal=%d alternatives=%d calm=%d"),FlareOrdinal,Distinct.Num(),int(CalmCruise));
        }
        UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE corridor_screen screened=%d qualified=%d score=%.3f selected=%s"),Screened,Qualified,Best,*Here.ToCompactString());
        if(FlareProbe)UE_LOG(LogTemp,Display,TEXT("KESTREL_FLARE corridor_rejections headwind=%d crosswind=%d dry=%d clearance=%d sink=%d rising=%d coverage=%d uphill=%d side_slope=%d selected_obstacle_samples=%d selected_landing_obstacle_samples=%d"),Rejections[2],Rejections[3],Rejections[4],Rejections[5],Rejections[6],Rejections[7],Rejections[8],Rejections[9],Rejections[10],BestObstacles,BestLandingObstacles);
        if(Best<=-1e9||CourseHeading.IsNearlyZero())return false;
        auto* Platform=C->GetWorld()->SpawnActor<AActor>();if(!Platform)return false;
        LaunchPlatform=Platform;
        auto* Box=NewObject<UBoxComponent>(Platform);
        Platform->SetRootComponent(Box);Platform->AddInstanceComponent(Box);
        Box->SetBoxExtent(FVector(600.,300.,20.));Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->RegisterComponent();
        const double Half=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if(SwoopTrial)UE_LOG(LogTemp,Display,TEXT("LIVING_SWOOP_CORRIDOR dry_runout_m=%d landing_band_m=%d-%d shoulder_cm=%.1f screened=%d qualified=%d ranked_obstacles=%d"),SwoopRunway.Checkpoints*10,SwoopRunway.LandingFirst*10,SwoopRunway.LandingLast*10,SwoopRunway.DryShoulderCm,Screened,Qualified,BestObstacles);
        const FVector Deck=Here+FVector(0,0,LaunchHeight-Half-20.);
        Platform->SetActorLocationAndRotation(Deck,CourseHeading.Rotation());CourseDeckCenter=Deck;
        CourseStart=Deck+FVector(0,0,20.+Half+2.)-CourseHeading*450.;
        UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE course deck=%s heading=%s wind=%s launch_height_m=%.2f"),*Deck.ToCompactString(),*CourseHeading.ToCompactString(),*Air.Wind.ToString(),LaunchHeight*.01);
        return ResetCruise(C);
    }
    bool ResetCruise(ACharacter* C){
        auto* M=C->GetCharacterMovement();
        M->StopMovementImmediately();PC->SetControlRotation(CourseHeading.Rotation());
        if(!C->SetActorLocationAndRotation(CourseStart,CourseHeading.Rotation(),false,nullptr,ETeleportType::TeleportPhysics))return false;
        M->SetMovementMode(MOVE_Walking);CruiseRecoverySerial=PC->ShoreRecoverySerial;CruiseAir=false;StableSeconds=LoadedSeconds=0;CourseMaxPitch=CourseMaxLift=0;
        CruiseDivePhase=0;CruiseDiveAt=CruiseDivePitch=0.;FlareRequested=FlareSeen=false;MaxVisibleFlap=MinVisibleFlap=MaxSpinePitch=MaxFlareRise=0;MinSignedPitch=9.;MaxSignedPitch=-9.;MinFlareSpeed=1e9;LastAirVelocity=FVector::ZeroVector;TouchdownVz=TouchdownNormal=0;
        CruiseStart=C->GetWorld()->GetTimeSeconds();DeckWarmAt=0;Stage=20;return true;
    }
    bool TickCruise(ACharacter* C){
        auto* M=C->GetCharacterMovement();const double T=C->GetWorld()->GetTimeSeconds();
        if(PC->ShoreRecoverySerial!=CruiseRecoverySerial)return End(false,TEXT("shore recovery interrupted the actual matched flight or landing"));
        CaptureIdle();if(CruiseCaptureFailed)return End(false,TEXT("capture write/readback failed"));
        if(Stage==20){
            if(!M->IsMovingOnGround()||T-CruiseStart<.25)return true;
            // Prime the actual screenshot readback/PNG path while grounded. It
            // is not counted as flight evidence. Both courses still run with
            // the real frame guard and the full live flight capture criteria.
            if(!CruiseWarmCaptureDone){
                const FString WarmPath=FPaths::ProjectSavedDir()/TEXT("KestrelGroundCaptureWarmup.png");
                if(!CruiseWarmCaptureRequested&&RequestCruiseCapture(WarmPath)){
                    CruiseWarmCaptureAt=FPlatformTime::Seconds();CruiseWarmCaptureRequested=true;
                    UE_LOG(LogTemp,Display,TEXT("KESTREL_CAPTURE_WARM request at ground"));
                }
                if(CruiseWarmCaptureRequested&&CaptureIdle()&&!CruiseCaptureFailed&&IFileManager::Get().FileExists(*WarmPath)){
                    CruiseWarmCaptureDone=true;DeckWarmAt=T;
                    UE_LOG(LogTemp,Display,TEXT("KESTREL_CAPTURE_WARM complete wall_ms=%.2f frame_ms=%.2f"),(FPlatformTime::Seconds()-CruiseWarmCaptureAt)*1000.,C->GetWorld()->GetDeltaSeconds()*1000.);
                }else if((CruiseWarmCaptureRequested&&FPlatformTime::Seconds()-CruiseWarmCaptureAt>8.)||T-CruiseStart>10.)return End(false,TEXT("ground screenshot warmup incomplete"));
                return true;
            }
            if(C->GetWorld()->GetDeltaSeconds()>.08f||DeckWarmAt==0)DeckWarmAt=T;
            if(T-DeckWarmAt<1.5)return true;
            if(CruiseWing&&(!PressThroughViewport(EKeys::LeftMouseButton)||Practice->FieldReadout().Mode!=Kestrel::ReadoutMode::GroundArmed))return End(false,TEXT("cruise mouse arm"));
            if(CalmCruise&&CruiseWing&&!Practice->ProbeAirComparison(7,T))return End(false,TEXT("private calm diagnostic refused"));
            PressThroughViewport(PC->BoundKey(EKeys::LeftShift),false);
            PressThroughViewport(PC->BoundKey(EKeys::W),false);
            CruiseStart=T;Stage=21;return true;
        }
        if(Stage==21){
            const double Along=FVector::DotProduct(C->GetActorLocation()-CourseDeckCenter,CourseHeading);
            if(M->IsFalling()){
                UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE early deck departure along=%.2f speed=%.2f dt=%.3f"),Along,M->Velocity.Size2D(),C->GetWorld()->GetDeltaSeconds());
                return End(false,TEXT("ran off deck before normal jump"));
            }
            // Baseline must clear the real deck, not jump back onto it.
            // Leave at least 270 cm for the 20 Hz observation cadence;
            // ordinary jump still has to clear the deck and land on terrain.
            if(M->Velocity.Size2D()<480.||Along<(NeutralCruise?515.:330.)){
                if(T-CruiseStart>4.)return End(false,TEXT("native sprint did not reach deck launch mark"));
                return true;
            }
            if(Along>610.)return End(false,TEXT("native jump reached invalid deck edge"));
            UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE launch mark=%.2f speed=%.2f"),Along,M->Velocity.Size2D());
            if(!PressThroughViewport(PC->BoundKey(EKeys::SpaceBar),false))return End(false,TEXT("cruise jump input"));
            CruiseStart=T;Stage=22;return true;
        }
        if(Stage==22){
            if(!M->IsFalling()){if(T-CruiseStart>1.5)return End(false,TEXT("cruise jump never left deck"));return true;}
            ReleaseKey(PC->BoundKey(EKeys::SpaceBar));ReleaseKey(PC->BoundKey(EKeys::LeftShift));
            // Preserve the original held-forward comparison. The separate
            // neutral trial releases W immediately after leaving the deck in
            // both arms, rather than comparing different pilot inputs.
            if(NeutralCruise)ReleaseKey(PC->BoundKey(EKeys::W));
            CourseTakeoff=C->GetActorLocation();AirStart=CruiseLast=T;CourseLastLog=T;CruiseAir=true;
            if(CruiseWing)FlightLaunchSpeed=M->Velocity.Size2D();else{
                BaseLaunchSpeed=M->Velocity.Size2D();NormalAirControl=M->AirControl;
                NormalFallBrake=M->BrakingDecelerationFalling;NormalFallFriction=M->FallingLateralFriction;
            }
            Stage=23;return true;
        }
        if(Stage==23){
            const auto V=M->Velocity;const double Dt=FMath::Clamp(T-CruiseLast,0.,.25);CruiseLast=T;
            if(M->IsFalling())LastAirVelocity=V;
            const double Dist=FVector::Dist2D(CourseTakeoff,C->GetActorLocation());
            const double Drop=CourseTakeoff.Z-C->GetActorLocation().Z;
            if(!CollisionProbe&&Practice->CourseTransportBlocked())return End(false,TEXT("post-contact course transport obstructed; no aligned continued flight witness"));
            if(CollisionPlaced){
                if(Practice->OpenFraction()==0.){
                    if(ThinObstacle.IsValid())ThinObstacle->Destroy();
                    UE_LOG(LogTemp,Display,TEXT("LIVING_THIN_OBSTACLE_RESPONSE folded=1 elapsed_s=%.3f"),T-CollisionStart);
                    // The external receipt also requires a collision log naming
                    // the actual fixture, not any unrelated fold.
                    return End(true,TEXT("isolated thin wing-obstacle response"));
                }
                if(T-CollisionStart>3.)return End(false,TEXT("thin obstacle did not trigger swept wing clearance"));
            }
            if(HitchInjected&&!HitchRecovered){
                if(!M->IsFalling()||Practice->OpenFraction()<.99||V.ContainsNaN()||V.Size()>10000.)return End(false,TEXT("induced hitch lost the loaded wing or produced invalid motion"));
                HitchRecovered=true;
                UE_LOG(LogTemp,Display,TEXT("LIVING_HITCH_RECOVERED requested=%.3f open=%.3f speed=%.3f"),HitchRequest,Practice->OpenFraction(),V.Size()*.01);
            }
            if(CruiseWing&&M->IsFalling()&&Practice->OpenFraction()>=.99){
                if(CalmCruise){const auto R=Practice->FieldReadout();if(!R.AirVerticalAvailable){const auto Pos=C->GetActorLocation();const auto Env=CourseIsland.IsValid()?CourseIsland->SampleEnvironment(Pos):FIslandSample{};UE_LOG(LogTemp,Warning,TEXT("KESTREL_CALM_MISSING pos=%s distance_m=%.3f height_m=%.3f environment_valid=%d floor_z=%.3f water=%d speed_ms=%.3f"),*Pos.ToCompactString(),Dist*.01,Practice->HeightAboveTerrainM(),int32(Env.bValid),Env.FloorZ,int32(Env.Water.Valid),V.Size()*.01);return End(false,TEXT("calm atmospheric sample absent"));}CalmPeakVertical=FMath::Max(CalmPeakVertical,FMath::Abs(R.LocalAirVerticalMs));++CalmSamples;}
                if(Practice->RearLinkGapCm()>3.)return End(false,TEXT("actual rendered rear sail anchor separated"));
                if(!CarrierAligned())return End(false,TEXT("pilot and wing separated during sustained flight"));
                const double ActualPitch=Practice->SpinePitchDegrees();
                const double ExpectedPitch=FMath::Clamp(Practice->WingPitchDegrees()*(Practice->WingPitchDegrees()<0.?.50:.32),-22.,8.)*Practice->VisualFraction();
                MaxSpinePitch=FMath::Max(MaxSpinePitch,FMath::Abs(ActualPitch));
                MinSignedPitch=FMath::Min(MinSignedPitch,ActualPitch);MaxSignedPitch=FMath::Max(MaxSignedPitch,ActualPitch);
                MaxVisibleFlap=FMath::Max(MaxVisibleFlap,Practice->FlapDegrees());MinVisibleFlap=FMath::Min(MinVisibleFlap,Practice->FlapDegrees());
                if(MaxSpinePitch>22.05||FMath::Abs(ActualPitch-ExpectedPitch)>.15)return End(false,TEXT("visible carrier pitch did not follow bounded aerodynamic attitude"));
                if(FlareProbe&&!FlareRequested&&Practice->FieldReadout().FlareReady){
                    ReleaseKey(PC->BoundKey(EKeys::W));PressThroughViewport(PC->BoundKey(EKeys::S),false);FlareRequested=true;FlareInputAt=T;FlareArmZ=C->GetActorLocation().Z;
                    UE_LOG(LogTemp,Display,TEXT("KESTREL_FLARE input S at height %.2f speed %.2f"),Practice->HeightAboveTerrainM(),V.Size2D()*.01);
                }
                if(FlareRequested){
                    MaxFlareRise=FMath::Max(MaxFlareRise,C->GetActorLocation().Z-FlareArmZ);
                    MinFlareSpeed=FMath::Min(MinFlareSpeed,Practice->FieldReadout().AirspeedMs);
                    if(MaxFlareRise>150.||MinFlareSpeed<8.5)return End(false,TEXT("landing flare ballooned or stalled"));
                }
                if(FlareRequested&&Practice->Flaring()&&Practice->FlapDegrees()>15.){
                    FlareSeen=true;
                    const auto Shot=FPaths::ProjectSavedDir()/TEXT("KestrelNativeFlare.png");
                    if(!IFileManager::Get().FileExists(*Shot))RequestCruiseCapture(Shot);
                    UE_LOG(LogTemp,Display,TEXT("KESTREL_FLARE active seconds=%.3f visible flap=%.2f spine=%.2f vertical=%.2f"),T-FlareInputAt,Practice->FlapDegrees(),Practice->SpinePitchDegrees(),V.Z*.01);
                }
                LoadedSeconds+=Dt;
                // The launch-hold W is now true neutral. Do not manufacture a
                // negative flap witness from that input: explicitly release
                // and re-press W after establishing ordinary sustained glide.
                // This is a real test-pilot maneuver, not a game control assist.
                if(!NeutralCruise&&!SwoopTrial&&!FlareProbe){
                    if(CruiseDivePhase==0&&(StableSeconds>=3.||(HitchRequest>0.&&HitchRecovered&&LoadedSeconds>=3.))&&Practice->HeightAboveTerrainM()>18.&&CaptureIdle()&&(!HitchRequest||HitchRecovered)){
                        ReleaseKey(PC->BoundKey(EKeys::W));CruiseDivePhase=1;CruiseDiveAt=T;
                        UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE_DIVE release_launch_W=1 stable_s=%.3f height_m=%.3f loaded_s=%.3f"),StableSeconds,Practice->HeightAboveTerrainM(),LoadedSeconds);
                    }else if(CruiseDivePhase==1&&T-CruiseDiveAt>.15){
                        if(!PressThroughViewport(PC->BoundKey(EKeys::W),false))return End(false,TEXT("intentional fresh W not consumed"));
                        CruiseDivePhase=2;CruiseDiveAt=T;CruiseDivePitch=Practice->WingPitchDegrees();
                        UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE_DIVE_INPUT fresh_W=1 pitch_deg=%.3f airspeed_ms=%.3f"),CruiseDivePitch,Practice->FieldReadout().AirspeedMs);
                    }else if(CruiseDivePhase==2){
                        if(Practice->FlapDegrees()< -12.&&T-CruiseDiveAt>.20&&CaptureIdle()){
                            UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE_DIVE_WITNESS flap_deg=%.3f pitch_deg=%.3f airspeed_ms=%.3f"),Practice->FlapDegrees(),Practice->WingPitchDegrees(),Practice->FieldReadout().AirspeedMs);
                            if(!RequestCruiseCapture(FPaths::ProjectSavedDir()/TEXT("KestrelNativeExplicitDive.png")))return End(false,TEXT("actual intentional-dive capture unavailable"));
                            ReleaseKey(PC->BoundKey(EKeys::W));
                            CruiseDiveAt=T;
                            if(Practice->FlapDegrees()<0.){
                                if(!PressThroughViewport(PC->BoundKey(EKeys::S),false))return End(false,TEXT("test pilot recovery input not consumed"));
                                CruiseDivePhase=3;
                            }else{CruiseDivePhase=4;UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE_DIVE_RECOVERY pilot_released=1 pitch_deg=%.3f"),Practice->WingPitchDegrees());}
                        }else if(T-CruiseDiveAt>1.5)return End(false,TEXT("fresh W did not move actual trailing edge"));
                    }else if(CruiseDivePhase==3){
                        if(Practice->FlapDegrees()>=0.){
                            ReleaseKey(PC->BoundKey(EKeys::S));CruiseDivePhase=4;
                            UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE_DIVE_RECOVERY pilot_released=1 pitch_deg=%.3f"),Practice->WingPitchDegrees());
                        }else if(T-CruiseDiveAt>1.5)return End(false,TEXT("manual W-to-S pitch recovery not witnessed"));
                    }
                }
                if(SwoopTrial){
                    const double AirSpeed=Practice->FieldReadout().AirspeedMs;
                                        if(!SwoopDiveReleased&&LoadedSeconds>.35){ReleaseKey(PC->BoundKey(EKeys::W));SwoopDiveReleased=true;SwoopDiveReleaseAt=T;}
                    if(SwoopDiveReleased&&!SwoopDivePressed&&T-SwoopDiveReleaseAt>.15){PressThroughViewport(PC->BoundKey(EKeys::W),false);SwoopDivePressed=true;}
                    const double TriggerSpeed=HighDiveTrial?40.:20.;
                    if(!SwoopInput&&SwoopDivePressed&&AirSpeed>=TriggerSpeed&&V.Z<(HighDiveTrial?-800.:-300.)&&Practice->HeightAboveTerrainM()>(HighDiveTrial?80.:35.)){
                        ReleaseKey(PC->BoundKey(EKeys::W));PressThroughViewport(PC->BoundKey(EKeys::S),false);
                        SwoopInput=true;SwoopStart=T;SwoopStartSpeed=AirSpeed;SwoopLowZ=C->GetActorLocation().Z;
                        UE_LOG(LogTemp,Display,TEXT("LIVING_SWOOP_INPUT airspeed=%.3f sink=%.3f height=%.3f"),AirSpeed,V.Z*.01,Practice->HeightAboveTerrainM());
                    }
                    if(SwoopInput&&!SwoopReleased){
                        SwoopLowZ=FMath::Min(SwoopLowZ,C->GetActorLocation().Z);
                        SwoopRise=FMath::Max(SwoopRise,(C->GetActorLocation().Z-SwoopLowZ)*.01);
                        SwoopClimb=FMath::Max(SwoopClimb,V.Z*.01);
                        SwoopMinSpeed=FMath::Min(SwoopMinSpeed,AirSpeed);
                        // Timestamp, world elevation, velocity and airspeed are the same actual probe tick.
                        // Include the exact final pull sample before controls change; the ordinary component
                        // ten-frame telemetry can miss a useful climb by up to a sixth of a second.
                        UE_LOG(LogTemp,Display,TEXT("LIVING_SWOOP_SAMPLE time=%.6f altitude_m=%.5f velocity_ms=(%.5f,%.5f,%.5f) airspeed_ms=%.5f held=%d"),T-SwoopStart,C->GetActorLocation().Z*.01,V.X*.01,V.Y*.01,V.Z*.01,V.Size()*.01,int(PC->IsInputKeyDown(PC->BoundKey(EKeys::S))));
                        const double Rise=(C->GetActorLocation().Z-SwoopLowZ)*.01;
                        // The private calm arm proves zero wind, so the live current velocity is
                        // the exact airspeed at this native sample, rather than the previous physics readout.
                        if(V.Size()*.01>=12.&&Rise>SwoopRetainedRise){SwoopRetainedRise=Rise;SwoopRetainedSpeed=V.Size()*.01;}
                        const double TargetRise=HighDiveTrial?5.:3.;
                        if(SwoopClimb>.6&&SwoopRetainedRise>=TargetRise&&CaptureIdle()&&!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("KestrelNativeSwoop.png"))))RequestCruiseCapture(FPaths::ProjectSavedDir()/TEXT("KestrelNativeSwoop.png"));
                        if((SwoopClimb>.6&&SwoopRetainedRise>=TargetRise&&SwoopStartSpeed-SwoopMinSpeed>1.&&T-SwoopStart>2.5)||T-SwoopStart>(HighDiveTrial?6.5:5.)||AirSpeed<9.2){ReleaseKey(PC->BoundKey(EKeys::S));PressThroughViewport(PC->BoundKey(EKeys::W),false);SwoopReleased=true;
                            UE_LOG(LogTemp,Display,TEXT("LIVING_SWOOP_RECOVERY rise_m=%.3f climb_ms=%.3f speed_before=%.3f speed_min=%.3f height=%.3f"),SwoopRise,SwoopClimb,SwoopStartSpeed,SwoopMinSpeed,Practice->HeightAboveTerrainM());}
                    }
                    // After the pull-up, trim with the ordinary W key and
                    // release it at level glide. Holding W to touchdown was a
                    // second full dive, not a demonstration of recovered flight.
                    if(SwoopReleased&&!SwoopTrimReleased&&Practice->WingPitchDegrees()<=Kestrel::SwoopCorridor(HighDiveTrial).PostRecoveryTrimDeg){
                        ReleaseKey(PC->BoundKey(EKeys::W));SwoopTrimReleased=true;
                        UE_LOG(LogTemp,Display,TEXT("LIVING_SWOOP_TRIM released=1 pitch_deg=%.3f height=%.3f"),Practice->WingPitchDegrees(),Practice->HeightAboveTerrainM());}
                }
                if(CollisionProbe&&!CollisionPlaced&&LoadedSeconds>1.5&&Practice->HeightAboveTerrainM()>12.&&CaptureIdle()){
                    FVector Point;FQuat ObstacleRotation;if(!Practice->ProbeThinObstaclePlacement(Point,ObstacleRotation))return End(false,TEXT("actual wing panel placement unavailable"));
                    auto* A=C->GetWorld()->SpawnActor<AActor>();if(!A)return End(false,TEXT("thin obstacle fixture allocation"));
                    A->Rename(TEXT("LivingAirThinObstacle"));ThinObstacle=A;
                    auto* Box=NewObject<UBoxComponent>(A);A->SetRootComponent(Box);A->AddInstanceComponent(Box);
                    Box->SetBoxExtent(FVector(1.,45.,160.));Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();
                    A->SetActorLocationAndRotation(Point,ObstacleRotation.Rotator());CollisionPlaced=true;CollisionStart=T;
                    UE_LOG(LogTemp,Display,TEXT("LIVING_THIN_OBSTACLE_ARM actual=1 thickness_cm=2.0 point=%s speed_ms=%.3f"),*Point.ToCompactString(),V.Size()*.01);
                }
                if(HitchRequest>0.&&!HitchInjected&&LoadedSeconds>1.1&&Practice->HeightAboveTerrainM()>15.&&CaptureIdle()){
                    HitchInjected=true;
                    UE_LOG(LogTemp,Display,TEXT("LIVING_HITCH_INJECT requested=%.3f height=%.3f"),HitchRequest,Practice->HeightAboveTerrainM());
                    // Private offscreen development probe only. Make a genuine
                    // game-thread stall; do not inject a synthetic movement tick.
                    const double WallStart=FPlatformTime::Seconds();FPlatformProcess::SleepNoStats(float(HitchRequest));
                    const auto* WS=C->GetWorld()->GetWorldSettings();
                    UE_LOG(LogTemp,Display,TEXT("LIVING_HITCH_WALL actual=%.6f world_cap=%.6f dilation=%.6f"),FPlatformTime::Seconds()-WallStart,WS?double(WS->MaxUndilatedFrameTime):0.,WS?double(WS->GetEffectiveTimeDilation()):0.);return true;
                }
                if(LoadedSeconds>1.4&&V.Size2D()>300.){
                    double RenderedYaw=0.;
                    if(!Practice->ReadRenderedFlightHeadingDegrees(RenderedYaw))
                        return End(false,TEXT("actual rendered wing/pilot heading missing or misaligned"));
                    const double StateError=FMath::Abs(FMath::FindDeltaAngleDegrees(Practice->FlightHeadingDegrees(),V.Rotation().Yaw));
                    const double RenderedError=FMath::Abs(FMath::FindDeltaAngleDegrees(RenderedYaw,V.Rotation().Yaw));
                    const double Error=FMath::Max(StateError,RenderedError);
                    if(Error>MaxGroundYawError){MaxGroundYawError=Error;UE_LOG(LogTemp,Display,TEXT("KESTREL_COURSE_PEAK yaw_error_deg=%.3f yaw_deg=%.3f velocity_yaw_deg=%.3f speed_ms=%.3f bank_deg=%.3f height_m=%.3f rendered_yaw_deg=%.3f state_error_deg=%.3f rendered_error_deg=%.3f"),Error,Practice->FlightHeadingDegrees(),V.Rotation().Yaw,V.Size()*.01,Practice->WingBankDegrees(),Practice->HeightAboveTerrainM(),RenderedYaw,StateError,RenderedError);}
                    ++GroundYawSamples;
                }
                const double Pitch=FMath::Abs(Practice->WingPitchDegrees());
                CourseMaxPitch=FMath::Max(CourseMaxPitch,Pitch);CourseMaxLift=FMath::Max(CourseMaxLift,Practice->LastLiftNewtons());
                if(Pitch<40.&&V.Size2D()>300.&&V.Z<100.&&V.Z>-650.)StableSeconds+=Dt;
                if(StableSeconds>=1.5&&!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("KestrelNativeCruise.png"))))
                    RequestCruiseCapture(FPaths::ProjectSavedDir()/TEXT("KestrelNativeCruise.png"));
                else if(StableSeconds>=.65&&CruiseShots<16&&T-LastCruiseShot>=.55&&CaptureIdle()){
                    const auto Shot=FPaths::ProjectSavedDir()/FString::Printf(TEXT("KestrelCruiseMotion-%03d.png"),CruiseShots);
                    if(!RequestCruiseCapture(Shot))return End(false,TEXT("capture request refused"));
                    UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE_FRAME frame=%d seconds=%.3f range_cm=%.2f pitch=%.2f"),CruiseShots,T-AirStart,Dist,Pitch);
                    ++CruiseShots;LastCruiseShot=T;
                }
            }
            if(T-CourseLastLog>=.5){CourseLastLog=T;UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE wing=%d t=%.2f range=%.2f drop=%.2f speed=%.2f vz=%.2f pitch=%.1f open=%.3f stable=%.2f rear_gap_cm=%.3f"),int(CruiseWing),T-AirStart,Dist,Drop,V.Size2D(),V.Z,Practice->WingPitchDegrees(),Practice->OpenFraction(),StableSeconds,Practice->RearLinkGapCm());}
            if(!M->IsFalling()&&CruiseAir){
                // The real island rises and falls. A fixed 30 m drop is not a
                // landing criterion; prove native walkable contact outside the
                // test deck, at the sampled terrain, with no water or teleport.
                const auto& Floor=M->CurrentFloor;
                const auto Land=CourseIsland.IsValid()?CourseIsland->SampleEnvironment(C->GetActorLocation()):FIslandSample{};
                const auto Foot=Floor.HitResult.ImpactPoint;
                const bool Dry=Land.bValid&&(!Land.Water.Valid||Land.Water.SurfaceZ<=Foot.Z+10.);
                const bool Terrain=Land.bValid&&FMath::Abs(Foot.Z-Land.FloorZ)<150.;
                const bool Deck=Floor.HitResult.GetActor()==LaunchPlatform.Get();
                const double Along=FVector::DotProduct(C->GetActorLocation()-CourseDeckCenter,CourseHeading);
                UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE ground mode=%d walkable=%d deck=%d dry=%d terrain=%d floor=%s expected_z=%.2f drop=%.2f along=%.2f contact=%s"),int(M->MovementMode),int(Floor.IsWalkableFloor()),int(Deck),int(Dry),int(Terrain),*Foot.ToCompactString(),Land.FloorZ,Drop,Along,*GetNameSafe(Floor.HitResult.GetActor()));
                if(!M->IsMovingOnGround()||!Floor.IsWalkableFloor()||Deck||!Dry||!Terrain||Drop<=0.||Along<=650.)return End(false,TEXT("cruise did not establish walkable dry terrain contact outside deck"));
                TouchdownVz=LastAirVelocity.Z*.01;TouchdownNormal=FVector::DotProduct(LastAirVelocity,Floor.HitResult.ImpactNormal)*.01;
                UE_LOG(LogTemp,Display,TEXT("KESTREL_TOUCHDOWN wing=%d flare=%d last_vertical_ms=%.3f last_normal_ms=%.3f balloon_cm=%.2f min_flare_speed=%.2f"),int(CruiseWing),int(FlareRequested),TouchdownVz,TouchdownNormal,MaxFlareRise,MinFlareSpeed);
                if(!CruiseWing){
                    ReleaseKey(PC->BoundKey(EKeys::W));
                    BaseRange=Dist;BaseTime=T-AirStart;CruiseWing=true;
                    UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE baseline seconds=%.2f range_cm=%.2f launch_speed=%.2f"),BaseTime,BaseRange,BaseLaunchSpeed);
                    if(!ResetCruise(C))return End(false,TEXT("matched deck reset"));return true;
                }
                ReleaseKey(PC->BoundKey(EKeys::W));if(FlareRequested)ReleaseKey(PC->BoundKey(EKeys::S));
                UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE landing seconds=%.2f range_cm=%.2f baseline_seconds=%.2f baseline_range_cm=%.2f loaded=%.2f stable=%.2f max_pitch=%.1f max_lift=%.1f launch_speed=%.2f baseline_launch_speed=%.2f"),T-AirStart,Dist,BaseTime,BaseRange,LoadedSeconds,StableSeconds,CourseMaxPitch,CourseMaxLift,FlightLaunchSpeed,BaseLaunchSpeed);
                if(FMath::Abs(FlightLaunchSpeed-BaseLaunchSpeed)>180.||LoadedSeconds<5.||StableSeconds<3.||Dist<2500.||Dist<BaseRange*1.5||T-AirStart<BaseTime+2.||CourseMaxLift<100.)
                    return End(false,TEXT("sustained glide did not outperform matched folded descent"));
                CruiseStart=T;Stage=24;return true;
            }
            if(T-AirStart>((SwoopTrial||(!FlareProbe&&!CalmCruise&&!CollisionProbe))?90.:45.))return End(false,TEXT("cruise failed to reach landing"));
            return true;
        }
        if(Stage==24){
            if(!CaptureIdle()){if(T-CruiseStart>8.)return End(false,TEXT("capture writer did not finish"));return true;}
            if(Practice->VisualFraction()==0.&&Practice->OpenFraction()==0.&&Practice->FieldReadout().LiftN==0.){
                if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("KestrelNativeCruise.png"))))return End(false,TEXT("cruise screenshot missing"));
                if(!FMath::IsNearlyEqual(M->AirControl,NormalAirControl)||!FMath::IsNearlyEqual(M->BrakingDecelerationFalling,NormalFallBrake)||!FMath::IsNearlyEqual(M->FallingLateralFriction,NormalFallFriction))
                    return End(false,TEXT("native walking/ordinary falling response not restored"));
                if(!NeutralCruise&&((!FlareProbe&&MinVisibleFlap>-10.)||MaxSpinePitch>22.05||MaxSignedPitch-MinSignedPitch<1.))return End(false,TEXT("native commanded trailing edge or gentle carrier pitch not witnessed"));
                if(!NeutralCruise&&!SwoopTrial&&!FlareProbe&&(CruiseDivePhase!=4||!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("KestrelNativeExplicitDive.png")))))return End(false,TEXT("deliberate fresh-W trailing edge demonstration missing"));
                if(!NeutralCruise){UE_LOG(LogTemp,Display,TEXT("KESTREL_PITCH PASS rendered degrees min=%.2f max=%.2f with preserved carrier and independent flaps"),MinSignedPitch,MaxSignedPitch);}
                if(!Restored(C))return End(false,TEXT("ordinary pilot transform or rotation settings not restored at touchdown"));
                UE_LOG(LogTemp,Display,TEXT("KESTREL_CARRIER heading_error=%.3f normal_error=%.3f anchor_gap_cm=%.3f"),MaxHeadingError,MaxNormalError,MaxAnchorGap);
                if(FlareProbe){
                    if(!FlareRequested||!FlareSeen||MaxVisibleFlap<15.||!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("KestrelNativeFlare.png"))))return End(false,TEXT("native manual flare not witnessed"));
                    const auto& Contact=Practice->LastLandingResult();
                    if(!Contact.Valid||!Contact.Gentle||FMath::Abs(TouchdownVz)>2.5||MaxFlareRise>150.||MinFlareSpeed<8.5)return End(false,TEXT("flare terrain-normal touchdown too hard or insufficient control"));
                    UE_LOG(LogTemp,Display,TEXT("KESTREL_FLARE PASS explicit S input, articulated trailing flaps max %.2f deg, bounded carrier pitch %.2f deg, clean terrain landing"),MaxVisibleFlap,MaxSpinePitch);
                }
                if(HitchRequest>0.){
                    if(!HitchInjected||!HitchRecovered)return End(false,TEXT("requested loaded-flight hitch was not witnessed"));
                    UE_LOG(LogTemp,Display,TEXT("LIVING_HITCH_PASS requested=%.3f landed_and_restored=1"),HitchRequest);
                }
                if(CruiseShots<5)return End(false,TEXT("insufficient sustained cruise frames"));
                UE_LOG(LogTemp,Display,TEXT("KESTREL_GROUND_COURSE samples=%d max_yaw_error_deg=%.2f"),GroundYawSamples,MaxGroundYawError);
                if(GroundYawSamples<10||MaxGroundYawError>12.5)return End(false,TEXT("visible yaw crabbed away from ground travel"));
                for(int I=0;I<CruiseShots;++I)if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("KestrelCruiseMotion-%03d.png"),I))))return End(false,TEXT("cruise frame was not captured"));
                if(SwoopTrial){
                    if(!SwoopInput||!SwoopReleased||!SwoopTrimReleased||SwoopRetainedRise<(HighDiveTrial?5.:3.)||SwoopRetainedSpeed<12.||SwoopClimb<.6||SwoopMinSpeed>SwoopStartSpeed-1.||!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("KestrelNativeSwoop.png"))))return End(false,TEXT("native meaningful energy exchange at retained airspeed not witnessed"));
                    UE_LOG(LogTemp,Display,TEXT("LIVING_SWOOP PASS rise_m=%.3f climb_ms=%.3f speed_before=%.3f speed_min=%.3f dry_landing=1 retained_rise_m=%.3f retained_speed_ms=%.3f"),SwoopRise,SwoopClimb,SwoopStartSpeed,SwoopMinSpeed,SwoopRetainedRise,SwoopRetainedSpeed);
                }
                if(CalmCruise){if(CalmSamples<20||CalmPeakVertical>.001)return End(false,TEXT("actual controlled calm atmosphere was nonzero or missing"));UE_LOG(LogTemp,Display,TEXT("LIVING_CALM PASS samples=%d maximum_vertical_ms=%.6f dry_descent=1"),CalmSamples,CalmPeakVertical);}
                if(NeutralCruise){UE_LOG(LogTemp,Display,TEXT("LIVING_NEUTRAL_CRUISE PASS solid-deck native sprint/jump, released W in both matched trials, sustained loaded wing, dry landing"));}
                else {UE_LOG(LogTemp,Display,TEXT("KESTREL_CRUISE PASS solid-deck native sprint and jump, held-forward flight, matched folded baseline, sustained glide, clean native landing"));}
                return End(true,TEXT("sustained controlled flight"));
            }
            if(T-CruiseStart>4.)return End(false,TEXT("cruise landing did not fold"));
        }
        return true;
    }
    bool End(bool Pass,const TCHAR* Reason){if(CruiseCaptureHandle.IsValid()){UGameViewportClient::OnScreenshotCaptured().Remove(CruiseCaptureHandle);CruiseCaptureHandle.Reset();}if(CruiseCaptureWrite.IsValid())CruiseCaptureWrite.Wait();if(Practice.IsValid())Practice->Stop();UE_LOG(LogTemp,Display,TEXT("KESTREL_NATIVE_PROBE %s %s max_lift=%.2f"),Pass?TEXT("PASS"):TEXT("FAIL"),Reason,MaxLift);FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);return false;}
    bool PressThroughViewport(FKey Key,bool ReleaseImmediately=true)
    {
        if(!PC.IsValid()||!PC->GetGameInstance()||!PC->GetLocalPlayer())return false;
        auto* ViewportClient=PC->GetGameInstance()->GetGameViewportClient();
        if(!ViewportClient||!ViewportClient->Viewport)return false;
        auto& Mapper=IPlatformInputDeviceMapper::Get();
        const auto Device=Mapper.GetPrimaryInputDeviceForUser(PC->GetLocalPlayer()->GetPlatformUserId());
        const bool Fullscreen=ViewportClient->Viewport->IsFullscreen();
        const bool Consumed=ViewportClient->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Pressed,1.f,-1,Device,false,ViewportClient->Viewport));
        if(ReleaseImmediately)ViewportClient->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Released,0.f,-1,Device,false,ViewportClient->Viewport));
        UE_LOG(LogTemp,Display,TEXT("KESTREL_NATIVE_INPUT key=%s consumed=%d fullscreen_changed=%d"),*Key.ToString(),Consumed,int(Fullscreen!=ViewportClient->Viewport->IsFullscreen()));
        return Consumed&&Fullscreen==ViewportClient->Viewport->IsFullscreen();
    }
    void ReleaseJump()
    {
        if(LowJumpReleased||!PC.IsValid()||!PC->GetGameInstance()||!PC->GetLocalPlayer())return;
        auto* V=PC->GetGameInstance()->GetGameViewportClient();if(!V||!V->Viewport)return;
        const auto D=IPlatformInputDeviceMapper::Get().GetPrimaryInputDeviceForUser(PC->GetLocalPlayer()->GetPlatformUserId());
        V->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::SpaceBar),IE_Released,0.f,-1,D,false,V->Viewport));
        LowJumpReleased=true;
    }
    void SampleMotion(double Now)
    {
        if(MotionShots>=32||Now-LastMotionAt<.12||FScreenshotRequest::IsScreenshotRequested())return;
        const FString Shot=FPaths::ProjectSavedDir()/FString::Printf(TEXT("KestrelMotion-%03d.png"),MotionShots);
        if(IFileManager::Get().FileExists(*Shot))return;
        FScreenshotRequest::RequestScreenshot(Shot,false,false,false);
        UE_LOG(LogTemp,Display,TEXT("KESTREL_MOTION frame=%d seconds=%.3f visual=%.3f"),MotionShots,Now-Start,Practice->VisualFraction());
        ++MotionShots;LastMotionAt=Now;
    }
    bool SurveyAtmosphere(ACharacter* C,AIsland* Land){
        // Actual accepted terrain, same location and clock, paired diagnostic
        // wind inputs. Not a flight result or mutation of the regional weather.
        double strongest=0.;int32 samples=0;FVector best{};double along=0.,reverse=0.,calm=0.;
        int32 CanopyColumns=0,DenseColumns=0,OpenColumns=0,ProfileQueries=0,HeatedQueries=0,HeatedCores=0;
        double HeatedMillis=0.,HeatedWorst=0.;
        double FloorMin=1.,CrownAtDense=0.,QueryMillis=0.,WorstMillis=0.;FVector DenseAt{};
        const auto Timed=[&](const FVector& Pos){const auto Begin=FPlatformTime::Seconds();const auto A=Land->SampleAtmosphere(Pos);const double Ms=(FPlatformTime::Seconds()-Begin)*1000.;QueryMillis+=Ms;WorstMillis=FMath::Max(WorstMillis,Ms);++ProfileQueries;return A;};
        for(int y=-8;y<=8;++y)for(int x=-8;x<=8;++x){
            FVector p=C->GetActorLocation()+FVector(x*2400.,y*2400.,0.);
            auto c=Land->SampleEnvironment(p);if(!c.bValid||c.FloorZ<Land->GetActorLocation().Z+200.)continue;
            // Same native terrain column, same accepted weather authority, at
            // floor and above canopy. Never infer canopy from visible foliage.
            if(x%2==0&&y%2==0){
                FVector Low=p,High=p;Low.Z=c.FloorZ+150.;High.Z=c.FloorZ+3000.;
                const auto Ground=Timed(Low),Above=Timed(High);
                if(Ground.Valid&&Above.Valid&&Ground.CanopyAvailable&&Above.CanopyAvailable){
                    ++CanopyColumns;if(Ground.CanopyExposure>.90)++OpenColumns;
                    if(Ground.CanopyExposure<.65&&Above.CanopyExposure>.98){++DenseColumns;if(Ground.CanopyExposure<FloorMin){FloorMin=Ground.CanopyExposure;CrownAtDense=Above.CanopyExposure;DenseAt=Low;}}
                }
            }
            p.Z=c.FloorZ+1800.;c=Land->SampleEnvironment(p);if(!c.bValid)continue;
            const auto actual=Land->SampleAtmosphere(p,c);if(!actual.Valid||!actual.TerrainAvailable)continue;
            if(x%2==0&&y%2==0){auto Clear=c;
                // Advance only the copied diagnostic snapshot far enough for
                // finite thermal generations to exist, not the actual world.
                Clear.ServerSeconds=c.ServerSeconds+120.;Clear.Wind=Land->WindAt(Clear.ServerSeconds);Clear.Gust=Land->GustAt(p,Clear.ServerSeconds);
                Clear.Climate=Land->ClimateAt(Clear.ServerSeconds);Clear.Climate.Elevation=70.f;Clear.Climate.CloudCover=-1.f;Clear.Wetness=0.;
                const auto Beg=FPlatformTime::Seconds();const auto Heated=Land->SampleAtmosphere(p,Clear);const double Ms=(FPlatformTime::Seconds()-Beg)*1000.;
                if(Heated.Valid){++HeatedQueries;if(Heated.PrimaryThermalId)++HeatedCores;HeatedMillis+=Ms;HeatedWorst=FMath::Max(HeatedWorst,Ms);}}
            ++samples;const double magnitude=FMath::Abs(actual.RidgeMs);
            if(magnitude<=strongest)continue;
            auto opposite=c;opposite.Wind=-c.Wind;
            auto still=c;still.Wind=FVector2D::ZeroVector;still.Gust=0.;
            const auto back=Land->SampleAtmosphere(p,opposite);const auto zero=Land->SampleAtmosphere(p,still);
            if(!back.Valid||!zero.Valid)continue;
            strongest=magnitude;best=p;along=actual.RidgeMs;reverse=back.RidgeMs;calm=zero.RidgeMs;
        }
        UE_LOG(LogTemp,Display,TEXT("LIVING_AIR_SURVEY terrain_samples=%d site=%s ridge=%.4f reversed=%.4f calm_ridge=%.4f diagnostic_only=1"),samples,*best.ToCompactString(),along,reverse,calm);
        UE_LOG(LogTemp,Display,TEXT("LIVING_AIR_QUERY_COST actual_queries=%d total_ms=%.4f mean_ms=%.6f max_ms=%.6f includes_environment=1 not_fps=1"),ProfileQueries,QueryMillis,ProfileQueries?QueryMillis/ProfileQueries:0.,WorstMillis);
        UE_LOG(LogTemp,Display,TEXT("LIVING_AIR_HEATED_QUERY_COST controlled_clear_samples=%d positive_core_hits=%d total_ms=%.4f mean_ms=%.6f max_ms=%.6f actual_terrain=1 not_fps=1"),HeatedQueries,HeatedCores,HeatedMillis,HeatedQueries?HeatedMillis/HeatedQueries:0.,HeatedWorst);
        UE_LOG(LogTemp,Display,TEXT("LIVING_AIR_CANOPY %s known_columns=%d dense=%d open=%d floor_exposure=%.4f above_exposure=%.4f site=%s"),DenseColumns&&OpenColumns?TEXT("PASS"):TEXT("UNQUALIFIED"),CanopyColumns,DenseColumns,OpenColumns,FloorMin,CrownAtDense,*DenseAt.ToCompactString());
        if(CanopySurvey){if(CueSurvey){
            // Private visual fixture only: locate an actual open, dry terrain
            // column with a weak real thermal at normal third-person camera
            // height. Keep the ordinary camera offset; no synthetic material.
            const auto* Manager=PC->PlayerCameraManager.Get();
            if(Manager){const FVector Offset=Manager->GetCameraLocation()-C->GetActorLocation();
                const double Half=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),Radius=C->GetCapsuleComponent()->GetScaledCapsuleRadius();
                const FCollisionQueryParams Params(SCENE_QUERY_STAT(KestrelCueSite),false,C);double Best=-1.;FVector Here=C->GetActorLocation();
                for(int Y=-6;Y<=6;++Y)for(int X=-6;X<=6;++X){
                    FVector P=C->GetActorLocation()+FVector(X*1600.,Y*1600.,0.);FVector Normal;const auto Ground=Land->SampleContact(P,&Normal);
                    if(!Ground.bValid||Normal.Z<.8||(Ground.Water.Valid&&Ground.Water.SurfaceZ>Ground.FloorZ+10.))continue;
                    P.Z=Ground.FloorZ+Half+6.;if(C->GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Radius,Half),Params))continue;
                    const auto Eye=P+Offset;const auto Snapshot=Land->SampleEnvironment(Eye);if(!Snapshot.bValid)continue;
                    for(double Epoch:{120.,240.,360.,480.,600.}){auto H=Snapshot;H.ServerSeconds+=Epoch;H.Wind=Land->WindAt(H.ServerSeconds);H.Gust=Land->GustAt(Eye,H.ServerSeconds);H.Climate=Land->ClimateAt(H.ServerSeconds);H.Climate.Elevation=70.f;H.Climate.CloudCover=-1.f;H.Wetness=0.;const auto Warm=Land->SampleAtmosphere(Eye,H);
                        if(!Warm.Valid||!Warm.CanopyAvailable||Warm.CanopyExposure<.75||Warm.ThermalMs<.2||Warm.ThermalMs>1.||Warm.Wind.z<=.1)continue;
                        const double Rank=Warm.CanopyExposure*3.+Warm.ThermalMs-.00001*FVector::Dist2D(P,C->GetActorLocation());if(Rank>Best){Best=Rank;Here=P;}}
                }
                if(Best>=0.){C->GetCharacterMovement()->StopMovementImmediately();C->SetActorLocation(Here,false,nullptr,ETeleportType::TeleportPhysics);C->GetCharacterMovement()->SetMovementMode(MOVE_Falling);UE_LOG(LogTemp,Display,TEXT("LIVING_CUE_SITE actual_ground=%s candidate_score=%.3f diagnostic_reposition=1"),*Here.ToCompactString(),Best);}
                else UE_LOG(LogTemp,Display,TEXT("LIVING_CUE_SITE no nearby screened weak core; retaining current actual camera"));
            }
            Stage=48;NaturalTime=FPlatformTime::Seconds();return true;
        }if(!DenseColumns||!OpenColumns)return End(false,TEXT("native Wildwood open-versus-dense canopy evidence unavailable"));return End(true,TEXT("native Wildwood floor and above-canopy air comparison"));}
        if(samples<20||strongest<.2||along*reverse>=0.||FMath::Abs(calm)>.001)return End(false,TEXT("Living Air actual terrain reversal unavailable"));
        UE_LOG(LogTemp,Display,TEXT("LIVING_AIR_SURVEY PASS real terrain sampled, reversed orographic component, calm ridge zero"));
        return End(true,TEXT("native atmospheric query diagnostic"));
    }
    bool Tick(float){
        TArray<FString> Leases;IFileManager::Get().FindFiles(Leases,*(Root/TEXT("lease-*")),true,false);
        if(!Leases.IsEmpty()||IFileManager::Get().FileExists(*Signal)){if(CruiseCaptureHandle.IsValid()){UGameViewportClient::OnScreenshotCaptured().Remove(CruiseCaptureHandle);CruiseCaptureHandle.Reset();}if(CruiseCaptureWrite.IsValid())CruiseCaptureWrite.Wait();UE_LOG(LogTemp,Display,TEXT("GENESIS_SMOKE YIELD player launch"));FPlatformMisc::RequestExitWithStatus(false,75);return false;}
        const double Now=FPlatformTime::Seconds();if(Now-Start>((LivingSoar||Expedition||CanopySurvey)?210.:75.))return End(false,TEXT("timeout"));
        if(!PC.IsValid()||!HUD.IsValid())return End(false,TEXT("controller missing"));
        auto* C=PC->GetCharacter();if(!C||!C->GetWorld()||!C->GetCharacterMovement())return true;
        if(CueSurvey&&Stage==48){
            if(Now-NaturalTime>15.)return End(false,TEXT("weak cue diagnostic site did not settle"));
            if(Now-NaturalTime<2.||!C->GetCharacterMovement()->IsMovingOnGround())return true;
            if(!FFileHelper::SaveStringToFile(TEXT("Ready actual stationary camera.\n"),*(FPaths::ProjectSavedDir()/TEXT("LivingAirCue-ready.txt"))))return End(false,TEXT("weak cue fixture admission failed"));
            Stage=47;NaturalTime=Now;return true;
        }
        if(CueSurvey&&Stage==47){
            bool Done=true;for(const TCHAR* File:{TEXT("LivingAirCue-cold.png"),TEXT("LivingAirCue-warm.png"),TEXT("LivingAirCue-cold-low.png"),TEXT("LivingAirCue-warm-low.png"),TEXT("LivingAirCue-receipt.txt")})Done=Done&&IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/File));
            if(Done&&!FScreenshotRequest::IsScreenshotRequested())return End(true,TEXT("matched natural-material visual fixture captured; visual review required"));
            if(Now-NaturalTime>25.)return End(false,TEXT("no matched weak thermal with eligible visible natural matter at this camera"));return true;
        }
        if(Stage==0){
            if(CanopySurvey&&CanopyRequested&&!CanopyReturned){CanopyReturned=HUD->ProbeLivingAirWildwoodReturn();if(!CanopyReturned)return true;}
            AIsland* Island=nullptr;for(TActorIterator<AIsland> It(C->GetWorld());It;++It)if(It->Ready){Island=*It;if(!CanopySurvey||It->IsWildwood())break;}if(!Island)return true;
            if(CanopySurvey&&!Island->IsWildwood()){
                if(!CanopyRequested){if(!C->GetCharacterMovement()->IsMovingOnGround()||Now-Start<2.)return true;
                    if(!HUD->ProbeLivingAirWildwood())return End(false,TEXT("ordinary Wildwood menu entry unavailable"));CanopyRequested=true;}
                return true;
            }
            if(CanopySurvey&&(!Island->ReadyValley()||!Island->ReadyCanopy()))return true;
            if(!C->GetCharacterMovement()->IsMovingOnGround()||Now-Start<2.)return true;
            // Wait for actual native frame cadence before the isolated bank launch.
            // A first-use shader stall must not be confused with flight physics.
            if(C->GetWorld()->GetDeltaSeconds()>.08f||ProbeWarmAt==0)ProbeWarmAt=Now;
            if(Now-ProbeWarmAt<2.)return true;
            const auto Sample=Island->SampleEnvironment(C->GetActorLocation());if(!Sample.bValid)return true;
            HUD->CloseFieldMenu();
            if(AirSurvey)return SurveyAtmosphere(C,Island);
            if(BankProbe&&!MouseProbe&&!HandlingMenuDone){
                if(!HUD->ProbeGliderSettings())return End(false,TEXT("actual Glider settings page and controls did not work"));
                HandlingMenuDone=true;ProbeWarmAt=0.;return true;
            }
            if(!C->GetMesh())return End(false,TEXT("pilot mesh missing"));
            BaseMesh=C->GetMesh()->GetRelativeTransform();
            const auto* CM=C->GetCharacterMovement();BaseOrient=CM->bOrientRotationToMovement;BaseDesired=CM->bUseControllerDesiredRotation;
            BaseYaw=C->bUseControllerRotationYaw;BasePitch=C->bUseControllerRotationPitch;BaseRoll=C->bUseControllerRotationRoll;
            if(PC->BoundKey(EKeys::F3)!=EKeys::F3||!PressThroughViewport(PC->BoundKey(EKeys::F3)))return End(false,TEXT("regular equipment viewport equip"));
            auto* K=C->FindComponentByClass<UKestrelPractice>();
            if(!K||!K->Armed())return End(false,TEXT("regular equipment did not equip"));
            if(!PressThroughViewport(PC->BoundKey(EKeys::F3))||K->Armed()||!PressThroughViewport(PC->BoundKey(EKeys::F3))||!K->Armed())return End(false,TEXT("regular equipment stow/re-equip failed"));
            UE_LOG(LogTemp,Display,TEXT("KESTREL_EQUIPMENT PASS normal F3 equip, stow and re-equip"));Practice=K;
            if(Wearable){PressThroughViewport(PC->BoundKey(EKeys::W),false);BeginWear(*C,30);return true;}
            if(BankProbe&&!MouseProbe){
                auto* Pref=PC->GetLocalPlayer()?PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>():nullptr;
                if(!Pref||Pref->GliderAutoCenter||Pref->GliderSmoothing!=65||!Pref->SetGliderHandling(false,80))return End(false,TEXT("handling defaults or write"));
                Pref->ReadProfile();if(Pref->GliderAutoCenter||Pref->GliderSmoothing!=80||!Pref->SetGliderHandling(false,65))return End(false,TEXT("handling settings roundtrip"));
                UE_LOG(LogTemp,Display,TEXT("KESTREL_HANDLING PASS default off / 65%% smoothing, persisted 80%%"));
            }
            if(MouseProbe){
                auto* Pref=PC->GetLocalPlayer()?PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>():nullptr;
                if(!Pref||Pref->GliderMouseSteering||!Pref->SetGliderMouseSteering(true))return End(false,TEXT("mouse steering default or saved setting"));
                Pref->ReadProfile();if(!Pref->GliderMouseSteering)return End(false,TEXT("mouse steering setting not persisted"));
                PC->SetControlRotation(FRotator(0.,C->GetActorRotation().Yaw,0.));
            }
            if(LivingSoar){auto* P=PC->GetLocalPlayer()?PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>():nullptr;if(!P||!P->SetGliderHandling(!StallTrial,65))return End(false,TEXT("private matched soaring center assist"));}
            if(Natural){if(!SetupNatural(C,Island))return End(false,TEXT("no surveyed natural launch"));return true;}
            if(Cruise){if(!SetupCruise(C,Island))return End(false,TEXT("no valid cruise corridor"));return true;}
            if(PC->BoundKey(EKeys::F4)!=EKeys::F4||!PressThroughViewport(PC->BoundKey(EKeys::F4))||K->FieldReadout().Mode!=Kestrel::ReadoutMode::GroundArmed)return End(false,TEXT("default viewport ground arm"));
            FString Reason;
            if(!PC->BindLocalKey(EKeys::F4,EKeys::Q,Reason)||PC->BoundKey(EKeys::F4)!=EKeys::Q||!PressThroughViewport(PC->BoundKey(EKeys::F4))||K->FieldReadout().Mode!=Kestrel::ReadoutMode::Ground)return End(false,TEXT("remapped viewport cancel"));
            if(!PC->BindLocalKey(EKeys::F4,EKeys::F4,Reason)||PC->BoundKey(EKeys::F4)!=EKeys::F4||!PressThroughViewport(EKeys::LeftMouseButton)||K->FieldReadout().Mode!=Kestrel::ReadoutMode::GroundArmed)return End(false,TEXT("mouse ground arm"));
            if(LowJump){
                Launch=C->GetActorLocation();Stage=10;StepAt=Now;
                if(!PressThroughViewport(PC->BoundKey(EKeys::SpaceBar),false))return End(false,TEXT("ordinary jump input"));
                return true;
            }
            // Bank qualification needs room for both sustained opposing turns.
            Launch=C->GetActorLocation()+FVector(0,0,PlayerBankProbe?15000.:BankProbe?9000.:4500.);
            if(!C->SetActorLocation(Launch,false,nullptr,ETeleportType::TeleportPhysics))return End(false,TEXT("private airborne setup"));
            C->GetCharacterMovement()->SetMovementMode(MOVE_Falling);C->GetCharacterMovement()->Velocity=C->GetActorForwardVector().GetSafeNormal2D()*(PlayerBankProbe?1000.:1300.);
            Stage=1;StepAt=Now;return true;
        }
        if(!Practice.IsValid())return End(false,TEXT("practice destroyed"));
        if(Wearable)return TickWear(C);
        MaxLift=FMath::Max(MaxLift,Practice->LastLiftNewtons());
        if(Natural)return TickNatural(C);
        if(Cruise)return TickCruise(C);
        if(Stage==10){
            const bool Air=C->GetCharacterMovement()->IsFalling();
            if(Air||Now-StepAt>.22)ReleaseJump();
            LowJumpPeak=FMath::Max(LowJumpPeak,C->GetActorLocation().Z-Launch.Z);
            if(Air){
                LowJumpAir=true;LowJumpOpen=FMath::Max(LowJumpOpen,Practice->OpenFraction());
                if(Practice->OpenFraction()>=.99)LowJumpLoaded=true;
            }else if(LowJumpAir){
                if(!LowJumpLanded){
                    LowJumpLanded=true;LowJumpLandingAt=Now;
                    UE_LOG(LogTemp,Display,TEXT("KESTREL_LOW_JUMP landed height=%.2f max_open=%.3f loaded=%d"),LowJumpPeak,LowJumpOpen,int(LowJumpLoaded));
                    if(!LowJumpLoaded||LowJumpPeak<20.)return End(false,TEXT("normal jump landed before full deployment"));
                }
                if(Now-LowJumpLandingAt>.2&&(Practice->OpenFraction()!=0.||Practice->FieldReadout().LiftN!=0.))return End(false,TEXT("normal jump retained physical lift after landing"));
                if(Practice->OpenFraction()==0.&&Practice->FieldReadout().LiftN==0.&&Practice->VisualFraction()==0.){
                    UE_LOG(LogTemp,Display,TEXT("KESTREL_LOW_JUMP PASS ordinary viewport jump, full opening before landing, clean fold; height=%.2f max_open=%.3f"),LowJumpPeak,LowJumpOpen);
                    return End(true,TEXT("ordinary unboosted jump"));
                }
            }
            if(!LowJumpAir&&Now-StepAt>1.5){ReleaseJump();return End(false,TEXT("ordinary jump never left ground"));}
            if(Now-StepAt>7.)return End(false,TEXT("normal jump or fold did not complete"));
            return true;
        }
        if(Stage==1){
            if(Practice->OpenFraction()>0.&&Practice->OpenFraction()<1.&&Practice->LaunchHeadingErrorDegrees()>.5)return End(false,TEXT("launch heading changed during deployment"));
            if(Practice->OpenFraction()==1.&&MaxLift>5.){
                const auto Readout=Practice->FieldReadout();if(Readout.Mode!=Kestrel::ReadoutMode::Flying||Readout.Percent!=100||Readout.AirspeedMs<=0||Readout.LiftN<=0)return End(false,TEXT("flight guide not reporting real loaded state"));
                UE_LOG(LogTemp,Display,TEXT("KESTREL_NATIVE_PROBE loaded open=%.3f lift=%.2f position_delta=%.2f"),Practice->OpenFraction(),MaxLift,FVector::Distance(Launch,C->GetActorLocation()));
                if(FVector::Distance(Launch,C->GetActorLocation())<100.)return End(false,TEXT("no actual movement"));
                const FString Shot=FPaths::ProjectSavedDir()/TEXT("KestrelNativeFlight.png");
                if(!IFileManager::Get().FileExists(*Shot)&&!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Shot,false,false,false);
                Stage=2;StepAt=Now;return true;
            }if(Now-StepAt>5.)return End(false,TEXT("wing never loaded or no physical lift"));
        } else if(Stage==2){
            if(BankProbe){
                CheckAltitude(C,true);
                if(Practice->OpenFraction()!=1.||!C->GetCharacterMovement()->IsFalling()||!CarrierAligned())return End(false,TEXT("bank carrier alignment lost"));
                const double Bank=Practice->WingBankDegrees(),BankTime=C->GetWorld()->GetTimeSeconds();
                if(PlayerBankProbe){
                    const auto R=Practice->FieldReadout();
                    if(!R.Stall.Valid)return End(false,TEXT("direct bank lost stall readout"));
                    if(BankPhase==0){
                        InitialBankYaw=C->GetActorRotation().Yaw;
                        PC->SetControlRotation(FRotator(0.,InitialBankYaw+75.,0.));
                        if(!PressThroughViewport(PC->BoundKey(EKeys::D),false)||!PressThroughViewport(PC->BoundKey(EKeys::S),false))return End(false,TEXT("direct bank and pitch input not consumed"));
                        BankPhase=1;BankStart=PlayerBankWitnessLast=BankTime;
                    }else if(BankPhase==1){
                        const double Delta=FMath::Clamp(BankTime-PlayerBankWitnessLast,0.,.25);PlayerBankWitnessLast=BankTime;
                        RightBank=FMath::Max(RightBank,Bank);
                        PlayerBankMinSpeed=FMath::Min(PlayerBankMinSpeed,R.AirspeedMs);
                        if(Bank>30.&&R.Stall.Risk>.67)PlayerRiskSeconds+=Delta;
                        UE_LOG(LogTemp,Display,TEXT("KESTREL_PLAYER_BANK_SAMPLE phase=hold time=%.3f bank=%.2f risk=%.3f stall=%d speed=%.3f risk_seconds=%.3f"),BankTime,Bank,R.Stall.Risk,int(R.Stall.Stalled),R.AirspeedMs,PlayerRiskSeconds);
                        // A recovered peak or final sample is not sufficient: the
                        // reported 43 -> 14 degree controller veto must fail even
                        // if the wing subsequently returns to the requested bank.
                        if(RightBank>=35.&&Bank<30.)return End(false,TEXT("held player bank was overridden mid-command"));
                        if(BankTime-BankStart>2.5){
                            if(RightBank<35.||PlayerRiskSeconds<.25||Bank<30.)return End(false,TEXT("direct bank or low-speed stall witness incomplete"));
                            ReleaseKey(PC->BoundKey(EKeys::S));ReleaseKey(PC->BoundKey(EKeys::D));
                            if(!PressThroughViewport(PC->BoundKey(EKeys::A),false)||!PressThroughViewport(PC->BoundKey(EKeys::W),false))return End(false,TEXT("reverse bank and recovery input not consumed"));
                            BankPhase=2;BankStart=BankTime;
                        }
                    }else if(BankPhase==2){
                        LeftBank=FMath::Min(LeftBank,Bank);
                        UE_LOG(LogTemp,Display,TEXT("KESTREL_PLAYER_BANK_SAMPLE phase=reverse time=%.3f bank=%.2f risk=%.3f stall=%d speed=%.3f risk_seconds=%.3f"),BankTime,Bank,R.Stall.Risk,int(R.Stall.Stalled),R.AirspeedMs,PlayerRiskSeconds);
                        if(Bank< -30.){
                            ReleaseKey(PC->BoundKey(EKeys::A));ReleaseKey(PC->BoundKey(EKeys::W));
                            ReleaseBank=Bank;BankPhase=3;BankStart=BankTime;
                        }else if(BankTime-BankStart>4.)return End(false,TEXT("direct reverse bank unavailable"));
                    }else if(BankPhase==3){
                        UE_LOG(LogTemp,Display,TEXT("KESTREL_PLAYER_BANK_SAMPLE phase=release time=%.3f bank=%.2f risk=%.3f stall=%d speed=%.3f risk_seconds=%.3f"),BankTime,Bank,R.Stall.Risk,int(R.Stall.Stalled),R.AirspeedMs,PlayerRiskSeconds);
                        if(FMath::Abs(Bank-ReleaseBank)>1.5)return End(false,TEXT("direct bank release did not preserve angle"));
                        if(BankTime-BankStart>=.60){
                            if(MotionShots<8)return End(false,TEXT("direct bank visual motion missing"));
                            for(int I=0;I<MotionShots;++I)if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("KestrelMotion-%03d.png"),I))))return End(false,TEXT("direct bank motion frame absent"));
                            UE_LOG(LogTemp,Display,TEXT("KESTREL_PLAYER_BANK PASS right=%.2f left=%.2f risk_s=%.3f min_speed=%.3f carrier_heading=%.3f carrier_normal=%.3f anchor_gap=%.3f motion=%d"),RightBank,LeftBank,PlayerRiskSeconds,PlayerBankMinSpeed,MaxHeadingError,MaxNormalError,MaxAnchorGap,MotionShots);
                            return End(true,TEXT("real player-directed bank sustained near stall, reversed and released without controller veto"));
                        }
                    }
                    SampleMotion(Now);return true;
                }
                if(BankPhase==0){
                    InitialBankYaw=C->GetActorRotation().Yaw;
                    // Deliberately look elsewhere while turning the real wing.
                    // The camera may turn but the pilot must face the nose.
                    PC->SetControlRotation(FRotator(0.,InitialBankYaw+75.,0.));
                    if(!PressThroughViewport(PC->BoundKey(MouseProbe?EKeys::A:EKeys::D),false))return End(false,TEXT("right input not consumed"));BankPhase=1;BankStart=BankTime;
                }else if(BankPhase==1){
                    MaxYawChange=FMath::Max(MaxYawChange,FMath::Abs(FMath::FindDeltaAngleDegrees(InitialBankYaw,C->GetActorRotation().Yaw)));
                    RightBank=FMath::Max(RightBank,Bank);RightYawChange=FMath::Max(RightYawChange,FMath::FindDeltaAngleDegrees(InitialBankYaw,C->GetActorRotation().Yaw));
                    if(Bank>22.){
                        const auto Path=FPaths::ProjectSavedDir()/TEXT("KestrelNativeBankRight.png");
                        if(!FScreenshotRequest::IsScreenshotRequested()&&!IFileManager::Get().FileExists(*Path))FScreenshotRequest::RequestScreenshot(Path,false,false,false);
                        if(IFileManager::Get().FileExists(*Path)&&BankTime-BankStart>.7&&RightYawChange>=3.){
                            ReleaseKey(PC->BoundKey(MouseProbe?EKeys::A:EKeys::D));LeftStartYaw=C->GetActorRotation().Yaw;if(MouseProbe)PC->SetControlRotation(FRotator(0.,LeftStartYaw-75.,0.));if(!PressThroughViewport(PC->BoundKey(MouseProbe?EKeys::D:EKeys::A),false))return End(false,TEXT("left input not consumed"));BankPhase=2;BankStart=BankTime;
                        }
                    }
                    if(BankTime-BankStart>4.5){UE_LOG(LogTemp,Display,TEXT("KESTREL_BANK right timeout bank=%.2f yaw=%.2f"),RightBank,RightYawChange);return End(false,TEXT("native right bank missing"));}
                }else if(BankPhase==2){
                    MaxYawChange=FMath::Max(MaxYawChange,FMath::Abs(FMath::FindDeltaAngleDegrees(InitialBankYaw,C->GetActorRotation().Yaw)));
                    LeftBank=FMath::Min(LeftBank,Bank);LeftYawChange=FMath::Max(LeftYawChange,-FMath::FindDeltaAngleDegrees(LeftStartYaw,C->GetActorRotation().Yaw));
                    if(Bank< -22.){
                        const auto Path=FPaths::ProjectSavedDir()/TEXT("KestrelNativeBankLeft.png");
                        if(!FScreenshotRequest::IsScreenshotRequested()&&!IFileManager::Get().FileExists(*Path))FScreenshotRequest::RequestScreenshot(Path,false,false,false);
                        if(IFileManager::Get().FileExists(*Path)&&LeftYawChange>=3.){
                            ReleaseKey(PC->BoundKey(MouseProbe?EKeys::D:EKeys::A));ReleaseBank=Bank;BankPhase=3;BankStart=BankTime;
                        }
                    }
                    if(BankTime-BankStart>4.5){UE_LOG(LogTemp,Display,TEXT("KESTREL_BANK left timeout bank=%.2f yaw=%.2f"),LeftBank,LeftYawChange);return End(false,TEXT("native left bank missing"));}
                }else if(BankPhase==3){
                    if(!MouseProbe&&!CenterChecked){
                        if(FMath::Abs(Bank-ReleaseBank)>1.5)return End(false,TEXT("released bank did not hold actual angle"));
                        if(BankTime-BankStart<.55)return true;
                        auto* Pref=PC->GetLocalPlayer()?PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>():nullptr;
                        if(!Pref||!Pref->SetGliderHandling(true,65))return End(false,TEXT("enable center assist"));
                        Pref->ReadProfile();if(!Pref->GliderAutoCenter)return End(false,TEXT("center assist not persisted"));
                        UE_LOG(LogTemp,Display,TEXT("KESTREL_HOLD PASS release %.2f held %.2f then auto-center enabled"),ReleaseBank,Bank);
                        CenterChecked=true;BankStart=BankTime;
                    }
                    if(MouseProbe)PC->SetControlRotation(FRotator(0.,C->GetActorRotation().Yaw,0.));
                    if(FMath::Abs(Bank)<3.){
                        UE_LOG(LogTemp,Display,TEXT("KESTREL_BANK geometry heading_error=%.3f normal_error=%.3f anchor_gap_cm=%.3f right=%.2f left=%.2f yaw_change=%.2f right_yaw=%.2f left_yaw=%.2f"),MaxHeadingError,MaxNormalError,MaxAnchorGap,RightBank,LeftBank,MaxYawChange,RightYawChange,LeftYawChange);
                        if(RightYawChange<3.||LeftYawChange<3.||RightBank<22.||LeftBank> -22.)return End(false,TEXT("banked flight did not change real heading"));
                        if(!AltitudeAirSeen)return End(false,TEXT("altitude did not render during actual banked flight"));
                        BankPhase=4;
                    }
                    if(BankTime-BankStart>3.5)return End(false,TEXT("bank did not settle"));
                }
                if(BankPhase!=4){SampleMotion(Now);return true;}
            }
            const FString Shot=FPaths::ProjectSavedDir()/TEXT("KestrelNativeFlight.png");
            const bool Captured=IFileManager::Get().FileExists(*Shot);
            if(!Captured&&!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Shot,false,false,false);
            if(Now-StepAt>3.&&!Captured)return End(false,TEXT("loaded wing photograph missing"));
            if(Now-StepAt>.85&&Captured){
                if(!PressThroughViewport(EKeys::LeftMouseButton)||
                   Practice->FieldReadout().Mode!=Kestrel::ReadoutMode::Folding)return End(false,TEXT("mouse viewport fold intent"));
                Stage=3;StepAt=Now;
            }
        } else if(Stage==3){
            if(Practice->OpenFraction()==0.&&Practice->VisualFraction()==0.){if(!Restored(C))return End(false,TEXT("pilot orientation not restored after airborne fold"));const auto R=Practice->FieldReadout();if((R.Mode!=Kestrel::ReadoutMode::Ready&&R.Mode!=Kestrel::ReadoutMode::Ground)||R.LiftN!=0)return End(false,TEXT("stale lift after fold"));Stage=4;StepAt=Now;}
            if(Stage==3&&Now-StepAt>4.)return End(false,TEXT("fold timeout"));
        } else if(Stage==4&&Now-StepAt>.45){
            if(MotionShots<8)return End(false,TEXT("native motion evidence insufficient"));
            for(int I=0;I<MotionShots;++I)if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("KestrelMotion-%03d.png"),I))))return End(false,TEXT("missing native motion frame"));
            if(BankProbe)UE_LOG(LogTemp,Display,TEXT("KESTREL_BANK PASS actual left/right bank, synchronized pilot heading and perpendicular body, anchor stable, ordinary rotation restored"));
            if(MouseProbe)UE_LOG(LogTemp,Display,TEXT("KESTREL_MOUSE PASS persisted mouse steering, actual opposite WASD ignored through both turns"));
            return End(true,TEXT("viewport F4 and remap, mouse arm, auto deploy, mouse fold, actual lift and native motion frames"));
        }
        if((!BankProbe||Stage!=1)&&(Stage<4||Now-StepAt<.25))SampleMotion(Now);
        return true;
    }
};
}
void StartKestrelPackageProbe(AHorizonController* PC,AWayfinderHUD* HUD)
{
    const TCHAR* Args=FCommandLine::Get();FString Mode;FParse::Value(Args,TEXT("GenesisKestrelProbe="),Mode);const bool LowJump=Mode==TEXT("LowJump"),Flare=Mode==TEXT("Flare")||Mode==TEXT("FlareAlt1")||Mode==TEXT("FlareAlt2")||Mode==TEXT("FlareCalm"),Mouse=Mode==TEXT("Mouse"),Bank=Mode==TEXT("Bank")||Mode==TEXT("PlayerBank")||Mouse,Wearable=Mode==TEXT("Wearable"),OrbitTrial=Mode==TEXT("LivingThermalOrbit"),ThermalTrial=Mode==TEXT("LivingThermal")||OrbitTrial,SustainTrial=Mode==TEXT("LivingSustain"),StallTurn=Mode==TEXT("LivingStallBank"),StallTrial=Mode==TEXT("LivingStallStraight")||StallTurn,LivingSoar=Mode==TEXT("LivingSoar")||ThermalTrial||SustainTrial||StallTrial,ExpeditionTurn=Mode==TEXT("LivingExpeditionLeft"),Expedition=Mode==TEXT("LivingExpedition")||ExpeditionTurn,Natural=Mode==TEXT("Natural")||LivingSoar||Expedition,CueSurvey=Mode==TEXT("LivingThermalCues"),CanopySurvey=Mode==TEXT("AtmosphereCanopy")||CueSurvey,AirSurvey=Mode==TEXT("Atmosphere")||CanopySurvey,CollisionProbe=Mode==TEXT("LivingCollision"),Hitch250=Mode==TEXT("LivingHitch250"),Hitch500=Mode==TEXT("LivingHitch500"),HighDiveTrial=Mode==TEXT("LivingHighDive"),SwoopTrial=Mode==TEXT("LivingSwoop")||HighDiveTrial,CalmCruise=Mode==TEXT("LivingCalm")||Mode==TEXT("FlareCalm")||SwoopTrial,NeutralCruise=Mode==TEXT("LivingNeutralCruise")||(CalmCruise&&!SwoopTrial&&!Flare),Cruise=Mode==TEXT("Cruise")||Flare||Hitch250||Hitch500||NeutralCruise||CollisionProbe||SwoopTrial;if(!LowJump&&!Cruise&&!Bank&&!Wearable&&!Natural&&!AirSurvey&&!FParse::Param(Args,TEXT("GenesisKestrelProbe")))return;
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT")),Signal=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_SMOKE_SIGNAL"));FString UserDir;
    if(!PC||!HUD||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("GenesisPackageSmoke"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||
       !FParse::Value(Args,TEXT("UserDir="),UserDir)||!FPaths::GetCleanFilename(UserDir).StartsWith(TEXT("WayfinderTest-Kestrel-"))||Root.IsEmpty()||FPaths::IsRelative(Root)||FPaths::IsRelative(UserDir)||
       !FPaths::IsSamePath(FPaths::GetPath(UserDir),Root/TEXT("Tests"))||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),UserDir)||
       !Signal.EndsWith(TEXT(".yield"))||!FPaths::IsSamePath(FPaths::GetPath(Signal),Root/TEXT("Evidence"))){UE_LOG(LogTemp,Error,TEXT("KESTREL_NATIVE_PROBE refused unsafe profile"));return;}
    auto Probe=MakeShared<FPracticeFlightProbe>();Probe->PC=PC;Probe->HUD=HUD;Probe->Dir=UserDir;Probe->Root=Root;Probe->Signal=Signal;Probe->LowJump=LowJump;Probe->Cruise=Cruise;Probe->CollisionProbe=CollisionProbe;Probe->NeutralCruise=NeutralCruise;Probe->CalmCruise=CalmCruise;Probe->SwoopTrial=SwoopTrial;Probe->HighDiveTrial=HighDiveTrial;Probe->FlareProbe=Flare;Probe->FlareOrdinal=Mode==TEXT("FlareAlt1")?1:Mode==TEXT("FlareAlt2")?2:0;Probe->BankProbe=Bank;Probe->PlayerBankProbe=Mode==TEXT("PlayerBank");Probe->Wearable=Wearable;Probe->MouseProbe=Mouse;Probe->Natural=Natural;Probe->AirSurvey=AirSurvey;Probe->CanopySurvey=CanopySurvey;Probe->CueSurvey=CueSurvey;Probe->LivingSoar=LivingSoar;Probe->ThermalTrial=ThermalTrial;Probe->SustainTrial=SustainTrial;Probe->StallTrial=StallTrial;Probe->StallTurn=StallTurn;Probe->OrbitTrial=OrbitTrial;Probe->Expedition=Expedition;Probe->ExpeditionTurn=ExpeditionTurn;Probe->HitchRequest=Hitch250?.25:Hitch500?.5:0.;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Probe](float Dt){return Probe->Tick(Dt);}),.05f);
}
#endif
