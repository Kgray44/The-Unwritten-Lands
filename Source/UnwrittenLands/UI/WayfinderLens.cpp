#include "WayfinderLens.h"
#include "../WildwoodStudio/StudioLightingStudy.h"
#include "../WildwoodStudio/StudioHanamiKnownWoodCamera.h"
#include "../WildwoodStudio/HanamiStockCanopyCameraPolicy.h"
#include "../WildwoodStudio/StudioHanamiPreview02Native.h"
#include "HighwoodSky.h"
#include "../Radiance/Raster.h"
#include "FieldVideo.h"
#include "WayfinderHUD.h"
#include "Engine/GameViewportClient.h"
#include "../Radiance/Shoulder.h"
#include "../Radiance/HighwoodMeter.h"
#include "Engine/DirectionalLight.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "../Radiance/ForestSun.h"
#include "../Radiance/LanternExposure.h"
#include "WayfinderPreferences.h"
#include "ViewBlur.h"
#include "../Engineering/WindwardWorkshop.h"
#include "../Equipment/FieldCamera.h"
#include "../Camera/FreeGazeCamera.h"
#include "UnrealClient.h"
#include "Engine/World.h"
#include "../Horizon.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Verdant/WoodlandDisplay.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "SkeletalRenderPublic.h"
#include "../Radiance/CrownClock.h"
#include "GameFramework/GameStateBase.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#endif
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Math/RotationMatrix.h"
#include "GameFramework/Pawn.h"

void UWayfinderLens::ResetOptics()
{
    Pan = Tilt = 0.f;
    Angle = 0;
    FocusMetres = 0;
    Iris = 4.f;
    Compensation = 0.f;
}

