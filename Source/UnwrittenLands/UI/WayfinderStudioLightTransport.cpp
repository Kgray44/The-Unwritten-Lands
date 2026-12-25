#include "WayfinderHUD.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WayfinderMenu.h"
#include "../WildwoodStudio/StudioRoute.h"
#include "../WildwoodStudio/StudioLightingStudy.h"
#include "../WildwoodStudio/StudioSkyVisibility.h"
#include "../WildwoodStudio/StudioWoodOcclusion.h"
#include "../WildwoodStudio/StudioCaptureReadiness.h"
#include "../Radiance/Raster.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
const TCHAR* ArmNames[]={TEXT("AutoBaseline"),TEXT("FixedBaseline"),TEXT("NoDirect"),TEXT("NoDiffuse"),TEXT("NoSky"),TEXT("NoFog"),TEXT("RestoredFixedBaseline"),TEXT("RestoredAuto")};
constexpr uint32 ArmMasks[]={31,31,30,27,23,15,31,31};
constexpr int32 Samples=12,ShadedSamples=120;
constexpr double ShadedArmMaxSeconds=90.,ShadedSettleSeconds=12.,ShadedSampleSeconds=.205;
constexpr uint64 ShadedSettleFrames=720,ShadedSampleFrames=12;
const TCHAR* GINames[]={TEXT("Baseline"),TEXT("ExplicitOn"),TEXT("Off"),TEXT("RepeatOn"),TEXT("RestoredBaseline")};
float Median(TArray<float> Values){Values.Sort();return Values[Values.Num()/2];}
float Setting(const TCHAR* Name){const auto* C=IConsoleManager::Get().FindConsoleVariable(Name);return C?C->GetFloat():-1.f;}
}
bool AWayfinderHUD::StudioLightTransportStep(float)
{
    static TWeakObjectPtr<UWorld> WorldOwner;static FVector Eye=FVector::ZeroVector,WalkerAt=FVector::ZeroVector;
    static FRotator Aim=FRotator::ZeroRotator;static float FOV=0.f;
    static int32 Arm=0;static uint32 Epoch=0;static bool Captured=false;
    static uint64 Earliest=0,LastEye=0,LastScene=0;
    static WildwoodStudio::FStudioCaptureReadiness CaptureReady;static TOptional<float> CalibratedEV; static AIsland::FStudioCoveragePoint Anchor; static int32 AnchorStep=0; static uint64 AnchorFrame=0;
    static TArray<float> Exposure,Pre,RawMid;
    static double Deadline=0.,AfterCapture=0.,ArmStart=0.,EarliestAt=0.,LastSampleAt=0.;
    static TOptional<bool> OriginalFirst;
    static TArray<FVector2D> Avoid;static int32 Heading=0;static bool PhysicalShadeMeasured=false;
    static double AnchorDeadline=0.,ViewRetryAt=0.;static uint64 LastShadeFrame=0;
    static TArray<float> ShadeMid,ShadeHigh,ShadeGround;
    static WildwoodStudio::FStudioSkyReading EyeSky,GroundSky;
    const bool GI=WildwoodStudio::GIScreenTraceSequenceRequested();
    const bool Shaded=GI&&FParse::Param(FCommandLine::Get(),TEXT("StudioGIShadedStudy"));
    const int32 TargetSamples=Shaded?ShadedSamples:Samples;
    static TOptional<Radiance::FStudioTransportSample> Baseline;
    const double Now=FPlatformTime::Seconds();
    if(!Session||!Session->IsReady()||!Session->PC.IsValid()){
        if(Now<ReviewAt+180.)return true;
        UE_LOG(LogTemp,Error,TEXT("STUDIO_TRANSPORT_SEQUENCE_FAIL actual player unavailable"));FPlatformMisc::RequestExitWithStatus(false,1);return false;
    }
    auto* PC=Session->PC.Get();auto* Walker=PC->GetCharacter();auto* Site=Session->Island();
    const auto RestoreView=[&](){if(Shaded&&PC&&OriginalFirst.IsSet()&&PC->ProvinceFirstPerson()!=OriginalFirst.GetValue())PC->ToggleView();};
    const auto Fail=[&](const TCHAR* Why){RestoreView();if(GetWorld())WildwoodStudio::EndTransportSequence(*GetWorld());UE_LOG(LogTemp,Error,TEXT("STUDIO_TRANSPORT_SEQUENCE_FAIL arm=%d reason=%s"),Arm,Why);FPlatformMisc::RequestExitWithStatus(false,1);return false;};
    if(!Walker||!Site||!Site->StudioWorld||!Site->HasAuthority()||!WildwoodStudio::Visiting(GetWorld())||Menu||PC->GetViewTarget()!=Walker||!PC->PlayerCameraManager)return Fail(TEXT("invalid actual private stationary walker owner"));
    if(Shaded&&!WildwoodStudio::GIScreenShadedStudyEnabled(*GetWorld()))return Fail(TEXT("invalid exact private GI shaded scope"));
    const auto* Camera=PC->PlayerCameraManager.Get();
    if(!WorldOwner.IsValid()){
        if(Shaded){
            if(!OriginalFirst.IsSet())OriginalFirst=PC->ProvinceFirstPerson();
            if(!PC->ProvinceFirstPerson()){if(Now>=ViewRetryAt){ViewRetryAt=Now+.5;PC->ToggleView();}return true;}
            if(!PC->FirstPersonWalk())return Now<ReviewAt+180.?true:Fail(TEXT("actual shaded first-person camera unavailable"));
            if(Now>ReviewAt+240.)return Fail(TEXT("bounded actual shaded candidate admission expired"));
        }
        int32 Near=0,Canopy=0;
        FString Region;
        if(FParse::Value(FCommandLine::Get(),TEXT("StudioTransportRegion="),Region)){
            const int32 Kind=Region==TEXT("Forest")?0:Region==TEXT("Slope")?3:-1;
            if(Kind<0)return Fail(TEXT("unsupported transport region"));
            if(AnchorStep==0){
                if(Shaded&&Avoid.Num()>=4)return Fail(TEXT("four actual shaded forest candidates exhausted"));
                if(!Site->StudioCoverageProbe(Kind,Shaded?TArrayView<const FVector2D>(Avoid):TArrayView<const FVector2D>(),Anchor))return Fail(TEXT("actual transport habitat anchor absent"));
                if(Shaded){Avoid.Add(Anchor.LocalM);Heading=0;PhysicalShadeMeasured=false;ShadeMid.Reset();ShadeHigh.Reset();ShadeGround.Reset();LastShadeFrame=0;AnchorDeadline=Now+60.;}
                FVector Seat;if(!Site->StudioCoverageSeat(Anchor.LocalM,Walker,Seat)||!Walker->TeleportTo(Seat,FRotator(0,Anchor.LookYaw,0),false,false)){
                    if(Shaded){UE_LOG(LogTemp,Display,TEXT("STUDIO_GI_SHADE_REJECT candidate=%d reason=seat"),Avoid.Num()-1);return true;}
                    return Fail(TEXT("transport geographic seat refused"));
                }
                PC->SetControlRotation(FRotator(0,Anchor.LookYaw,0));AnchorStep=1;return true;
            }
            const FVector ActualLocal=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;
            if(Shaded&&Now>AnchorDeadline){UE_LOG(LogTemp,Display,TEXT("STUDIO_GI_SHADE_REJECT candidate=%d reason=deadline"),Avoid.Num()-1);AnchorStep=0;return true;}
            if(!Site->StudioCoverageResident(FVector2D(ActualLocal.X,ActualLocal.Y),Near,Canopy)){
                if(Now<ReviewAt+(Shaded?240.:180.))return true;
                Site->StudioCoverageResident(FVector2D(ActualLocal.X,ActualLocal.Y),Near,Canopy,true);
                return Fail(TEXT("actual transport habitat residency"));
            }
            if(AnchorStep==1){
                FVector Seat;if(!Site->StudioCoverageSeat(Anchor.LocalM,Walker,Seat)||!Walker->TeleportTo(Seat,FRotator(0,Anchor.LookYaw,0),false,false))return Fail(TEXT("transport resident seat refused"));
                const bool GroundView=FParse::Param(FCommandLine::Get(),TEXT("StudioTransportGroundView"));
                PC->SetControlRotation(FRotator(GroundView?-48:-4,Anchor.LookYaw+(Shaded?180.:0.),0));AnchorStep=2;AnchorFrame=GFrameCounter;return true;
            }
            if(!Walker->GetCharacterMovement()->IsMovingOnGround()||GFrameCounter<AnchorFrame+180||!Site->StudioGroundTextureReadback(Region,false))return Now<ReviewAt+(Shaded?240.:180.)?true:Fail(TEXT("actual transport terrain and material not resident"));
            const FString ReadyName=Shaded?FString::Printf(TEXT("GIShadeCandidate%dHeading%d"),Avoid.Num()-1,Heading):Region+TEXT("TransportInitial");
            if(!CaptureReady.Poll(ReadyName))return true;
            if(Shaded){
                if(!PhysicalShadeMeasured){
                    auto* Terrain=Site->FindComponentByClass<UGenesisTerrain>();FHitResult Hit;
                    const FVector Root=Walker->GetActorLocation();
                    if(!Terrain||!Terrain->LineTraceComponent(Hit,Root+FVector(0,0,200),Root-FVector(0,0,400),FCollisionQueryParams(SCENE_QUERY_STAT(GIShadedGround),true))||Hit.GetComponent()!=Terrain)return Fail(TEXT("actual shaded physical terrain receiver unavailable"));
                    const FVector Normal=Hit.ImpactNormal.GetSafeNormal();
                    if(Normal.Z<.85){UE_LOG(LogTemp,Display,TEXT("STUDIO_GI_SHADE_REJECT candidate=%d reason=receiver_slope"),Avoid.Num()-1);AnchorStep=0;return true;}
                    const FString Label=FString::Printf(TEXT("GIShadeCandidate%dHeading%d"),Avoid.Num()-1,Heading);
                    if(!WildwoodStudio::MeasureStudioSkyAt(*Site,*Walker,*(Label+TEXT("Eye")),Camera->GetCameraLocation(),FVector::UpVector,&EyeSky)||
                        !WildwoodStudio::MeasureStudioSkyAt(*Site,*Walker,*(Label+TEXT("Ground")),Hit.ImpactPoint+Normal*10.,Normal,&GroundSky))return Fail(TEXT("actual native canopy/ground angular depth unavailable"));
                    PhysicalShadeMeasured=true;
                    const FVector ShadeEye=Camera->GetCameraLocation();
                    const bool Occluded=EyeSky.Fraction<=.25&&GroundSky.Fraction<=.25&&EyeSky.Blocked30>=.60&&GroundSky.Blocked30>=.60;
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_GI_SHADE_PHYSICAL candidate=%d heading=%d eye_cm=%.4f,%.4f,%.4f eye_sky=%.9f ground_sky=%.9f eye_blocked30=%.9f ground_blocked30=%.9f rays_eye=%d rays_ground=%d admit=%d"),Avoid.Num()-1,Heading,ShadeEye.X,ShadeEye.Y,ShadeEye.Z,EyeSky.Fraction,GroundSky.Fraction,EyeSky.Blocked30,GroundSky.Blocked30,EyeSky.Rays,GroundSky.Rays,int32(Occluded));
                    if(!Occluded){AnchorStep=0;return true;}
                }
                const auto Actual=Radiance::SampleForest();
                if(!Actual.Frame||Actual.Frame<AnchorFrame+180||Actual.Frame<=LastShadeFrame||
                    FVector::Dist(Actual.Eye,Camera->GetCameraLocation())>1.||FVector::DotProduct(Actual.Aim,Camera->GetCameraRotation().Vector())<.999999||
                    !FMath::IsFinite(Actual.Mid)||!FMath::IsFinite(Actual.High)||!FMath::IsFinite(Actual.Ground))return true;
                LastShadeFrame=Actual.Frame;ShadeMid.Add(Actual.Mid);ShadeHigh.Add(Actual.High);ShadeGround.Add(Actual.Ground);
                if(ShadeMid.Num()<12)return true;
                // Predeclared baseline-only dark-interior diagnostic threshold
                // relative to old bright-edge native evidence, not a treatment.
                const float Mid=Median(ShadeMid),High=Median(ShadeHigh),Ground=Median(ShadeGround);
                const bool Dark=Mid>0.f&&Mid<=.0025f&&High<=.06f&&Ground<=.012f;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GI_SHADE_BASELINE candidate=%d heading=%d first_person=1 scene_p50=%.9g scene_p90=%.9g ground75=%.9g admit=%d"),Avoid.Num()-1,Heading,Mid,High,Ground,int32(Dark));
                if(!Dark){
                    if(++Heading>=4){AnchorStep=0;return true;}
                    constexpr double YawOffsets[]={180.,90.,-90.,0.};
                    PC->SetControlRotation(FRotator(-4.,Anchor.LookYaw+YawOffsets[Heading],0.));AnchorFrame=GFrameCounter;PhysicalShadeMeasured=false;
                    ShadeMid.Reset();ShadeHigh.Reset();ShadeGround.Reset();LastShadeFrame=0;return true;
                }
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GI_SHADE_ADMITTED candidate=%d heading=%d first_person=1 x_m=%.3f y_m=%.3f frozen_pose=1 before_arms=1"),Avoid.Num()-1,Heading,ActualLocal.X,ActualLocal.Y);
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("StudioGroundSkyReceiver"))){auto* Terrain=Site->FindComponentByClass<UGenesisTerrain>();if(!Terrain||!WildwoodStudio::MeasureStudioGroundSkyReceiver(*Site,*Walker,*Terrain,*Region))return Fail(TEXT("actual ground-normal transport receiver"));}
            if(!WildwoodStudio::MeasureStudioSkyVisibility(*Site,*Walker,*Region))return Fail(TEXT("actual sky visibility measurement"));
            WildwoodStudio::ReadStudioWoodRepresentation(*Site,Region);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_REGION name=%s xy_m=%.3f,%.3f canopy=%.4f exposure=%.4f diagnostic=1"),*Region,Anchor.LocalM.X,Anchor.LocalM.Y,Anchor.Canopy,Anchor.Exposure);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_SEAT_RESIDENCY region=%s nominal_m=%.3f,%.3f actual_seat_m=%.3f,%.3f near=%d canopy=%d required_near_radius=4 required_canopy_radius=8"),*Region,Anchor.LocalM.X,Anchor.LocalM.Y,ActualLocal.X,ActualLocal.Y,Near,Canopy);
            Site->StudioGroundTextureReadback(Region,true);
        }else if(!Walker->GetCharacterMovement()->IsMovingOnGround()||!Site->StudioArrivalResident(Near,Canopy))
            return Now<ReviewAt+180.?true:Fail(TEXT("actual arrival art not resident"));
        Walker->GetCharacterMovement()->StopMovementImmediately();WorldOwner=GetWorld();Eye=Camera->GetCameraLocation();Aim=Camera->GetCameraRotation();FOV=Camera->GetFOVAngle();WalkerAt=Walker->GetActorLocation();
        if(!WildwoodStudio::SetTransportSequence(*GetWorld(),0,{},Epoch))return Fail(TEXT("automatic baseline arm admission"));
        ArmStart=Now;Earliest=Shaded?GFrameCounter+ShadedSettleFrames:GFrameCounter+240;EarliestAt=Now+(Shaded?ShadedSettleSeconds:0.);Deadline=Now+(Shaded?ShadedArmMaxSeconds:150.);LastSampleAt=0.;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_SEQUENCE_CAMERA eye=%.4f,%.4f,%.4f aim=%.6f,%.6f,%.6f fov=%.5f near=%d canopy=%d"),Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,FOV,Near,Canopy);
        return true;
    }
    if(WorldOwner.Get()!=GetWorld()||(Shaded&&!PC->FirstPersonWalk()))return Fail(TEXT("world or first-person owner changed"));
    if(Now>Deadline)return Fail(TEXT("actual renderer sample or capture timeout"));
    if(FVector::Dist(Eye,Camera->GetCameraLocation())>1.||FMath::RadiansToDegrees(Aim.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion()))>.05||
        FMath::Abs(FOV-Camera->GetFOVAngle())>.01f||FVector::Dist(WalkerAt,Walker->GetActorLocation())>1.)return Fail(TEXT("stationary native camera changed"));
    if(Captured){
        if(FScreenshotRequest::IsScreenshotRequested()||Now<AfterCapture)return true;
        if(++Arm>=(GI?5:int32(UE_ARRAY_COUNT(ArmNames)))){WildwoodStudio::EndTransportSequence(*GetWorld());RestoreView();UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_SEQUENCE_COMPLETE arms=%d samples_per_arm=%d restored_auto=1"),GI?5:8,TargetSamples);FPlatformMisc::RequestExit(false);return false;}
        const auto Fixed=!GI&&Arm<7?CalibratedEV:TOptional<float>();
        if(!WildwoodStudio::SetTransportSequence(*GetWorld(),Arm,Fixed,Epoch))return Fail(TEXT("next private arm admission"));
        Captured=false;Exposure.Reset();Pre.Reset();RawMid.Reset();LastEye=LastScene=0;ArmStart=Now;Earliest=Shaded?GFrameCounter+ShadedSettleFrames:GFrameCounter+240;EarliestAt=Now+(Shaded?ShadedSettleSeconds:0.);Deadline=Now+(Shaded?ShadedArmMaxSeconds:150.);LastSampleAt=0.;return true;
    }
    if(GFrameCounter<Earliest||Now<EarliestAt||!CaptureReady.Poll(FString(TEXT("TransportArm"))+FString::FromInt(Arm)))return true;
    Radiance::FStudioTransportSample A;
    if(!Radiance::ReadStudioTransport(Epoch,A)||A.EyeFrame<=LastEye||A.Scene.Frame<=LastScene||A.Scene.Frame<Earliest)return true;
    if(Shaded&&LastScene&&(A.Scene.Frame-LastScene<ShadedSampleFrames||Now-LastSampleAt<ShadedSampleSeconds))return true;
    if((GI?A.Mask!=31u:A.Mask!=ArmMasks[Arm])||A.Fixed!=(!GI&&Arm>0&&Arm<7)||(A.Fixed&&(!CalibratedEV.IsSet()||FMath::Abs(A.FixedEV-CalibratedEV.GetValue())>.0001f)))return Fail(TEXT("renderer actual flags/fixed exposure mismatch"));
    if(GI)
    {
        if(!Baseline.IsSet())Baseline=A;
        const auto& B=Baseline.GetValue();const int32 Expected=(Arm==0||Arm==4)?B.GatherScreen:int32(Arm!=2);
        if(A.GatherScreen!=Expected||A.ReflectionScreen!=B.ReflectionScreen||A.GlobalGather!=1||A.ScreenShow!=1||
            A.HardwareGI!=1||A.VSM!=1||A.LightingMode!=0||A.RayTracing!=1||A.ISM!=1||
            A.ExposureMethod!=B.ExposureMethod||A.Bias!=B.Bias||A.Min!=B.Min||A.Max!=B.Max||
            A.Highlight!=B.Highlight||A.Shadow!=B.Shadow||A.Bloom!=B.Bloom)return Fail(TEXT("actual GI screen trace or baseline renderer/lens configuration mismatch"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_GI_SCREEN_SAMPLE arm=%d epoch=%u seq=%d eye_frame=%llu scene_frame=%llu gather=%d reflection=%d global=%d show=%d hwgi=%d vsm=%d mode=%d rt=%d ism=%d method=%d bias=%.9g min=%.9g max=%.9g highlight=%.9g shadow=%.9g bloom=%.9g"),
            Arm,Epoch,Exposure.Num(),A.EyeFrame,A.Scene.Frame,A.GatherScreen,A.ReflectionScreen,A.GlobalGather,A.ScreenShow,A.HardwareGI,A.VSM,A.LightingMode,A.RayTracing,A.ISM,A.ExposureMethod,A.Bias,A.Min,A.Max,A.Highlight,A.Shadow,A.Bloom);
    }
    const auto& S=A.Scene;
    if(!FMath::IsFinite(A.Pre)||A.Pre<=0.f||!FMath::IsFinite(S.Pre)||S.Pre<=0.f||!FMath::IsFinite(A.PreviousExposure)||A.PreviousExposure<=0.f||
        !FMath::IsFinite(S.Mid)||S.Mid<0.f||FVector::Dist(S.Eye,Eye)>1.||FVector::DotProduct(S.Aim,Aim.Vector())<.999999)return Fail(TEXT("actual scene/eye readback invalid"));
    if(Shaded){
        if(Exposure.IsEmpty()&&!Site->StudioGroundTextureReadback(FString::Printf(TEXT("GIShadeArm%dStart"),Arm),true))return Fail(TEXT("actual shaded arm texture/lighting source not resident"));
        const FVector2D Wind=Site->WindAt(GetWorld()->GetTimeSeconds());if(!FMath::IsFinite(Wind.X)||!FMath::IsFinite(Wind.Y))return Fail(TEXT("actual shared wind readback unavailable"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_GI_SHADED_SAMPLE_TIME arm=%d seq=%d scene_frame=%llu elapsed=%.9f wind_mps=%.6f,%.6f"),Arm,Exposure.Num(),S.Frame,Now-ArmStart,Wind.X,Wind.Y);
    }
    LastSampleAt=Now;LastEye=A.EyeFrame;LastScene=S.Frame;Exposure.Add(A.PreviousExposure);Pre.Add(S.Pre);RawMid.Add(S.Mid);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_SEQUENCE_SAMPLE arm=%d epoch=%u seq=%d eye_frame=%llu scene_frame=%llu mask=%u fixed=%d ev=%.7g previous_exposure=%.9g previous_luminance=%.9g eye_pre=%.9g scene_pre=%.9g p10=%.9g p50=%.9g p90=%.9g ground75=%.9g centre75=%.9g dark=%.6f open=%.6f lit=%.6f"),
        Arm,Epoch,Exposure.Num()-1,A.EyeFrame,S.Frame,A.Mask,int32(A.Fixed),A.FixedEV,A.PreviousExposure,A.PreviousLuminance,A.Pre,S.Pre,S.Low,S.Mid,S.High,S.Ground,S.Centre,S.Dark,S.Open,S.Lit);
    if(Exposure.Num()<TargetSamples)return true;
    if(Shaded&&!Site->StudioGroundTextureReadback(FString::Printf(TEXT("GIShadeArm%dEnd"),Arm),true))return Fail(TEXT("actual shaded final texture/lighting source not resident"));
    const float E=Median(Exposure),P=Median(Pre),Mid=Median(RawMid);
    if(Arm==0&&!GI){
        auto Ordered=Exposure;Ordered.Sort();const float Q=Setting(TEXT("r.EyeAdaptation.LensAttenuation")),Extended=Setting(TEXT("r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange"));
        if(Q<=0.f||Extended<0.f||!FMath::IsFinite(Q)||!FMath::IsFinite(Extended)||Ordered[10]>Ordered[1]*1.20f)return Fail(TEXT("automatic baseline exposure did not settle or lens calibration unavailable"));
        const float Lmax=Extended>0.f?.78f/FMath::Max(Q,.01f):1.f;
        const float EV=FMath::Log2(1.f/(E*Lmax));
        if(!FMath::IsFinite(EV)||EV< -10.f||EV>16.f)return Fail(TEXT("measured fixed EV outside supported private range"));
        CalibratedEV=EV;
        float MatchedEV=0.f;
        if(FParse::Value(FCommandLine::Get(),TEXT("StudioTransportMatchedEV="),MatchedEV)){
            if(!WildwoodStudio::WoodOcclusionRequested()||!FMath::IsFinite(MatchedEV)||MatchedEV< -10.f||MatchedEV>16.f)return Fail(TEXT("invalid private matched baseline EV"));
            CalibratedEV=MatchedEV;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_MATCHED_EV measured=%.7g baseline=%.7g"),EV,MatchedEV);
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_SEQUENCE_CALIBRATION measured_exposure=%.9g q=%.8g extended=%.0f lmax=%.8g ev=%.7g exposure_p10=%.9g exposure_p90=%.9g"),E,Q,Extended,Lmax,EV,Ordered[1],Ordered[10]);
    }
    const TCHAR* Name=GI?GINames[Arm]:ArmNames[Arm];
    const FString File=GI?FString::Printf(TEXT("StudioGIScreen%02d_%s.png"),Arm,Name):FString::Printf(TEXT("StudioLightTransport%02d_%s.png"),Arm,Name);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_SEQUENCE_CAPTURE arm=%d epoch=%u name=%s mask=%u samples=%d eye_frame=%llu scene_frame=%llu fixed=%d ev=%.7g median_previous_exposure=%.9g median_scene_pre=%.9g median_scene_p50=%.9g file=%s"),Arm,Epoch,Name,A.Mask,TargetSamples,A.EyeFrame,S.Frame,int32(A.Fixed),A.FixedEV,E,P,Mid,*File);
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    Captured=true;AfterCapture=Now+.75;return true;
}
#elif WITH_EDITOR
bool AWayfinderHUD::StudioLightTransportStep(float){return false;}
#endif