bool UWayfinderLens::ProcessViewRotation(AActor* Target, float, FRotator&, FRotator& Delta)
{
    const auto* PC = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
    if (!Profile.IsValid() || !PC || !Target || Target != PC->GetPawn() || Photographing) return false;
    const auto& O = Profile->Options;
    if (O.Mouse==100 && O.Stick==100 && !O.DeadZone && !O.InvertMouse && !O.InvertStick) return false;
    float MX, MY, X, Y;
    PC->GetInputMouseDelta(MX, MY);
    PC->GetInputAnalogStickState(EControllerAnalogStick::CAS_RightStick, X, Y);
    const float Radius = FMath::Sqrt(X*X+Y*Y);
    // Enhanced Input has already combined the devices. Give an active
    // mouse priority when someone is using both in the same frame.
    if (!FMath::IsNearlyZero(MX) || !FMath::IsNearlyZero(MY))
    {
        Delta.Yaw *= O.Mouse*.01;
        Delta.Pitch *= O.Mouse*(O.InvertMouse ? -.01 : .01);
    }
    else if (Radius > 0.f)
    {
        const double Gain = Radius <= O.DeadZone*.01f ? 0. : O.Stick*.01;
        Delta.Yaw *= Gain;
        Delta.Pitch *= O.InvertStick ? -Gain : Gain;
    }
    return false;
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace {
void ResetStockShoulderState(UWayfinderLens& Lens)
{
    Lens.StockShoulderPawn.Reset();Lens.StockShoulderActive=false;Lens.StockShoulderLastVerified=false;Lens.StockShoulderClearSeconds=0.f;Lens.StockShoulderProbe=0;
}
void ApplyStockShoulderTrial(UWayfinderLens& Lens,APlayerController* PC,const ACharacter* Walker,const USpringArmComponent* Arm,const FCollisionShape& Probe,const FVector& Pivot,const FVector& Ray,const WildwoodStudio::FHanamiKnownWoodCameraWitness& SourceWitness,float DeltaTime,FMinimalViewInfo& View)
{
    auto& StockShoulderPawn=Lens.StockShoulderPawn;auto& StockShoulderActive=Lens.StockShoulderActive;
    auto& StockShoulderLastVerified=Lens.StockShoulderLastVerified;auto& StockShoulderClearSeconds=Lens.StockShoulderClearSeconds;
    auto& StockShoulderProbe=Lens.StockShoulderProbe;auto& StockShoulderIndex=Lens.StockShoulderIndex;
    auto& StockShoulderOffset=Lens.StockShoulderOffset;auto& StockShoulderLastWorld=Lens.StockShoulderLastWorld;
    const auto ResetShoulder=[&](){ResetStockShoulderState(Lens);};
    using namespace WildwoodStudio::HanamiStockCamera;
    if(StockShoulderPawn.Get()!=Walker){ResetShoulder();StockShoulderPawn=PC->GetPawn();StockShoulderIndex=0;}
    const auto* Capsule=Walker->GetCapsuleComponent();const auto OriginalRotation=View.Rotation;const float OriginalFov=View.FOV;
    const FVector OriginalPawn=Walker->GetActorLocation(),StockTarget=View.Location;
    const bool Down=FRotator::NormalizeAxis(View.Rotation.Pitch)<=-35.;
    const bool Requested=ShoulderRequested(FRotator::NormalizeAxis(View.Rotation.Pitch),SourceWitness.Complete,SourceWitness.KnownHit,SourceWitness.StartsInside,SourceWitness.CompressionEligible,SourceWitness.RejectedBelowBodyMinimum)&&SourceWitness.GroundValid;
    const FVector Right=FRotationMatrix(View.Rotation).GetUnitAxis(EAxis::Y).GetSafeNormal2D();
    const double HeightCap=SourceWitness.GroundCm+165.;
    // The existing physical channel intentionally ignores the
    // pawn. Independently require separation from the actual
    // scaled player capsule before calling the existing sweep.
    const auto CapsuleClear=[&](const FVector& C,double MarginCm=2.){
        if(!Capsule||!Capsule->IsRegistered())return false;
        const double R=Capsule->GetScaledCapsuleRadius(),H=Capsule->GetScaledCapsuleHalfHeight();
        const FVector Center=Capsule->GetComponentLocation(),Up=Capsule->GetUpVector();
        const double Along=FMath::Clamp(FVector::DotProduct(C-Center,Up),-FMath::Max(0.,H-R),FMath::Max(0.,H-R));
        return FVector::DistSquared(C,Center+Up*Along)>FMath::Square(R+Probe.GetSphereRadius()+MarginCm);
    };
    const auto Verified=[&](const FVector& C,bool LimitHeight){
        if(C.ContainsNaN()||FVector::Distance(Pivot,C)<80.||FVector::Distance(Pivot,C)>Ray.Size()+50.||!CapsuleClear(C)||(LimitHeight&&(!SourceWitness.GroundValid||C.Z>HeightCap)))return false;
        WildwoodStudio::FHanamiKnownWoodCameraWitness CandidateWitness;double Unused=0.;
        WildwoodStudio::HanamiKnownWoodCameraClamp(*PC->GetWorld(),Pivot,C,Probe.GetSphereRadius(),Unused,&CandidateWitness);
        // Legacy false alone is NOT clearance. Complete actual
        // source rows and explicit absent lower hit required.
        if(!CandidateWitness.Complete||!CandidateWitness.ActualTrees||CandidateWitness.KnownHit||CandidateWitness.StartsInside)return false;
        FHitResult Hit;FCollisionQueryParams Query(SCENE_QUERY_STAT(HanamiStockShoulder),false,Walker);
        if(PC->GetWorld()->SweepSingleByChannel(Hit,Pivot,C,FQuat::Identity,Arm->ProbeChannel,Probe,Query)||Hit.bStartPenetrating)return false;
        return !PC->GetWorld()->OverlapBlockingTestByChannel(C,FQuat::Identity,Arm->ProbeChannel,Probe,Query);
    };
    // A smooth transition must additionally clear the swept
    // segment between the two source-proven positions. The
    // capsule midpoint margin bounds the entire short segment.
    const auto VerifiedTransition=[&](const FVector& From,const FVector& To){
        if(!CapsuleClear((From+To)*.5,2.+FVector::Distance(From,To)*.5))return false;
        WildwoodStudio::FHanamiKnownWoodCameraWitness MotionWitness;double Unused=0.;
        WildwoodStudio::HanamiKnownWoodCameraClamp(*PC->GetWorld(),From,To,Probe.GetSphereRadius(),Unused,&MotionWitness);
        if(!MotionWitness.Complete||!MotionWitness.ActualTrees||MotionWitness.KnownHit||MotionWitness.StartsInside)return false;
        FHitResult Hit;FCollisionQueryParams Query(SCENE_QUERY_STAT(HanamiStockShoulderTransition),false,Walker);
        return !PC->GetWorld()->SweepSingleByChannel(Hit,From,To,FQuat::Identity,Arm->ProbeChannel,Probe,Query)&&!Hit.bStartPenetrating;
    };
    bool Applied=false,SafetyCut=false;FVector Chosen=StockTarget;
    if(Requested&&!Right.IsNearlyZero()){
        StockShoulderClearSeconds=0.f;
        const FVector Close=Pivot+Ray.GetSafeNormal()*FMath::Max(80.,Ray.Size()*SourceWitness.CompressionFraction-1.);
        // At most two new shoulder alternatives per frame. When
        // valid, always retry the remembered side first.
        unsigned Index=StockShoulderIndex;bool Found=false;
        for(unsigned Attempt=0;Attempt<2;++Attempt){
            Index=ShoulderNext(StockShoulderIndex,(StockShoulderActive?(Attempt==0?0u:1u+StockShoulderProbe%3u):StockShoulderProbe+Attempt));
            const FVector C=Close+Right*ShoulderOffsetsCm[Index];
            if(Verified(C,true)){Chosen=C;Found=true;break;}
        }
        StockShoulderProbe=(StockShoulderProbe+(StockShoulderActive?1u:2u))%4;
        if(Found){
            const FVector Last=Pivot+StockShoulderOffset;
            if(StockShoulderLastVerified&&Verified(Last,true)){
                const FVector Delta=Chosen-Last;
                const FVector Smooth=Last+Delta.GetClampedToMaxSize(ShoulderStep(DeltaTime));
                if(Verified(Smooth,true)&&VerifiedTransition(StockShoulderLastWorld,Smooth))Chosen=Smooth;else if(VerifiedTransition(StockShoulderLastWorld,Last))Chosen=Last;else SafetyCut=true;
            }else SafetyCut=true; // current unsafe original path cannot be blended honestly
            StockShoulderIndex=Index;StockShoulderProbe=0;Applied=true;StockShoulderActive=true;
        }else if(StockShoulderActive&&StockShoulderLastVerified&&Verified(Pivot+StockShoulderOffset,true)&&VerifiedTransition(StockShoulderLastWorld,Pivot+StockShoulderOffset)){Chosen=Pivot+StockShoulderOffset;Applied=true;}
    }else if(StockShoulderActive&&Down&&SourceWitness.Complete&&!SourceWitness.StartsInside){
        // Release only after stable direct stock opportunity; each
        // intermediate location is physically/source rechecked.
        const FVector Last=Pivot+StockShoulderOffset;
        const bool DirectClear=Verified(StockTarget,false);
        StockShoulderClearSeconds=DirectClear?StockShoulderClearSeconds+float(FMath::Clamp(DeltaTime,0.f,.05f)):0.f;
        if(StockShoulderClearSeconds>=ShoulderReleaseSeconds&&DirectClear){
            const FVector Smooth=Last+(StockTarget-Last).GetClampedToMaxSize(ShoulderStep(DeltaTime));
            if(Verified(Smooth,false)&&VerifiedTransition(StockShoulderLastWorld,Smooth)){Chosen=Smooth;Applied=true;if(FVector::DistSquared(Smooth,StockTarget)<=1.)StockShoulderActive=false;}
        }
        if(!Applied&&StockShoulderLastVerified&&Verified(Last,false)&&VerifiedTransition(StockShoulderLastWorld,Last)){Chosen=Last;Applied=true;}
    }
    if(Applied){
        View.Location=Chosen;StockShoulderOffset=Chosen-Pivot;StockShoulderLastWorld=Chosen;StockShoulderLastVerified=true;
        if(GFrameCounter%24==1||SafetyCut)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_STOCK_SHOULDER_APPLIED frame=%llu pawn_cm=%s camera_cm=%s stock_target_cm=%s side=%u offset_cm=%.1f requested=%d ground_cm=%.6f camera_height_cm=%.6f old_known_safe_cm=%.6f aim_pitch=%.6f aim_yaw=%.6f aim_roll=%.6f fov_before=%.6f fov_after=%.6f source_complete_no_lower_hit=1 physical_sweep_clear=1 endpoint_clear=1 capsule_clear=1 aim_unchanged=%d fov_unchanged=%d pawn_unchanged=%d safety_camera_cut=%d foliage_hidden=0 full_crown_clearance=0 release=0"),GFrameCounter,*OriginalPawn.ToCompactString(),*View.Location.ToCompactString(),*StockTarget.ToCompactString(),StockShoulderIndex,ShoulderOffsetsCm[StockShoulderIndex],int32(Requested),SourceWitness.GroundCm,View.Location.Z-SourceWitness.GroundCm,SourceWitness.RejectedSafeCm,OriginalRotation.Pitch,OriginalRotation.Yaw,OriginalRotation.Roll,double(OriginalFov),double(View.FOV),int32(View.Rotation.Equals(OriginalRotation,.0001)),int32(FMath::IsNearlyEqual(View.FOV,OriginalFov,.0001f)),int32(Walker->GetActorLocation().Equals(OriginalPawn,.001)),int32(SafetyCut));
    }else{
        StockShoulderActive=false;StockShoulderLastVerified=false;
        if(Requested&&GFrameCounter%24==1)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_STOCK_SHOULDER_HOLD frame=%llu pawn_cm=%s requested=1 lower_hit_before_safe_cm=%.6f complete_source=1 no_verified_alternate=1 legacy_fallback=1 foliage_hidden=0 release=0"),GFrameCounter,*OriginalPawn.ToCompactString(),SourceWitness.RejectedSafeCm);
        // A previously clear stock camera may provide a verified
        // easing origin when the lower branch later intrudes.
        if(Down&&!Requested&&SourceWitness.Complete&&SourceWitness.CompressionEligible&&Verified(StockTarget,false)){StockShoulderOffset=StockTarget-Pivot;StockShoulderLastWorld=StockTarget;StockShoulderLastVerified=true;StockShoulderProbe=0;}
    }
 }
}
#endif

bool UWayfinderLens::ModifyCamera(float DeltaTime, FMinimalViewInfo& View)
{
    if (!Profile.IsValid() || !CameraOwner || !CameraOwner->GetOwningPlayerController()) return false;
    auto* PC = CameraOwner->GetOwningPlayerController();
    const auto& Options = Profile->Options;
    if (!Coast.IsValid())
        for (TActorIterator<AIsland> It(PC->GetWorld()); It; ++It) { Coast = *It; break; }
    const float Sun = Coast.IsValid() ? Coast->DaylightWeight() : 0.f;
    auto& Grade = View.PostProcessSettings;
    // Only change the transient view. The shared spring arm, camera component,
    // reference views and Core's inspection target retain their own values.
    const bool OnPawn = PC->GetPawn() && PC->GetViewTarget() == PC->GetPawn();
    if (OnPawn)
    {
        // Shorten only the segment already cleared by the gameplay camera.
        // A zero length arm is first person. Never move that camera.
        if (Options.Distance < 100)
        {
            const auto* Arm = PC->GetPawn()->FindComponentByClass<USpringArmComponent>();
            if (Arm && Arm->TargetArmLength > 0.f)
            {
                const FVector Pivot = Arm->GetComponentLocation() + Arm->TargetOffset;
                const FVector Offset = View.Location - Pivot;
                const double Length = Offset.Size();
                if (Length > 150.)
                    View.Location = Pivot + Offset*FMath::Max(150./Length, Options.Distance*.01);
            }
        }
        if (Options.FieldOfView)
            View.FOV = FMath::Clamp(View.FOV * (Options.FieldOfView / 90.f), 20.f, 120.f);
    }
    using EBlurView = WayfinderBlur::View;
    EBlurView Target = OnPawn ? EBlurView::Walk : EBlurView::Other;
    const bool Eligible = !Photographing && !OpeningIsland.IsValid();
    bool Clarity = Eligible;
    bool WalkingLens = false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Keep the original blur only in the explicit comparison arm.
    static const bool Review = FParse::Param(FCommandLine::Get(),TEXT("RadianceReview"));
    if (Review && !FParse::Param(FCommandLine::Get(),TEXT("RadianceClarity"))) Clarity = false;
#endif
    if (Eligible && OnPawn)
    {
        const auto* Kit = PC->GetPawn()->FindComponentByClass<UFieldCamera>();
        const auto* Gaze = UFreeGazeCamera::Find(PC);
        // Recording the walk must preserve the same lens and blur as the adjacent frames.
        // Only the field instrument and its optical transition own a different view.
        WalkingLens=!(Kit && Kit->OwnsOptics()) && !(Gaze && Gaze->HasOpticalBlend());
        if (!WalkingLens) Target = EBlurView::OpticalPawn;
    }
    else if (Eligible && PC->GetWorld())
    {
        const auto* Bench = PC->GetWorld()->GetSubsystem<UWindwardWorkshop>();
        if (Bench && Bench->OwnsView(*PC)) Target = EBlurView::Workshop;
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Existing stock editor camera is the real grouped third-person owner;
    // FreeGaze is optional and keeps its own independent collision handling.
    const bool ShoulderTrial=WildwoodStudio::HanamiPreview02StockCanopyCamera()&&WildwoodStudio::HanamiPreview02ArtSurfaceRiparianScope()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02StockShoulderCamera"));
    const auto ResetShoulder=[this](){ResetStockShoulderState(*this);};
    if(WalkingLens&&OnPawn&&Eligible&&WildwoodStudio::HanamiPreview02StockCanopyCamera()&&!UFreeGazeCamera::Find(PC)){
        const auto* Walker=PC->GetCharacter();const auto* Arm=Walker?Walker->FindComponentByClass<USpringArmComponent>():nullptr;
        if(Arm&&Arm->TargetArmLength>.01f&&Arm->bDoCollisionTest&&PC->GetWorld()){
            const FVector Pivot=Arm->GetComponentLocation()+Arm->TargetOffset,Ray=View.Location-Pivot;
            const auto Probe=FCollisionShape::MakeSphere(FMath::Clamp(Arm->ProbeSize,12.f,24.f));
            double Safe=Ray.Size();WildwoodStudio::FHanamiKnownWoodCameraWitness SourceWitness;
            const bool DirectClamp=WildwoodStudio::HanamiKnownWoodCameraClamp(*PC->GetWorld(),Pivot,View.Location,Probe.GetSphereRadius(),Safe,ShoulderTrial?&SourceWitness:nullptr);
            if(DirectClamp&&Safe>=80.&&Safe<Ray.Size()){
                const FVector Candidate=Pivot+Ray.GetSafeNormal()*Safe;
                FHitResult Physical;FCollisionQueryParams Query(SCENE_QUERY_STAT(HanamiStockCanopyCamera),false,Walker);
                const bool Block=PC->GetWorld()->SweepSingleByChannel(Physical,Pivot,Candidate,FQuat::Identity,Arm->ProbeChannel,Probe,Query);
                if(!Block&&!Physical.bStartPenetrating){View.Location=Candidate;}
                if(GFrameCounter%24==1)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_STOCK_CAMERA_APPLIED stock_camera=1 physical_sweep_clear=%d actual_applied=%d aim_unchanged=1 fov_unchanged=1 foliage_hidden=0 full_crown_clearance=0 release=0"),int32(!Block&&!Physical.bStartPenetrating),int32(!Block&&!Physical.bStartPenetrating));
            }
            if(ShoulderTrial)ApplyStockShoulderTrial(*this,PC,Walker,Arm,Probe,Pivot,Ray,SourceWitness,DeltaTime,View);
            else ResetShoulder();
        }else ResetShoulder();
    }else ResetShoulder();
#endif
    if (Sun > 0.f && !WildwoodStudio::PreserveReferenceGrade(*PC,View,WalkingLens))
    {
        View.PostProcessBlendWeight = 1.f;
        Grade.bOverride_AutoExposureBias = true;
        Grade.AutoExposureBias += Sun * Options.DaylightTenths * .1f;
        Grade.bOverride_LocalExposureHighlightContrastScale = true;
        Grade.LocalExposureHighlightContrastScale = FMath::Lerp(Grade.LocalExposureHighlightContrastScale,.60f,Sun);
        Grade.bOverride_LocalExposureShadowContrastScale = true;
        // Match the night meter at handoff so the canopy never snaps darker.
        Grade.LocalExposureShadowContrastScale = FMath::Lerp(.67f,.73f,Sun);
        Grade.bOverride_BloomIntensity = true;
        Grade.BloomIntensity = FMath::Lerp(Grade.BloomIntensity,.15f,Sun);
    }
    static const bool Shoulder=Radiance::ForestSun::Extra(TEXT("RadianceShoulder"));
    if (Shoulder && WalkingLens && Coast.IsValid() && Coast->IsWildwood() &&
        PC->GetNetMode()==NM_Standalone && PC->GetWorld())
    {
        const auto* HUD=Cast<AWayfinderHUD>(PC->GetHUD());
        const auto* Client=PC->GetWorld()->GetGameViewport();
        if (HUD && (!HUD->IsFieldMenuOpen() || FieldVideo::Previewing()) && Client && Client->Viewport)
        {
            const bool Wide=Client->Viewport->IsHDRViewport();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            static const bool Match=!FApp::IsUnattended() ||
                FParse::Param(FCommandLine::Get(),TEXT("ClearDayShoulder"));
            const float Incoming=Grade.LocalExposureHighlightContrastScale;
            const bool Applied=!Wide && Radiance::ShapeDaylight(Grade,Sun,1.f,Match);
            static uint32 Samples=0;
            if (Samples==72 && Verdant::Wildwood::ReviewLayer(TEXT("HeightStudy")))
            {
                auto* Person=PC->GetCharacter();
                if (Person && !Person->bIsCrouched)
                {
                    const double Half=Person->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
                    const double Foot=Person->GetActorLocation().Z-Half;
                    TInlineComponentArray<USkeletalMeshComponent*> Bodies(Person);
                    for (auto* Body:Bodies)
                    {
                        if (!Body->IsRegistered() || !Body->GetSkeletalMeshAsset() || !Body->IsVisible()) continue;
                        TArray<FFinalSkinVertex> Skin;
                        Body->GetCPUSkinnedVertices(Skin,0);
                        if (Skin.IsEmpty()) continue;
                        FBox Box(ForceInit);
                        for (const auto& Vertex:Skin)
                            Box+=Body->GetComponentTransform().TransformPosition(FVector(Vertex.Position));
                        UE_LOG(LogTemp,Display,TEXT("AGE_PERSON mesh=%s height=%.2f feet=%.2f head=%.2f capsule=%.2f eyes=%.2f camera=%.2f fov=%.2f"),
                            *GetNameSafe(Body->GetSkeletalMeshAsset()),Box.GetSize().Z,Box.Min.Z-Foot,Box.Max.Z-Foot,
                            Half*2.,Person->GetPawnViewLocation().Z-Foot,View.Location.Z-Foot,View.FOV);
                    }
                }
            }
            if (Samples++<2 || Samples%120==0)
                UE_LOG(LogTemp,Display,TEXT("CANOPY_SDR day=%.4f in=%.4f expected=%.4f applied=%d out=%.4f threshold=%.4f strength=%.4f"),
                    Sun,Incoming,FMath::Lerp(1.f,Match ? .60f : .72f,Sun),int(Applied),Grade.LocalExposureHighlightContrastScale,
                    Grade.LocalExposureHighlightThreshold,Grade.LocalExposureHighlightThresholdStrength);
#else
            const bool Applied=!Wide && Radiance::ShapeDaylight(Grade,Sun,1.f,true);
#endif
            // The meter is scene-referred. Preserve the native HDR highlight transform.
            if ((Applied || (Wide && Grade.LocalExposureMethod==ELocalExposureMethod::Bilateral &&
                Grade.bOverride_LocalExposureShadowContrastScale)) && Coast->ReadyCanopy())
            {
                auto* Carrier=Coast->WildwoodCarrier();
                const auto* Meter=Carrier ? Cast<UHighwoodMeter>(Carrier->GetAssetUserDataOfClass(UHighwoodMeter::StaticClass())) : nullptr;
                if (Meter && Grade.AutoExposureMethod==AEM_Histogram && !Grade.bOverride_AutoExposureMinBrightness &&
                    !Grade.bOverride_AutoExposureMaxBrightness && !Grade.LocalExposureShadowContrastCurve &&
                    Grade.AutoExposureMinBrightness==-10.f && Grade.AutoExposureMaxBrightness==20.f)
                {
                    const FVector Local=Carrier->GetComponentTransform().InverseTransformPosition(PC->GetPawn()->GetActorLocation());
                    const float Cover=Meter->At(Local);
                    const float Rain=Coast->RainStrength(PC->GetWorld()->GetTimeSeconds());
                    const float Weight=Sun*Cover*(1.f-.55f*Rain);
                    int32 Arm=3;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    static const int32 Study=[](){
                        int32 Mode=3;
                        if (Verdant::Wildwood::ReviewLayer(TEXT("HeightStudy")))
                            FParse::Value(FCommandLine::Get(),TEXT("ShadeMode="),Mode);
                        return Mode;
                    }();
                    Arm=Study;
                    if (GFrameCounter%6==0)
                        UE_LOG(LogTemp,Display,TEXT("WOOD_EYE f=%llu local=%s arm=%d cover=%.5f weight=%.5f"),GFrameCounter,*Local.ToString(),Arm,Cover,Weight);
                    if (Arm==4 || Arm==6 || Arm==7 || Arm==8)
                    {
                        Grade.bOverride_AutoExposureMinBrightness=Grade.bOverride_AutoExposureMaxBrightness=true;
                        Grade.AutoExposureMinBrightness=Grade.AutoExposureMaxBrightness=-5.65f;
                    }
                    if (Arm==5) Grade.LocalExposureShadowContrastScale=1.f;
#endif
                    if (Weight>0.f && (Arm==1 || Arm==3))
                    {
                        // Blend in luminance so the meter starts responding at the
                        // edge. Brighter views retain their full histogram range.
                        Grade.bOverride_AutoExposureMinBrightness=true;
                        Grade.AutoExposureMinBrightness=FMath::Log2(FMath::Lerp(1.f/1024.f,FMath::Exp2(-5.36f),Weight));
                        if (Arm==3)
                            Grade.LocalExposureShadowContrastScale=FMath::Lerp(Grade.LocalExposureShadowContrastScale,.96f,Weight);
                    }
                }
            }
        }
    }
    // Hardware Lumen can leave almost no signal before tonemapping.
    // The reference leaves the light path unchanged. The optional eye
    // combines the local stand, recent image and native shadow-only curve.
    if (WalkingLens && Coast.IsValid() && Coast->IsWildwood() && FieldVideo::Running() &&
        FieldVideo::Quality().Lumen && FieldVideo::Quality().Hardware && Sun>0.f &&
        !Grade.bOverride_LumenSkylightLeaking && !Grade.bOverride_LumenFullSkylightLeakingDistance &&
        Grade.LumenSkylightLeaking==0.f)
    {
        auto* Carrier=Coast->WildwoodCarrier();
        if (Carrier && Carrier->GetAssetUserDataOfClass(UHighwoodMeter::StaticClass()))
        {
            float Sky=FieldVideo::SkySteps[FMath::Clamp(FieldVideo::Quality().Shelter,0,FieldVideo::LastSky)];
            float DistanceCm=400.f;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            // The fixed-EV comparison can sample the same pre-post-process grid
            // without applying the adaptive response.
            if (FieldVideo::Quality().Shelter!=FieldVideo::ForestAuto &&
                FParse::Param(FCommandLine::Get(),TEXT("ForestControl")) &&
                Verdant::Wildwood::ReviewLayer(TEXT("HeightStudy")))
                Radiance::SampleForest();
#endif
            if (FieldVideo::Quality().Shelter>=FieldVideo::AdaptiveSky)
            {
                if (ShadeIsland!=Coast || GFrameCounter-ShadeFrame>2)
                {
                    ShadeResponse=0.f;
                    ForestFrame=0;
                    ShadeIsland=Coast;
                    ShadeSun.Reset();
                }
                if (!ShadeSun.IsValid() && (ShadeFrame==0 || GFrameCounter-ShadeFrame>2 || GFrameCounter%60==0))
                {
                    for (TActorIterator<ADirectionalLight> It(PC->GetWorld());It;++It)
                    {
                        const auto* Actor=*It;
                        auto* Key=Actor->FindComponentByClass<UDirectionalLightComponent>();
                        if (!Key || Key->Mobility!=EComponentMobility::Movable || !Key->IsUsedAsAtmosphereSunLight()) continue;
                        ShadeSun=Key;
                        break;
                    }
                }
                // A narrow shaft or a low sun behind a trunk can fall outside
                // the metered percentiles. Give the whole backlit view priority.
                const auto* KeySun=ShadeSun.Get();
                const float Backlight=KeySun && KeySun->IsRegistered() && KeySun->GetWorld()==PC->GetWorld() ?
                    FMath::SmoothStep(.48f,.82f,float(FVector::DotProduct(View.Rotation.Vector(),-KeySun->GetForwardVector()))) : 1.f;
                const float SceneLight=Radiance::LastLuminance();
                const auto* Stand=CastChecked<UHighwoodMeter>(Carrier->GetAssetUserDataOfClass(UHighwoodMeter::StaticClass()));
                const auto LocalEye=Carrier->GetComponentTransform().InverseTransformPosition(View.Location);
                const float Canopy=Stand->At(LocalEye);
                // Require BOTH shelter and a dark image. A view into daylight
                // releases quickly. Protect sunlit values within the view with
                // the native luminance-weighted shadow curve, with no offset.
                const float Dark=FMath::IsFinite(SceneLight) && SceneLight>0.f ?
                    1.f-FMath::SmoothStep(.0023f,.0028f,SceneLight) : 0.f;
                const float Enclosed=FMath::SmoothStep(.6f,.98f,Canopy);
                const float Goal=Enclosed*Dark*(1.f-Backlight);
                if (ShadeFrame!=GFrameCounter)
                {
                    const float Tau=Goal>ShadeResponse ? 1.75f : .32f;
                    ShadeResponse+=(Goal-ShadeResponse)*(1.f-FMath::Exp(-FMath::Clamp(DeltaTime,0.f,.1f)/Tau));
                    ShadeFrame=GFrameCounter;
                }
                int32 Treatment=0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (Verdant::Wildwood::ReviewLayer(TEXT("HeightStudy")))
                {
                    FParse::Value(FCommandLine::Get(),TEXT("ShelterMethod="),Treatment);
                    if (Treatment==6)
                    {
                        // Separate dark-view diagnostics with the same live eye.
                        constexpr int32 Arms[]={7,1,7,2,7,3,7,4,7,5,7,0,7};
                        Treatment=GFrameCounter<1240 ? 7 : Arms[FMath::Min(12,int32((GFrameCounter-1240)/120))];
                    }
                }
#endif
                const float Amount=ShadeResponse<.001f ? 0.f : ShadeResponse*Enclosed;
                const int32 EyeStops=FieldVideo::Quality().Shelter-FieldVideo::FirstEye+1;
                // Fixed Eye settings on the comparison are ceilings, not a
                // reason to hold global exposure over newly visible sunlight.
                // Normal Wildwood retains its exact historical eye behaviour.
                const bool LanternEye=Coast->LanternComparison && EyeStops>0;
                if (FieldVideo::Quality().Shelter==FieldVideo::ForestAuto || LanternEye)
                {
                    Treatment=9;
                    const FVector PawnPosition=PC->GetPawn()->GetActorLocation();
                    const bool Reset=ForestPawn.Get()!=PC->GetPawn() || !ForestFrame ||
                        ForestFrame+1<GFrameCounter || CameraOwner->bGameCameraCutThisFrame ||
                        FVector::DistSquared(PawnPosition,ForestPosition)>FMath::Square(600.);
                    if (Reset)
                    {
                        ForestResponse={};
                        ForestStart=GFrameCounter;
                        ForestPawn=PC->GetPawn();
                    }
                    const auto Grid=Radiance::SampleForest();
                    const FVector Forward=View.Rotation.Vector();
                    const FVector Horizontal=Carrier->GetComponentTransform().InverseTransformVectorNoScale(Forward).GetSafeNormal2D();
                    Radiance::ForestEye::FInput Stimulus;
                    Stimulus.Cover=Canopy;
                    Stimulus.Ahead=.5f*(Stand->At(LocalEye+Horizontal*400.)+Stand->At(LocalEye+Horizontal*800.));
                    Stimulus.Sunward=Backlight;
                    Stimulus.Day=Sun;
                    Stimulus.Rain=FMath::Clamp(Coast->RainStrength(PC->GetWorld()->GetTimeSeconds()),0.f,1.f);
                    Stimulus.Elevation=KeySun ? -float(KeySun->GetForwardVector().Z) : 0.f;
                    Stimulus.Light=SceneLight;
                    Stimulus.Ground=Grid.Ground;
                    Stimulus.Centre=Grid.Centre;
                    const bool CanExtend=Grade.AutoExposureMethod==AEM_Histogram &&
                        !Grade.bOverride_HistogramLogMin && Grade.HistogramLogMin==-10.f;
                    Stimulus.High=CanExtend ? Grid.High : 0.f;
                    Stimulus.Dark=Grid.Dark;
                    Stimulus.Open=Grid.Open;
                    Stimulus.Lit=Grid.Lit;
                    Stimulus.Current=Grid.Frame && Grid.Frame>=ForestStart &&
                        FVector::DotProduct(Forward,Grid.Aim)>.90 && FVector::DistSquared(View.Location,Grid.Eye)<FMath::Square(350.);
                    if (ForestFrame!=GFrameCounter)
                    {
                        ForestResponse.Tick(Stimulus,DeltaTime);
                        ForestFrame=GFrameCounter;
                        ForestPosition=PawnPosition;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                        if (Verdant::Wildwood::ReviewLayer(TEXT("HeightStudy")))
                            UE_LOG(LogTemp,Display,TEXT("WOOD_FOREST_EV f=%llu source=%llu valid=%d pre=%.6g scene=%.8g p10=%.8g p50=%.8g p90=%.8g centre=%.8g ground=%.8g dark=%.6f open=%.6f lit=%.6f cover=%.5f ahead=%.5f enclosure=%.5f sunward=%.5f day=%.5f elevation=%.5f rain=%.5f daylight=%.5f darkness=%.5f sustained=%.5f normal=%.5f extra=%.5f base=%.5f deep=%.5f ev=%.5f reset=%d range=%.5f"),
                                GFrameCounter,Grid.Frame,int(Stimulus.Current),Grid.Pre,SceneLight,Grid.Low,Grid.Mid,Grid.High,
                                Grid.Centre,Grid.Ground,Grid.Dark,Grid.Open,Grid.Lit,Canopy,Stimulus.Ahead,ForestResponse.Enclosure,
                                Backlight,Sun,Stimulus.Elevation,Stimulus.Rain,ForestResponse.Daylight,ForestResponse.Darkness,
                                ForestResponse.Confidence,ForestResponse.BaseTarget,ForestResponse.DeepTarget,ForestResponse.Base,
                                ForestResponse.Deep,ForestResponse.Total(),int(Reset),ForestResponse.ExtendedRange);
#endif
                    }
                    if (CanExtend && ForestResponse.ExtendedRange>0.f)
                    {
                        Grade.bOverride_HistogramLogMin=true;
                        Grade.HistogramLogMin-=6.f*ForestResponse.ExtendedRange;
                    }
                    if (LanternEye)
                    {
                        const float Ceiling=FieldVideo::Quality().Shelter==FieldVideo::ForestAuto ? 4.f : float(EyeStops);
                        const auto Adjust=Radiance::LanternExposure::Resolve(Stimulus,ForestResponse,Ceiling);
                        Grade.AutoExposureBias+=Adjust.Exposure;
                        if (Grade.LocalExposureMethod==ELocalExposureMethod::Bilateral &&
                            Grade.bOverride_LocalExposureShadowContrastScale && !Grade.LocalExposureShadowContrastCurve &&
                            Grade.LocalExposureShadowContrastScale>.62f)
                            Grade.LocalExposureShadowContrastScale=FMath::Max(.62f,Grade.LocalExposureShadowContrastScale-Adjust.ShadowContrastDelta);
                        if (GFrameCounter%30==0 && FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke")))
                            UE_LOG(LogTemp,Display,TEXT("LANTERN_EYE f=%llu current=%d cover=%.5f sunward=%.5f dark=%.5f lit=%.5f open=%.5f requested_max=%.2f actual_ev=%.5f shadow_delta=%.5f"),
                                GFrameCounter,int(Stimulus.Current),Stimulus.Cover,Stimulus.Sunward,Stimulus.Dark,Stimulus.Lit,Stimulus.Open,Ceiling,Adjust.Exposure,Adjust.ShadowContrastDelta);
                    }
                    else Grade.AutoExposureBias+=ForestResponse.Total();
                }
                else if (EyeStops>0)
                {
                    // Metering compensation only. Leave indirect light, shadow
                    // grading, black level and both exposure limits unchanged.
                    Treatment=8;
                    Grade.AutoExposureBias+=float(EyeStops)*Amount*Sun;
                }
                const float Limit=FieldVideo::AdaptiveLimits[FMath::Clamp(FieldVideo::Quality().Shelter,FieldVideo::AdaptiveSky,FieldVideo::LastAdaptive)-FieldVideo::AdaptiveSky];
                Sky=Treatment==0 || Treatment==1 ? Limit*Amount : 0.f;
                if ((Treatment==0 || Treatment==2) && Amount>.001f &&
                    !Grade.bOverride_ColorGammaShadows && !Grade.bOverride_ColorCorrectionShadowsMax)
                {
                    Grade.bOverride_ColorGammaShadows=Grade.bOverride_ColorCorrectionShadowsMax=true;
                    Grade.ColorGammaShadows.W*=1.f+(Treatment==2 ? .42f : .16f*(Limit/.025f))*Amount*Sun;
                    Grade.ColorCorrectionShadowsMax=.14f;
                }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (Treatment==3) Grade.LocalExposureShadowContrastScale-=.16f*Amount*Sun;
                if (Treatment==4 && Grade.bOverride_AutoExposureMinBrightness)
                    Grade.AutoExposureMinBrightness-=.55f*Amount*Sun;
                if (Treatment==5 && !Grade.bOverride_FilmToe)
                {
                    Grade.bOverride_FilmToe=true;
                    Grade.FilmToe-=.08f*Amount*Sun;
                }
                if (GFrameCounter%6==0 && Verdant::Wildwood::ReviewLayer(TEXT("HeightStudy")))
                    UE_LOG(LogTemp,Display,TEXT("WOOD_ADAPT f=%llu scene=%.8f stand=%.5f goal=%.5f amount=%.5f gamma=%.5f method=%d backlight=%.5f bias=%.5f"),
                        GFrameCounter,SceneLight,Canopy,Goal,Amount,Grade.ColorGammaShadows.W,Treatment,Backlight,Grade.AutoExposureBias);
#endif
            }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Verdant::Wildwood::ReviewLayer(TEXT("HeightStudy")))
            {
                const auto* Args=FCommandLine::Get();
                int32 RangeCm=400;
                if (FParse::Value(Args,TEXT("ShelterDistance="),RangeCm))
                    DistanceCm=float(FMath::Clamp(RangeCm,100,2000));
                if (FParse::Param(Args,TEXT("ShelterSteps")) && GFrameCounter>=1240)
                {
                    const int32 I=FMath::Min(16,int32((GFrameCounter-1240)/90));
                    Sky=FieldVideo::SkySteps[FMath::Min(I,9)];
                    if (I>=10)
                    {
                        constexpr float Ranges[]={100.f,200.f,400.f,800.f,1600.f,2000.f,400.f};
                        DistanceCm=Ranges[I-10];
                        Sky=I==16 ? 0.f : .025f;
                    }
                }
            }
#endif
            if (Sky>0.f)
            {
                Grade.bOverride_LumenSkylightLeaking=true;
                Grade.LumenSkylightLeaking=Sky*Sun;
                Grade.bOverride_LumenFullSkylightLeakingDistance=true;
                Grade.LumenFullSkylightLeakingDistance=DistanceCm;
            }
        }
    }
    if (!WalkingLens || !OnPawn || Sun<=0.f || ForestFrame!=GFrameCounter)
        ForestFrame=0;
    if (WalkingLens && PC->GetWorld() && PC->GetWorld()->GetGameViewport())
    {
        const auto* Surface=PC->GetWorld()->GetGameViewport()->Viewport;
        FieldVideo::Camera(Grade,Surface && Surface->IsHDRViewport(),PC,View.PostProcessBlendWeight);
    }
    else FieldVideo::NonWalkingCamera(PC);
    // Private matched daylight contrast witness, after existing video owner.
    WildwoodStudio::ReviewHighlightContrast(*PC,View,WalkingLens);
    const int Blur = WayfinderBlur::Resolve(Target,Options.Blur,Options.ReducedMotion,Clarity);
    if (Blur >= 0)
    {
        Grade.bOverride_MotionBlurAmount = true;
        Grade.MotionBlurAmount = Blur * .01f;
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Review && PC->GetPawn() && Eligible)
    {
        static const TOptional<float> CloudEV=[]() -> TOptional<float>
        {
            float EV=0;
            const auto* Args=FCommandLine::Get();
            if (FParse::Param(Args,TEXT("RadianceCloudEdit")) && FParse::Param(Args,TEXT("BookRoute")) &&
                FParse::Param(Args,TEXT("RenderOffscreen")) && FParse::Param(Args,TEXT("unattended")) &&
                FParse::Value(Args,TEXT("RadianceCloudEV="),EV) && EV>=-10.f && EV<=16.f) return EV;
            return {};
        }();
        if (CloudEV.IsSet() && (Target==EBlurView::Walk || (WalkingLens && FParse::Param(FCommandLine::Get(),TEXT("RadianceField")))) && PC->GetNetMode()==NM_Standalone)
        {
            Grade.bOverride_AutoExposureMinBrightness=true;
            Grade.bOverride_AutoExposureMaxBrightness=true;
            Grade.AutoExposureMinBrightness=Grade.AutoExposureMaxBrightness=CloudEV.GetValue();
            UE_LOG(LogTemp,Display,TEXT("RAD_CLOUD_EYE f=%llu eye=%.5f,%.5f,%.5f aim=%.6f,%.6f,%.6f"),
                GFrameCounter,View.Location.X,View.Location.Y,View.Location.Z,View.Rotation.Pitch,View.Rotation.Yaw,View.Rotation.Roll);
        }
        auto* Control=Cast<AHorizonController>(PC);
        static const bool Measure=Verdant::Wildwood::ReviewLayer(TEXT("CanopyDepth")) &&
            FParse::Param(FCommandLine::Get(),TEXT("BookRoute")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RadianceClarity"));
        if (Measure && Control && Control->FirstPersonWalk() && WalkingLens && Target==EBlurView::Walk &&
            Coast.IsValid() && Coast->ReadyCanopy() && Coast->Recipe.ForestVersion==2 &&
            Coast->Digest==0x845b1ddbu && PC->GetNetMode()==NM_Standalone && PC->IsLocalController())
        {
            Control->CanopyReviewLand=Coast;
            Control->CanopyReviewFrame=GFrameCounter;
        }
        const auto* Kit=PC->GetPawn()->FindComponentByClass<UFieldCamera>();
        const FVector Speed=PC->GetPawn()->GetVelocity();
        UE_LOG(LogTemp,Display,TEXT("MOTION_HOST f=%llu view=%d trial=%d saved=%d reduced=%d requested=%d weight=%.4f first=%d kit=%d vx=%.3f vy=%.3f yaw=%.3f"),
            GFrameCounter,int32(Target),int32(Clarity),int32(Options.Blur),int32(Options.ReducedMotion),
            Blur,View.PostProcessBlendWeight,int32(Control && Control->FirstPersonWalk()),
            Kit ? Kit->CameraPhase() : -1,Speed.X,Speed.Y,View.Rotation.Yaw);
    }
#endif
    // One rendered scene, with a transient POV override only during the
    // first solo visit to the menu. Never move the walker or set view target.
    // Preserve the opening framing for the menu, except while a live
    // terrain survey owns this controller's view.
    const auto* SurveyView=PC->GetViewTarget();
    if (auto* Scene = OpeningIsland.Get(); Scene && Scene->Ready && !Scene->ReferenceViews.IsEmpty() &&
        !(SurveyView && SurveyView->ActorHasTag(TEXT("WayfinderTerrainSurvey"))))
    {
        const auto& CoastView = Scene->ReferenceViews[0];
        if (!FramedWorld.IsSet() || FramedWorld.GetValue() != Scene->WorldId)
        {
            FramedWorld = Scene->WorldId;
            OpeningOffset.Reset();
            // The v3 beach can extend beyond the authored open-water point.
            // Sample the actual terrain once per island along its outward radius.
            const FVector Outward = CoastView.Location.GetSafeNormal2D();
            if (CoastView.Location.Z > 100. && !CoastView.Location.ContainsNaN())
                for (int32 I = 0; I <= 60; ++I)
                {
                    const FVector Offset = CoastView.Location + Outward * (200. * I);
                    const FVector At = Scene->GetActorLocation() + Offset;
                    double Floor = 0.;
                    if (!Scene->FloorAt(At,Floor)) break;
                    if (Floor <= -60.)
                    {
                        OpeningOffset = Offset;
                        break;
                    }
                }
        }
        if (OpeningOffset.IsSet() && !CoastView.Rotation.ContainsNaN() && FMath::IsFinite(CoastView.FieldOfView))
        {
            View.Location = Scene->GetActorLocation() + OpeningOffset.GetValue();
            View.Rotation = CoastView.Rotation;
            // When the v3 strand pushes the opening seaward, keep the point
            // of the headland visible beside the book on the left.
            if (!OpeningOffset.GetValue().Equals(CoastView.Location))
                View.Rotation.Yaw -= .44f * FMath::Clamp(CoastView.FieldOfView,20.f,110.f);
            View.FOV = FMath::Clamp(CoastView.FieldOfView,20.f,110.f);
        }
    }
    if (!Photographing) return false;
    View.Rotation.Yaw += Pan;
    View.Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(View.Rotation.Pitch)+Tilt,-89.,89.);
    View.PostProcessBlendWeight = 1.f;
    if (Angle) View.FOV = Angle;
    auto& Post = View.PostProcessSettings;
    if (FocusMetres)
    {
        Post.bOverride_DepthOfFieldFocalDistance = true;
        Post.DepthOfFieldFocalDistance = FocusMetres * 100.f;
        Post.bOverride_DepthOfFieldFstop = true;
        Post.DepthOfFieldFstop = Iris;
    }
    if (Compensation != 0.f)
    {
        Post.bOverride_AutoExposureBias = true;
        Post.AutoExposureBias += Compensation;
    }
    return false;
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
void AHorizonController::UpdateHiddenComponents(const FVector& ViewLocation,TSet<FPrimitiveComponentId>& Hidden)
{
    Super::UpdateHiddenComponents(ViewLocation,Hidden);
    auto* Site=CanopyReviewLand.Get();
    if (!Site || CanopyReviewFrame!=GFrameCounter || Site->GetWorld()!=GetWorld() ||
        !Site->ReadyCanopy() || !FirstPersonWalk() || GetNetMode()!=NM_Standalone) return;
    using FBatch=UHierarchicalInstancedStaticMeshComponent;
    TInlineComponentArray<FBatch*> Batches(Site);
    TArray<FPrimitiveComponentId,TInlineAllocator<24>> Display;
    int32 Rows=0;
    for (const auto* Batch:Batches)
    {
        if (!Batch->ComponentHasTag(TEXT("MainStandDisplay"))) continue;
        if (!Batch->IsRegistered() || !Batch->IsVisible() || Batch->bHiddenInGame ||
            Batch->IsQueryCollisionEnabled() || Batch==Site->WildwoodCarrier() ||
            Hidden.Contains(Batch->GetPrimitiveSceneId())) return;
        Display.AddUnique(Batch->GetPrimitiveSceneId());
        Rows+=Batch->GetInstanceCount();
    }
    // Fail closed on a partial roster. Never remove terrain, younger layers or the query carrier.
    if (Display.Num()!=22 || Rows!=8922 || Site->WildwoodBodies()!=8594) return;
    if (const auto* Clock=GetWorld()->GetGameState())
        Radiance::CrownClock(*Site,Site->WoodlandWind,Clock->GetServerWorldTimeSeconds(),
            GetWorld()->GetTimeSeconds(),FLinearColor::Black,0.f,0.f,true);
    static const bool Bare=FParse::Param(FCommandLine::Get(),TEXT("CanopyHidden"));
    if (Bare)
    {
        for (const auto Id:Display) Hidden.Add(Id);
        for (const auto* Batch:Batches)
            if (Batch->ComponentHasTag(TEXT("HighwoodDisplay"))) Hidden.Add(Batch->GetPrimitiveSceneId());
    }
    UE_LOG(LogTemp,Display,TEXT("RAD_CANOPY_STATE f=%llu station=%s visible=%d groups=%d rows=%d"),
        GFrameCounter,GFrameCounter<1219 ? TEXT("Walk") : TEXT("Gold"),int32(!Bare),Display.Num(),Rows);
}
#endif
