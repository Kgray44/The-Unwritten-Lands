#include "WayfinderHUD.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WayfinderMenu.h"
#include "StudioClovirenLifecycleWitness.h"
#include "StudioHanamiFrameAttribution.h"
#include "StudioAstraShadowWitness.h"
#include "../WildwoodStudio/StudioMixedWalkDiagnostics.h"
#include "../WildwoodStudio/StudioGustStreamline.h"
#include "../WildwoodStudio/StudioControlledGustFrontNative.h"
#include "../WildwoodStudio/StudioMappedWaveCapture.h"
#include "../WildwoodStudio/StudioMappedWaveMaskPreflight.h"
#include "../WildwoodStudio/StudioSSSTrial.h"
#include "../WildwoodStudio/StudioBermudaTrialNative.h"
#include "../WildwoodStudio/StudioBermudaAlphaEdge.h"
#include "../WildwoodStudio/StudioShrubOpticalNative.h"
#include "../WildwoodStudio/StudioHanamiThe8FloorNative.h"
#include "../WildwoodStudio/StudioHanamiThe8MotionNative.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "../WildwoodStudio/StudioRoute.h"
#include "../WildwoodStudio/StudioHanamiLeafColorScope.h"
#include "../WildwoodStudio/StudioHanamiArtOpenSubstrateScope.h"
#include "../WildwoodStudio/StudioDuffBedsScope.h"
#include "../WildwoodStudio/StudioLeafTintEndpoint.h"
#include "../WildwoodStudio/ForestArtNative.h"
#include "../WildwoodStudio/StudioSkyVisibility.h"
#include "../WildwoodStudio/StudioWoodOcclusion.h"
#include "../WildwoodStudio/StudioCaptureReadiness.h"
#include "../WildwoodStudio/StudioHanamiCanonicalTransport.h"
#include "../WildwoodStudio/StudioHanamiAutoEyeWindow.h"
#include "../Radiance/Raster.h"
#include "../WildwoodStudio/StudioWaterClearFilmNativeSightline.h"
#include "../WildwoodStudio/StudioSlopeSequence.h"
#include "HAL/FileManager.h"
#include "../Radiance/HanamiPrimaryDepth.h"
#include "../Radiance/HanamiTerrainRaw.h"
#include "Misc/FileHelper.h"
#include "../WildwoodStudio/StudioTemporalMotion.h"
#include "../WildwoodStudio/StudioTransectMovementWitness.h"
#include "UObject/StrongObjectPtr.h"
#include "../Character/ExplorerCrouch.h"
#include "../Character/ExplorerGear.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "EngineUtils.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "UnrealClient.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "HAL/IConsoleManager.h"

namespace Shrub=WildwoodStudio::ShrubOptical;

// Exact active master identity for the same native terrain MID. The Art
// derivative retains the original moss finish/debug ABI; never accept an
// arbitrary material or switch renderer controls on a different terrain.
static FORCENOINLINE bool StudioCoverageSubstrateMaterialMatches(UMaterialInstanceDynamic* MID,bool MossOnly)
{
    if(!MID||!MID->GetMaterial())return false;
    const FString Path=MID->GetMaterial()->GetPathName();
    if(WildwoodStudio::HanamiPreview02ArtOverhaul()){
        float Active=-1.f;
        const bool Undercoat=WildwoodStudio::HanamiPreview02PetalDepositUndercoat();
        const bool ExactPath=Path==(WildwoodStudio::HanamiArtOpenSubstrateNative::Requested()?WildwoodStudio::HanamiArtOpenSubstrateNative::SelectedMaster(Undercoat):WildwoodStudio::HanamiLeafColor::Requested()?(Undercoat?WildwoodStudio::HanamiLeafColor::PetalMaster:WildwoodStudio::HanamiLeafColor::ArtMaster):(Undercoat?TEXT("/Game/Foundry/StudioTerrain/HanamiPetalDeposit/M_HanamiPetalDeposit.M_HanamiPetalDeposit"):TEXT("/Game/Foundry/StudioTerrain/HanamiArtForestFloor/M_HanamiArtForestFloor.M_HanamiArtForestFloor")));
        const bool Scalar=MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioArtForestFloorActive")),Active);
        float Deposit=-1.f;const bool DepositReady=!Undercoat||(MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioPetalDepositActive")),Deposit)&&Deposit==1.f);
        float Open=-1.f;const bool OpenReady=!WildwoodStudio::HanamiArtOpenSubstrateNative::Requested()||(MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioArtOpenSubstrateActive")),Open)&&Open==1.f);
        float Living=-1.f;const bool LivingReady=!WildwoodStudio::HanamiArtOpenSubstrateNative::LivingRequested()||(MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioLivingSurfaceRolesActive")),Living)&&Living==1.f);
        const bool Admit=ExactPath&&Scalar&&Active==1.f&&DepositReady&&OpenReady&&LivingReady;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SUBSTRATE_ACTIVE_MASTER path=%s typed_art=1 actual_active=%.6f scalar_read=%d moss_only=%d admitted=%d release=0"),*Path,Active,int32(Scalar),int32(MossOnly),int32(Admit));
        return Admit;
    }
    return Path==TEXT("/Game/Foundry/StudioTerrain/HanamiRockMossFinish/M_HanamiRockMossFinish.M_HanamiRockMossFinish")||
        (!MossOnly&&Path==TEXT("/Game/Foundry/StudioTerrain/HanamiGroundAntiRepeat3m/M_HanamiGroundAntiRepeat3m.M_HanamiGroundAntiRepeat3m"));
}

// The real mixed-walk state machine is deliberately separate from the large
// coverage dispatcher: MSVC C4883 otherwise disables optimization of the whole
// dispatcher when the independent long stream witness is added.
static FORCENOINLINE bool StudioMixedHanamiWalkStep(AWayfinderHUD& HUD,const TCHAR* Args,AHorizonController* PC,ACharacter* Walker,AIsland* Site,double Now,
    bool Hanami,bool PrimaryDepth,bool LongHanami,TFunctionRef<bool(const TCHAR*)> Fail,
    TFunctionRef<void(FKey,bool)> GameKey,TFunctionRef<bool()> Grounded,
    TFunctionRef<bool(const FVector&,const FVector&,double,double&,int32&,FString*)> DryCorridor,int32 GroupedWalk=0)
{
        FString OwnerTraceHash;const bool OwnerTrace=LongHanami&&FParse::Value(Args,TEXT("StudioHanamiOwnerTrajectory="),OwnerTraceHash);const bool OwnerPrefix=OwnerTrace&&OwnerTraceHash.Equals(TEXT("14417e02bec5f71502fde671b90fcb261f19e45a"),ESearchCase::IgnoreCase);
        const bool TypedSurvey=WildwoodStudio::HanamiPreview02SurveyScope();
        const bool CanonicalEye=TypedSurvey||FParse::Param(Args,TEXT("StudioHanamiCanonicalEye"));FString CanonicalValue,CanonicalDir;
        const bool CanonicalScope=Hanami&&PrimaryDepth&&!LongHanami&&FApp::IsUnattended()&&
            !WildwoodStudio::HanamiAttendedPreviewRequested()&&WildwoodStudio::HanamiMappedV7Requested()&&
            FParse::Value(Args,TEXT("UserDir="),CanonicalDir)&&(TypedSurvey||FPaths::GetCleanFilename(CanonicalDir).Contains(TEXT("-CanonicalEye-")));
        if(FParse::Value(Args,TEXT("StudioHanamiCanonicalEye="),CanonicalValue)||(CanonicalEye&&!CanonicalScope))return Fail(TEXT("invalid isolated Hanami canonical eye scope"));
        const bool LegacyAutoEye=WildwoodStudio::HanamiAutoEyeRequested();
        const bool Pair=WildwoodStudio::HanamiPreview02EyePair();
        const bool AutoEye=LegacyAutoEye||(Pair&&WildwoodStudio::Preview02EyePairState.Auto);
        if(LegacyAutoEye&&(!CanonicalScope||!CanonicalEye||!WildwoodStudio::HanamiAutoEyeScope(Args)))return Fail(TEXT("invalid private automatic eye calibration scope"));
        // Independent states per actual sequence, one compiled implementation.
        // 0=legacy standalone, 1=group long, 2=group forest, 3=group field.
        struct FWalkState {
            WildwoodStudio::AutoEye::Window AutoEyeWindow;
            TWeakObjectPtr<ACameraActor> CanonicalCamera;
            TArray<TWeakObjectPtr<AActor>> CanonicalSelfHidden;
            FVector CanonicalPivot=FVector::ZeroVector,CanonicalEyeTarget=FVector::ZeroVector;
            double CanonicalLead=0.,CanonicalFov=0.;
            int32 Stage=0,Leg=0,Station=0,View=0;uint64 RequestFrame=0,StableFrame=0;int32 Stable=0;
            double Deadline=0.,NextStation=0.,SegmentLength=0.,GateLogAt=0.,ViewRetryAt=0.;FVector2D SegmentStart=FVector2D::ZeroVector,SegmentDir=FVector2D::ZeroVector;FVector StationPawn=FVector::ZeroVector,ShotEye=FVector::ZeroVector;FRotator ShotAim=FRotator::ZeroRotator;double ShotFov=0.;
            bool Suppressed=false,Held=false,InitialFirstPerson=false,ViewChanged=false,BufferHeld=false;
            int32 CorrectionLeg=-1,CorrectionPulses=0;double CorrectionStarted=0.;FVector2D CorrectionStart=FVector2D::ZeroVector;
            FString PreviousBuffer,Pending;int64 PriorBytes=-1;
            AIsland::FStudioMixedWalkRoute Route;TStrongObjectPtr<UStudioTransectMovementWitness> Motion;
            WildwoodStudio::FStudioCaptureReadiness Ready;
            FStudioHanamiFrameAttribution Attribution;TArray<double> HanamiWall,HanamiGame,HanamiGPU;uint64 HanamiPriorFrame=0;double HanamiPriorWall=0.;int32 HanamiSkipped=0;
        };
        if(GroupedWalk<0||GroupedWalk>3)return Fail(TEXT("invalid grouped state index"));
        // Explicit editor-only disposable grouped route; never enable from
        // an ordinary owner launch. Group ownership and output path are
        // independently admitted by the existing coverage dispatcher.
        FString AttributionDir;
        const bool GroupedAttribution=GroupedWalk>0&&Hanami&&WildwoodStudio::HanamiPreview02GroupedScope()&&
            FApp::IsUnattended()&&FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("SaveToUserDir"))&&
            !WildwoodStudio::HanamiAttendedPreviewRequested()&&FParse::Value(Args,TEXT("UserDir="),AttributionDir)&&
            FPaths::IsSamePath(FPaths::GetPath(AttributionDir),TEXT("D:/UnwrittenLands/Tests"))&&
            FPaths::GetCleanFilename(AttributionDir).StartsWith(TEXT("WayfinderTest-Studio-Review-Preview02-"))&&
            (WildwoodStudio::HanamiPreview02ArtSurfaceRiparianScope()||FPaths::GetCleanFilename(AttributionDir).Contains(TEXT("-Grouped-")));
        const bool AttributionRequested=(OwnerTrace||GroupedAttribution)&&FParse::Param(Args,TEXT("StudioHanamiFrameAttribution"));
        static FWalkState WalkStates[4];auto& StateRef=WalkStates[GroupedWalk];
        auto& AutoEyeWindow=StateRef.AutoEyeWindow;auto& CanonicalCamera=StateRef.CanonicalCamera;auto& CanonicalSelfHidden=StateRef.CanonicalSelfHidden;auto& CanonicalPivot=StateRef.CanonicalPivot;auto& CanonicalEyeTarget=StateRef.CanonicalEyeTarget;
        auto& CanonicalLead=StateRef.CanonicalLead;auto& CanonicalFov=StateRef.CanonicalFov;
        auto& Stage=StateRef.Stage;auto& Leg=StateRef.Leg;auto& Station=StateRef.Station;auto& View=StateRef.View;auto& RequestFrame=StateRef.RequestFrame;auto& StableFrame=StateRef.StableFrame;auto& Stable=StateRef.Stable;
        auto& Deadline=StateRef.Deadline;auto& NextStation=StateRef.NextStation;auto& SegmentLength=StateRef.SegmentLength;auto& GateLogAt=StateRef.GateLogAt;auto& ViewRetryAt=StateRef.ViewRetryAt;
        auto& SegmentStart=StateRef.SegmentStart;auto& SegmentDir=StateRef.SegmentDir;auto& StationPawn=StateRef.StationPawn;auto& ShotEye=StateRef.ShotEye;auto& ShotAim=StateRef.ShotAim;auto& ShotFov=StateRef.ShotFov;
        auto& Suppressed=StateRef.Suppressed;auto& Held=StateRef.Held;auto& InitialFirstPerson=StateRef.InitialFirstPerson;auto& ViewChanged=StateRef.ViewChanged;auto& BufferHeld=StateRef.BufferHeld;
        auto& CorrectionLeg=StateRef.CorrectionLeg;auto& CorrectionPulses=StateRef.CorrectionPulses;auto& CorrectionStarted=StateRef.CorrectionStarted;auto& CorrectionStart=StateRef.CorrectionStart;
        auto& PreviousBuffer=StateRef.PreviousBuffer;auto& Pending=StateRef.Pending;auto& PriorBytes=StateRef.PriorBytes;auto& Route=StateRef.Route;auto& Motion=StateRef.Motion;auto& Ready=StateRef.Ready;
        auto& Attribution=StateRef.Attribution;auto& HanamiWall=StateRef.HanamiWall;auto& HanamiGame=StateRef.HanamiGame;auto& HanamiGPU=StateRef.HanamiGPU;
        auto& HanamiPriorFrame=StateRef.HanamiPriorFrame;auto& HanamiPriorWall=StateRef.HanamiPriorWall;auto& HanamiSkipped=StateRef.HanamiSkipped;
        auto* VP=HUD.GetWorld()->GetGameViewport();auto* Buffer=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
        const auto MoveLease=[&](bool Ignore){if(Suppressed!=Ignore){PC->SetIgnoreMoveInput(Ignore);Suppressed=Ignore;}};
        const auto Release=[&](){for(const auto& Key:{EKeys::W,EKeys::A,EKeys::S,EKeys::D})GameKey(Key,false);Held=false;};
        const auto RestoreBuffer=[&](){if(BufferHeld&&VP&&Buffer){Buffer->Set(*PreviousBuffer,ECVF_SetByCode);VP->SetViewMode(VMI_Lit);BufferHeld=false;}};
        // A canonical measurement camera is the actual first-person-equivalent
        // main viewport, but its independent view target is NOT the pawn.
        // OwnerNoSee alone cannot hide that pawn from the detached camera.
        // Match the proven local Lantern self-visibility lease: own pawn and
        // actual attached actors only. Never hide vegetation, change world
        // geometry, move the pawn, or modify an existing local hidden actor.
        const auto CanonicalSelfMask=[&](){
            if(!CanonicalScope||!CanonicalEye||!CanonicalCamera.IsValid()||!PC->IsLocalController()||PC->GetPawn()!=Walker)return false;
            TArray<AActor*> Own;Walker->GetAttachedActors(Own,true,true);Own.AddUnique(Walker);
            for(auto* Actor:Own){if(!IsValid(Actor))continue;
                if(Actor!=Walker&&!Actor->IsAttachedTo(Walker))return false;
                const TObjectPtr<AActor> Ptr(Actor);if(!PC->HiddenActors.Contains(Ptr)){PC->HiddenActors.Add(Ptr);CanonicalSelfHidden.Add(Actor);}
            }
            return PC->HiddenActors.Contains(TObjectPtr<AActor>(Walker));
        };
        const auto RestoreCanonical=[&](){
            WildwoodStudio::CanonicalTransport::Clear();
            if(auto* Camera=CanonicalCamera.Get()){PC->SetViewTarget(Walker);Camera->Destroy();}
            const int32 Added=CanonicalSelfHidden.Num();int32 Removed=0;
            for(const auto& Ref:CanonicalSelfHidden)if(auto* Actor=Ref.Get())Removed+=PC->HiddenActors.Remove(TObjectPtr<AActor>(Actor));
            CanonicalSelfHidden.Reset();CanonicalCamera.Reset();
            if(Added)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CANONICAL_SELF_MASK_RESTORE newly_hidden=%d removed=%d remaining=0 local_view_only=1 world_vegetation_hidden=0 release=0"),Added,Removed);
        };
        const auto Stop=[&](){WildwoodStudio::SetPreview02EyePairAuto(false,GFrameCounter);if(PrimaryDepth)Radiance::HanamiDepth::Cancel();RestoreCanonical();RestoreBuffer();Release();MoveLease(false);if(Motion.IsValid()){Motion->End();Motion.Reset();}if(ViewChanged&&PC->ProvinceFirstPerson()!=InitialFirstPerson)PC->ToggleView();Attribution.Flush();};
        const auto Abort=[&](const TCHAR* Why){WildwoodStudio::StudioCancelMixedWalkPlans(*Site);Stop();return Fail(Why);};
        const auto Local=[&](){const auto P=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;return FVector2D(P.X,P.Y);};
        const auto SetStage=[&](int32 S,double Timeout=90.){Stage=S;Deadline=Now+Timeout;Stable=0;StableFrame=0;};
        const auto Settled=[&](){if(StableFrame==GFrameCounter)return false;const bool Seq=StableFrame&&StableFrame+1==GFrameCounter;StableFrame=GFrameCounter;
            if(Walker->GetVelocity().Size2D()>5.||HUD.GetWorld()->GetDeltaSeconds()>.08){Stable=0;return false;}Stable=Seq?Stable+1:1;return Stable>=3;};
        if(Deadline>0.&&Now>Deadline){
            const auto Position=Local();int32 ActualNear=0,ActualFar=0;
            const bool Resident=Site->StudioCoverageResident(Position,ActualNear,ActualFar,true);
            const auto Contact=Site->SampleEnvironment(Walker->GetActorLocation());const auto* Move=Walker->GetCharacterMovement();
            UE_LOG(LogTemp,Warning,TEXT("STUDIO_MIXED_WALK_TIMEOUT stage=%d leg=%d station=%d view=%d local_m=%.6f,%.6f movement_mode=%d contact_valid=%d contact_water=%d first_requested=%d first_actual=%d pawn_view=%d stable=%d resident=%d near=%d far=%d dt=%.6f velocity_cmps=%.6f canonical_requested=%d canonical_valid=%d actual_view_matches=%d auto_samples=%u"),
                Stage,Leg,Station,View,Position.X,Position.Y,(Move?int32(Move->MovementMode.GetValue()):int32(MOVE_None)),int32(Contact.bValid),int32(Contact.Water.Valid),int32(PC->ProvinceFirstPerson()),int32(PC->FirstPersonWalk()),int32(PC->GetViewTarget()==Walker),Stable,int32(Resident),ActualNear,ActualFar,HUD.GetWorld()->GetDeltaSeconds(),Walker->GetVelocity().Size2D(),int32(CanonicalEye),int32(CanonicalCamera.IsValid()),int32(CanonicalEye?(CanonicalCamera.IsValid()&&PC->GetViewTarget()==CanonicalCamera.Get()):PC->FirstPersonWalk()),AutoEyeWindow.Size);
            return Abort(TEXT("mixed forest walk stage timed out"));
        }
        if(Stage==0){
            if(!WildwoodStudio::StudioMixedWalkPlansPending(*Site)){Attribution.Begin(AttributionRequested,GroupedWalk);Release();MoveLease(true);}
            TArray<AIsland::FStudioMixedWalkRoute> Plans;
            if(!Site->StudioMixedWalkPlans(Plans)){
                if(WildwoodStudio::StudioMixedWalkPlansPending(*Site)){
                    if(Deadline<=0.){
                        // Only the typed disposable landscape plan receives this
                        // bounded precommit budget; movement/seat/capture gates
                        // and ordinary/owner routes keep their original deadlines.
                        const bool LandscapePlan=LongHanami&&WildwoodStudio::HanamiPreview02Scope()&&
                            WildwoodStudio::HanamiPreview02LandscapeArm()!=WildwoodStudio::HanamiPreview02::LandscapeArm::Off&&
                            FParse::Param(Args,TEXT("StudioHanamiPreview02AsyncRoute"));
                        if(LandscapePlan){
                            Deadline=Now+360.;
                            UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_ASYNC_BUDGET seconds=360 absolute=1 precommit_only=1 fallback=0 release=0"));
                        }else if(Deadline<=0.)Deadline=Now+120.;
                    }
                    return true;
                }
                return Abort(TEXT("no source planned dry mixed hardwood walk"));
            }
            Route=Plans[0];if(Route.Points.Num()<3||((Hanami&&!LongHanami)?(Route.Points.Num()!=5||Route.Length<28.||Route.Length>120.):OwnerTrace?(OwnerPrefix?(Route.Points.Num()!=51||Route.Length<100.||Route.Length>120.):(Route.Points.Num()!=58||Route.Length<120.||Route.Length>135.)):(Route.Length<200.||Route.Length>300.)))return Abort(TEXT("invalid actual planned walk length"));
            FVector Seat;if(!Site->StudioCoverageSeat(Route.Points[0],Walker,Seat)||!Walker->TeleportTo(Seat,FRotator::ZeroRotator,false,false))return Abort(TEXT("initial mixed route physical seat failed"));
            InitialFirstPerson=PC->ProvinceFirstPerson();ViewRetryAt=0.;GateLogAt=0.;
            Walker->GetCharacterMovement()->StopMovementImmediately();SetStage(1,120.);return true;
        }
        const auto M=Local();int32 Near=0,Far=0;
        if(Stage==1){
            const bool ActualGround=Grounded();
            const bool PawnView=PC->GetViewTarget()==Walker;
            // The first review tick may precede the normal camera/boom owner
            // binding. ToggleView can legitimately decline that input. Retry
            // only while the actual first-person mode is still off and this
            // controller already owns the real player pawn view; never toggle
            // an enabled mode back off merely because its target is pending.
            if(ActualGround&&PawnView&&PC->IsLocalController()&&!PC->ProvinceFirstPerson()&&Now>=ViewRetryAt){
                ViewRetryAt=Now+.5;PC->ToggleView();
                ViewChanged|=PC->ProvinceFirstPerson()!=InitialFirstPerson;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_VIEW_REQUEST initial_first=%d requested_first=%d actual_first=%d pawn_view=%d"),
                    int32(InitialFirstPerson),int32(PC->ProvinceFirstPerson()),int32(PC->FirstPersonWalk()),int32(PC->GetViewTarget()==Walker));
            }
            const bool ActualFirst=PC->FirstPersonWalk(),ActualSettled=ActualGround&&ActualFirst&&Settled();
            const bool Resident=Site->StudioCoverageResident(M,Near,Far);
            if(Now>=GateLogAt){
                GateLogAt=Now+2.;const auto Contact=Site->SampleEnvironment(Walker->GetActorLocation());const auto* Move=Walker->GetCharacterMovement();
                UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_READY stage=1 local_m=%.6f,%.6f nominal_m=%.6f,%.6f grounded=%d movement_mode=%d contact_valid=%d contact_water=%d requested_first=%d actual_first=%d pawn_view=%d settled=%d stable=%d resident=%d near=%d far=%d dt=%.6f velocity_cmps=%.6f"),
                    M.X,M.Y,Route.Points[0].X,Route.Points[0].Y,int32(ActualGround),(Move?int32(Move->MovementMode.GetValue()):int32(MOVE_None)),int32(Contact.bValid),int32(Contact.Water.Valid),int32(PC->ProvinceFirstPerson()),int32(ActualFirst),int32(PC->GetViewTarget()==Walker),int32(ActualSettled),Stable,int32(Resident),Near,Far,HUD.GetWorld()->GetDeltaSeconds(),Walker->GetVelocity().Size2D());
            }
            if(!ActualGround||!ActualFirst||!ActualSettled||!Resident)return true;
            if(FVector2D::Distance(M,Route.Points[0])>.35)return Abort(TEXT("initial actual mixed walk drift"));
            Motion.Reset(NewObject<UStudioTransectMovementWitness>(&HUD));if(!Motion.IsValid()||!Motion->Begin(*Walker))return Abort(TEXT("actual movement witness unavailable"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_COMMIT planned_m=%.6f points=%d planned_oak_stations=%d initial_relocations=1 post_commit_relocations=0"),Route.Length,Route.Points.Num(),Route.OakStations);
            for(int32 I=0;I<Route.Points.Num();++I)UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_POINT index=%d xy=%.6f,%.6f"),I,Route.Points[I].X,Route.Points[I].Y);
            if(LongHanami)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LONG_COMMIT frame=%llu planned_m=%.6f points=%d signature_stations=%d async=%d capture=0 post_commit_relocations=0"),GFrameCounter,Route.Length,Route.Points.Num(),Route.OakStations,int32(WildwoodStudio::HanamiPreview02LongWalk()||FParse::Param(Args,TEXT("StudioHanamiAsyncStreamPacing"))));
            NextStation=0.;SetStage(2);return true;
        }
        FString Why;if(!Grounded()||!Motion.IsValid()||!Motion->ReadCurrent(Why))return Abort(TEXT("actual continuous mixed walk motion owner or ground lost"));
        const double Walk=Motion->TravelM();
        if(Stage==2){
            if(!Suppressed||Held||!Settled())return true;
            // Long diagnostic measures uninterrupted streaming between actual
            // segment turns, not repeated full-ring wait + screenshot pauses.
            // Every next segment still needs the actual dry capsule corridor
            // below; real ground and movement-owner checks remain mandatory.
            if(!LongHanami&&!Site->StudioCoverageResident(M,Near,Far))return true;
            if(LongHanami){
                const bool FullResident=Site->StudioCoverageResident(M,Near,Far);
                if(OwnerTrace&&Leg==Route.Points.Num()-1&&!FullResident)return true; // actual settled end identity
                const auto Contact=Site->SampleEnvironment(Walker->GetActorLocation());
                if(!Contact.bValid||Contact.Water.Valid||FVector2D::Distance(M,Route.Points[Leg])>.75)return Abort(TEXT("long Hanami actual grounded checkpoint mismatch"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LONG_CHECKPOINT frame=%llu index=%d xy=%.6f,%.6f walked_m=%.6f near=%d canopy=%d full_resident=%d actual_ground=1 capture=0"),GFrameCounter,Leg,M.X,M.Y,Walk,Near,Far,int32(FullResident));
                if(Leg==Route.Points.Num()-1){
                    if((OwnerTrace?(OwnerPrefix?(Walk<100.||Walk>120.):(Walk<120.||Walk>135.)):(Walk<200.||Walk>300.))||Walk<Route.Length*.90||Walk>Route.Length*1.1||Motion->Events()<100)return Abort(TEXT("actual long Hanami movement insufficient"));
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LONG_PASS frame=%llu walked_m=%.6f legs=%d owner_events=%llu capture=0 post_commit_relocations=0 release=0"),GFrameCounter,Walk,Leg,Motion->Events());
                    Stop();
                    if(GroupedWalk!=0){
                        if(!WildwoodStudio::HanamiPreview02AdvanceGrouped(WildwoodStudio::HanamiPreview02::GroupPhase::Long,GFrameCounter))return Fail(TEXT("grouped long phase handoff refused"));
                        return true;
                    }
                    FPlatformMisc::RequestExit(false);return false;
                }
            }
            if(!LongHanami&&((Hanami?Station<=Leg:Walk>=NextStation)||Leg==Route.Points.Num()-1)){
                // Canonical paired research only: synchronous streaming can
                // overshoot a scheduled endpoint before W release. Reacquire
                // the same exact nominal endpoint using measured, bounded
                // grounded input pulses, never widening capture tolerance.
                if(CanonicalEye){
                    const FVector2D Nominal=Route.Points[Leg],Delta=Nominal-M;
                    if(Delta.Size()>.75){
                        if(Leg<=0||Delta.Size()>1.8||!PC->FirstPersonWalk())return Abort(TEXT("canonical endpoint outside physical correction envelope"));
                        if(CorrectionLeg!=Leg){CorrectionLeg=Leg;CorrectionPulses=0;}
                        if(CorrectionPulses>=6)return Abort(TEXT("canonical endpoint physical correction exhausted"));
                        const auto Dir=Site->GetActorTransform().TransformVectorNoScale(FVector(Delta.X,Delta.Y,0.)).GetSafeNormal();
                        const auto* Move=Walker->GetCharacterMovement();double Required=0.;int32 Samples=0;
                        const double Pulse=.12;
                        if(!Move||Move->GetMaxSpeed()<=0.||!DryCorridor(Walker->GetActorLocation(),Dir,Pulse,Required,Samples,&Why))
                            return Abort(TEXT("canonical endpoint physical correction corridor refused"));
                        PC->SetControlRotation(FRotator(0,Dir.Rotation().Yaw,0));MoveLease(false);
                        if(PC->IsMoveInputIgnored())return Abort(TEXT("canonical endpoint correction input suppressed"));
                        ++CorrectionPulses;CorrectionStart=M;CorrectionStarted=Now;
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CANONICAL_REACQUIRE_BEGIN station=%d leg=%d pulse=%d actual=%.6f,%.6f nominal=%.6f,%.6f distance_m=%.6f dry_samples=%d pawn_relocated=0"),Station,Leg,CorrectionPulses,M.X,M.Y,Nominal.X,Nominal.Y,Delta.Size(),Samples);
                        GameKey(EKeys::W,true);Held=true;SetStage(8,3.);return true;
                    }
                }
                if(Hanami){
                    const FString GroundStage=FString::Printf(TEXT("HanamiStation%d"),Station);
                    if(!Site->StudioGroundTextureReadback(GroundStage,false)){
                        if(Now>=GateLogAt){GateLogAt=Now+10.;Site->StudioGroundTextureReadback(GroundStage,true);}
                        return true;
                    }
                    Site->StudioGroundTextureReadback(GroundStage,true);
                    TArray<double> LightRead;if(!Site->StudioMacroLighting(LightRead)||LightRead.Num()!=11)return Abort(TEXT("actual Hanami lighting owner unavailable"));
                    const auto CV=[](const TCHAR* Name){const auto* V=IConsoleManager::Get().FindConsoleVariable(Name);return V?V->GetInt():-999;};
                    const int32 RT=CV(TEXT("r.RayTracing")),Enabled=CV(TEXT("r.RayTracing.Enable")),HW=CV(TEXT("r.Lumen.HardwareRayTracing")),GI=CV(TEXT("r.DynamicGlobalIlluminationMethod")),VSM=CV(TEXT("r.Shadow.Virtual.Enable")),Fog=CV(TEXT("r.VolumetricFog"));
                    if(RT!=1||Enabled!=1||HW!=1||GI!=1||VSM!=1||Fog!=1)return Abort(TEXT("actual Hanami hardware transport inactive"));
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LIGHT station=%d rt=%d rt_enable=%d lumen_hw=%d gi_method=%d vsm=%d fog=%d values=%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f"),Station,RT,Enabled,HW,GI,VSM,Fog,LightRead[0],LightRead[1],LightRead[2],LightRead[3],LightRead[4],LightRead[5],LightRead[6],LightRead[7],LightRead[8],LightRead[9],LightRead[10]);
                }
                if(!Site->StudioMixedWalkWitness(M,Station))return Abort(TEXT("actual signed mixed habitat station unavailable"));
                StationPawn=Walker->GetActorLocation();Motion->LockCapture();
                if(CanonicalEye){
                    // Existing actual source route reached with the original movement witness.
                    // No post-commit pawn relocation. The measurement eye is an independent,
                    // explicitly labelled main-viewport camera, not the player camera.
                    const FVector2D Nominal=Route.Points[Leg];
                    if(!PC->FirstPersonWalk()||!PC->PlayerCameraManager||FVector2D::Distance(M,Nominal)>.75)return Abort(TEXT("canonical eye before real station arrival"));
                    FVector Seat;if(!Site->StudioCoverageSeat(Nominal,Walker,Seat))return Abort(TEXT("canonical eye exact nominal collision seat refused"));
                    const FVector LocalSeat=Site->GetActorTransform().InverseTransformPosition(Seat)*.01;
                    if(FVector2D::Distance(FVector2D(LocalSeat.X,LocalSeat.Y),Nominal)>.0001)return Abort(TEXT("canonical eye fallback seat not exact nominal"));
                    const auto Floor=Site->SampleContact(Seat,nullptr);const auto* Capsule=Walker->GetCapsuleComponent();const auto* Gear=Walker->FindComponentByClass<UExplorerGear>();
                    if(!Floor.bValid||Floor.Water.Valid||FMath::Abs(Floor.FloorZ-(Seat.Z-112.))>3.||!Capsule||!Gear||Walker->bIsCrouched)return Abort(TEXT("canonical eye actual dry collision or standing rig refused"));
                    const double Half=Capsule->GetScaledCapsuleHalfHeight(),BaseEye=FMath::Clamp(double(Walker->BaseEyeHeight),0.,FMath::Max(0.,Half-2.));
                    CanonicalLead=FMath::Clamp(double(Gear->EyeLead),0.,FMath::Min(32.,FMath::Max(0.,double(Capsule->GetScaledCapsuleRadius())-4.)));
                    CanonicalFov=PC->PlayerCameraManager->GetFOVAngle();
                    if(!FMath::IsNearlyEqual(CanonicalLead,30.,.0001)||!FMath::IsNearlyEqual(CanonicalFov,90.,.03)||Half<=0.||BaseEye<=0.)return Abort(TEXT("canonical eye actual neutral standing rig changed"));
                    CanonicalPivot=FVector(Seat.X,Seat.Y,Floor.FloorZ+Half+BaseEye);
                    auto* Camera=HUD.GetWorld()->SpawnActor<ACameraActor>();if(!Camera)return Abort(TEXT("canonical eye native camera unavailable"));
                    CanonicalCamera=Camera;WildwoodStudio::CanonicalTransport::Bind(*PC,*Camera);auto* Component=Camera->GetCameraComponent();const auto OriginalView=PC->PlayerCameraManager->GetCameraCacheView();
                    if(!Component||OriginalView.ProjectionMode!=ECameraProjectionMode::Perspective)return Abort(TEXT("canonical eye original perspective unavailable"));
                    Component->SetFieldOfView(float(CanonicalFov));Component->SetProjectionMode(OriginalView.ProjectionMode);Component->AspectRatio=OriginalView.AspectRatio;Component->bConstrainAspectRatio=OriginalView.bConstrainAspectRatio;
                    Component->PostProcessSettings=OriginalView.PostProcessSettings;Component->PostProcessBlendWeight=OriginalView.PostProcessBlendWeight;
                    Camera->SetActorLocationAndRotation(CanonicalPivot,PC->GetControlRotation());
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CANONICAL_STATION station=%d leg=%d frame=%llu nominal=%.6f,%.6f actual_pawn=%.6f,%.6f seat_cm=%.6f,%.6f,%.6f floor_cm=%.6f pivot_cm=%.6f,%.6f,%.6f half_cm=%.6f base_eye_cm=%.6f lead_cm=%.6f fov=%.6f source_collision=1 actual_ground=1 water=0 pawn_relocated=0 diagnostic_camera=1"),
                        Station,Leg,uint64(GFrameCounter),Nominal.X,Nominal.Y,M.X,M.Y,Seat.X,Seat.Y,Seat.Z,Floor.FloorZ,CanonicalPivot.X,CanonicalPivot.Y,CanonicalPivot.Z,Half,BaseEye,CanonicalLead,CanonicalFov);
                }
                View=0;SetStage(4);return true;
            }
            if(Leg>=Route.Points.Num()-1)return Abort(TEXT("mixed route endpoint sequence"));
            SegmentStart=M;const auto D=Route.Points[Leg+1]-M;SegmentLength=D.Size();SegmentDir=D.GetSafeNormal();
            if(SegmentLength<1.||SegmentLength>25.5)return Abort(TEXT("actual segment path differs"));
            const auto Direction=Site->GetActorTransform().TransformVectorNoScale(FVector(SegmentDir.X,SegmentDir.Y,0.));
            const auto* Move=Walker->GetCharacterMovement();double Required=0.;int32 Samples=0;
            if(!Move||Move->GetMaxSpeed()<=0.||!DryCorridor(Walker->GetActorLocation(),Direction,100.*SegmentLength/Move->GetMaxSpeed(),Required,Samples,&Why))return Abort(OwnerTrace?*FString::Printf(TEXT("actual resident dry capsule segment obstructed leg=%d reason=%s"),Leg,*Why):TEXT("actual resident dry capsule segment obstructed"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_SEGMENT index=%d from=%.6f,%.6f to=%.6f,%.6f actual_capsule_samples=%d required_cm=%.6f"),Leg,M.X,M.Y,Route.Points[Leg+1].X,Route.Points[Leg+1].Y,Samples,Required);
            PC->SetControlRotation(FRotator(0,Direction.Rotation().Yaw,0));MoveLease(false);if(PC->IsMoveInputIgnored())return Abort(TEXT("actual player move input suppressed"));
            if(Hanami){HanamiWall.Reset();HanamiGame.Reset();HanamiGPU.Reset();HanamiPriorFrame=0;HanamiPriorWall=0.;HanamiSkipped=0;}
            if(LongHanami)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LONG_LEG_BEGIN frame=%llu leg=%d"),GFrameCounter,Leg);
            GameKey(EKeys::W,true);Held=true;SetStage(3,45.);return true;
        }
        if(Stage==3){
            const auto D=M-SegmentStart;const double Along=FVector2D::DotProduct(D,SegmentDir),Cross=FMath::Abs(D.X*SegmentDir.Y-D.Y*SegmentDir.X);
            if(!Held||Suppressed||Cross>.65||Along<-.35||Along>SegmentLength+1.2)return Abort(TEXT("actual mixed walk corridor left"));
            if(Hanami&&GFrameCounter!=HanamiPriorFrame){
                if(HanamiPriorFrame&&GFrameCounter==HanamiPriorFrame+1&&Now>HanamiPriorWall){
                    const double WallMs=(Now-HanamiPriorWall)*1000.;
                    HanamiWall.Add(WallMs);HanamiGame.Add(FApp::GetDeltaTime()*1000.);
                    FString WholeFloorHitchScope;
                    if((OwnerTrace||FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiWholeFloorGeometry="),WholeFloorHitchScope))&&WallMs>50.)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LONG_HITCH frame=%llu previous=%llu leg=%d wall_ms=%.6f game_dt_ms=%.6f xy_m=%.6f,%.6f over100=%d"),GFrameCounter,HanamiPriorFrame,Leg,WallMs,FApp::GetDeltaTime()*1000.,M.X,M.Y,int32(WallMs>100.));
                    const uint32 Cycle=GDynamicRHI?RHIGetGPUFrameCycles(0):0;if(Cycle)HanamiGPU.Add(FPlatformTime::ToMilliseconds(Cycle));Attribution.Add(GFrameCounter,HanamiPriorFrame,Leg,WallMs,FApp::GetDeltaTime()*1000.,Cycle);
                }else if(HanamiPriorFrame)++HanamiSkipped;
                HanamiPriorFrame=GFrameCounter;HanamiPriorWall=Now;
            }
            if(Along>=SegmentLength-.35){
                if(Hanami){
                    HanamiWall.Sort();HanamiGame.Sort();HanamiGPU.Sort();
                    const int32 Count=HanamiWall.Num();if(Count<10||HanamiGPU.IsEmpty()||!GDynamicRHI)return Abort(TEXT("insufficient real Hanami movement performance samples"));
                    double Sum=0.,Tail=0.;for(double Ms:HanamiWall)Sum+=Ms;const int32 TailCount=FMath::Max(1,FMath::CeilToInt(Count*.01));
                    for(int32 I=Count-TailCount;I<Count;++I)Tail+=HanamiWall[I];
                    FTextureMemoryStats Memory;RHIGetTextureMemoryStats(Memory);const auto Host=FPlatformMemory::GetStats();
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PERF leg=%d frames=%d skipped=%d wall_fps=%.3f one_percent_low_fps=%.3f p95_ms=%.3f p99_ms=%.3f game_dt_p50_ms=%.3f gpu_p50_ms=%.3f gpu_p99_ms=%.3f gpu_samples=%d process_ram_bytes=%llu available_ram_bytes=%llu texture_stream_bytes=%llu texture_nonstream_bytes=%llu dedicated_bytes=%lld graphics_budget_bytes=%lld texture_pool_bytes=%lld capacity_not_usage=1 capture=0"),
                        Leg,Count,HanamiSkipped,1000.*Count/Sum,1000.*TailCount/Tail,HanamiWall[Count*95/100],HanamiWall[Count*99/100],HanamiGame[Count/2],HanamiGPU[HanamiGPU.Num()/2],HanamiGPU[HanamiGPU.Num()*99/100],HanamiGPU.Num(),static_cast<unsigned long long>(Host.UsedPhysical),static_cast<unsigned long long>(Host.AvailablePhysical),static_cast<unsigned long long>(Memory.StreamingMemorySize),static_cast<unsigned long long>(Memory.NonStreamingMemorySize),static_cast<long long>(Memory.DedicatedVideoMemory),static_cast<long long>(Memory.TotalGraphicsMemory),static_cast<long long>(Memory.TexturePoolSize));
                }
                if(LongHanami)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LONG_LEG_END frame=%llu leg=%d"),GFrameCounter,Leg);
                Release();MoveLease(true);++Leg;SetStage(2);
            }
            return true;
        }
        if(Stage==4){
            if(!Suppressed||Held||FVector::Dist(StationPawn,Walker->GetActorLocation())>8.)return Abort(TEXT("station player moved"));
            const auto D=Route.Points[FMath::Min(Leg+1,Route.Points.Num()-1)]-Route.Points[FMath::Max(0,Leg==Route.Points.Num()-1?Leg-1:Leg)];
            const auto Direction=Site->GetActorTransform().TransformVectorNoScale(FVector(D.X,D.Y,0.));
            // Lit views 0..3, then matched native depth buffer at the same
            // three eye-level orientations. Upward canopy is explicitly separate.
            const bool GroundView=Hanami&&View==7;const int32 Bearing=GroundView?0:(View<4?View:View-4);const bool Depth=View>=4&&!GroundView;
            if(!VP||!Buffer)return Abort(TEXT("actual installed depth buffer target unavailable"));
            if(Depth&&!PrimaryDepth&&!BufferHeld){PreviousBuffer=Buffer->GetString();Buffer->Set(TEXT("SceneDepthWorldUnits"),ECVF_SetByCode);VP->SetViewMode(VMI_VisualizeBuffer);BufferHeld=true;}
            if(!Depth||PrimaryDepth){RestoreBuffer();if(VP->ViewModeIndex!=VMI_Lit)return Abort(TEXT("ordinary Lit view missing"));}
            ShotAim=FRotator(GroundView?-58.:(Bearing==3?60.:0.),Direction.Rotation().Yaw+(Bearing==1?180.:Bearing==2?90.:0.),0.);
            PC->SetControlRotation(ShotAim);
            if(CanonicalEye){
                auto* Camera=CanonicalCamera.Get();if(!Camera)return Abort(TEXT("canonical camera lease missing"));
                CanonicalEyeTarget=CanonicalPivot+FRotator(0.,ShotAim.Yaw,0.).Vector()*CanonicalLead;
                FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioCanonicalEye),true);Params.AddIgnoredActor(Walker);Params.AddIgnoredActor(Camera);
                FHitResult Hit;if(HUD.GetWorld()->SweepSingleByChannel(Hit,CanonicalPivot,CanonicalEyeTarget,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(2.f),Params))return Abort(TEXT("canonical eye actual optical clearance obstructed"));
                if(!CanonicalSelfMask())return Abort(TEXT("canonical local own-avatar visibility lease refused"));
                Camera->SetActorLocationAndRotation(CanonicalEyeTarget,ShotAim);PC->SetViewTarget(Camera);
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CANONICAL_SELF_MASK station=%d view=%d own_pawn_hidden=1 newly_hidden=%d pawn_eye_gap_cm=%.6f local_view_only=1 same_canonical_pose=1 world_vegetation_hidden=0 release=0"),
                    Station,View,CanonicalSelfHidden.Num(),FVector::Dist2D(Walker->GetActorLocation(),CanonicalEyeTarget));
            }
            if(Pair)WildwoodStudio::SetPreview02EyePairAuto(!Depth,GFrameCounter);
            if(LegacyAutoEye||Pair)AutoEyeWindow.Reset();
            SetStage(5,60.);return true;
        }
        if(Stage==5){
            if(!Settled()||!(CanonicalEye?(CanonicalCamera.IsValid()&&PC->GetViewTarget()==CanonicalCamera.Get()):PC->FirstPersonWalk())||!PC->PlayerCameraManager||FVector::Dist(StationPawn,Walker->GetActorLocation())>8.)return true;
            const auto Eye=PC->PlayerCameraManager->GetCameraLocation();const auto Aim=PC->PlayerCameraManager->GetCameraRotation();
            if(FMath::RadiansToDegrees(Aim.Quaternion().AngularDistance(ShotAim.Quaternion()))>.1)return true;
            if(CanonicalEye&&(FVector::Dist(Eye,CanonicalEyeTarget)>.10||FMath::Abs(PC->PlayerCameraManager->GetFOVAngle()-CanonicalFov)>.03))return true;
            if(CanonicalEye){
                const int32 PriorMasked=CanonicalSelfHidden.Num();
                if(!CanonicalSelfMask())return Abort(TEXT("canonical own-avatar visibility lease changed"));
                if(CanonicalSelfHidden.Num()!=PriorMasked){AutoEyeWindow.Reset();return true;}
            }
            const auto Contact=Site->SampleEnvironment(Eye);const double EyeHeight=Eye.Z-Contact.FloorZ;
            if(!Contact.bValid||EyeHeight<115.||EyeHeight>215.)return Abort(TEXT("actual eye-level first person camera not physical"));
            const bool Depth=View>=4&&!(Hanami&&View==7);if(Depth&&!PrimaryDepth&&(!BufferHeld||Buffer->GetString()!=TEXT("SceneDepthWorldUnits")||VP->ViewModeIndex!=VMI_VisualizeBuffer))return Abort(TEXT("native depth buffer owner changed"));
            const FString Label=(Hanami?(Pair&&AutoEye?FString::Printf(TEXT("HanamiWalk%02dView%dAuto"),Station,View):FString::Printf(TEXT("HanamiWalk%02dView%d"),Station,View)):FString::Printf(TEXT("MixedWalk%02dView%d"),Station,View));if(!Ready.Poll(Label))return true;
            if(CanonicalEye){
                WildwoodStudio::CanonicalTransport::FObserved Observed;
                if(AutoEye){
                    if(!WildwoodStudio::CanonicalTransport::ReadAuto(GFrameCounter,Eye,Aim.Vector(),PC->PlayerCameraManager->GetFOVAngle(),Observed))return true;
                    if(!Depth){
                        Radiance::FStudioTransportSample Sample;
                        if(!Radiance::ReadStudioTransport(Pair?WildwoodStudio::Preview02EyePairState.Epoch:1,Sample)||Sample.EyeFrame>GFrameCounter||GFrameCounter-Sample.EyeFrame>8||
                           FVector::Dist(Sample.Scene.Eye,Eye)>.10||FVector::DotProduct(Sample.Scene.Aim,Aim.Vector())<.999998)return true;
                        // A delayed prior arm cannot qualify or reject the next one. The same actual fresh epoch and pose checks remain mandatory.
                        if(Pair&&(Sample.EyeFrame<WildwoodStudio::Preview02EyePairState.Start||Sample.Scene.Frame<WildwoodStudio::Preview02EyePairState.Start||Observed.Frame<WildwoodStudio::Preview02EyePairState.Start))return true;
                        if(!FMath::IsFinite(Sample.Pre)||Sample.Pre<=0.f||!FMath::IsFinite(Sample.Scene.Pre)||Sample.Scene.Pre<=0.f||Sample.Fixed||Sample.Mask!=31u||Sample.HardwareGI!=1||Sample.VSM!=1||Sample.LightingMode!=0||Sample.RayTracing!=1||
                           (Sample.ExposureMethod!=int32(AEM_Histogram)&&Sample.ExposureMethod!=int32(AEM_Basic))||
                           !FMath::IsNearlyEqual(Sample.Highlight,.60f,.0001f)||!FMath::IsNearlyEqual(Sample.Shadow,.73f,.0001f)){
                            UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_AUTO_EYE_POLICY_HOLD station=%d view=%d pair=%d epoch=%u eye_frame=%llu scene_frame=%llu observed_frame=%llu mask=%u fixed=%d hwgi=%d vsm=%d mode=%d rt=%d method=%d highlight=%.7g shadow=%.7g eye_pre=%.9g scene_pre=%.9g release=0"),
                                Station,View,int32(Pair),Sample.Epoch,Sample.EyeFrame,Sample.Scene.Frame,Observed.Frame,Sample.Mask,int32(Sample.Fixed),Sample.HardwareGI,Sample.VSM,Sample.LightingMode,Sample.RayTracing,Sample.ExposureMethod,Sample.Highlight,Sample.Shadow,Sample.Pre,Sample.Scene.Pre);
                            return Abort(TEXT("actual automatic exposure renderer/lens policy changed"));
                        }
                        if(!AutoEyeWindow.Add({Sample.EyeFrame,Sample.Scene.Frame,Now,double(Sample.PreviousExposure),double(Sample.PreviousLuminance),double(Sample.Scene.Mid)}))return true;
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_AUTO_EYE_SAMPLE station=%d view=%d eye_frame=%llu scene_frame=%llu time=%.9f exposure=%.9g luminance=%.9g raw_mid=%.9g eye_pre=%.9g scene_pre=%.9g fixed=0 method=%d hwgi=%d vsm=%d mode=%d highlight=%.6f shadow=%.6f"),Station,View,Sample.EyeFrame,Sample.Scene.Frame,Now,Sample.PreviousExposure,Sample.PreviousLuminance,Sample.Scene.Mid,Sample.Pre,Sample.Scene.Pre,Sample.ExposureMethod,Sample.HardwareGI,Sample.VSM,Sample.LightingMode,Sample.Highlight,Sample.Shadow);
                        const auto* Lens=IConsoleManager::Get().FindConsoleVariable(TEXT("r.EyeAdaptation.LensAttenuation"));const auto* Extended=IConsoleManager::Get().FindConsoleVariable(TEXT("r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange"));
                        if(!Lens||!Extended)return Abort(TEXT("actual eye lens calibration CVar missing"));
                        WildwoodStudio::AutoEye::Result Cal;
                        if(!AutoEyeWindow.Settled(Lens->GetFloat(),Extended->GetFloat(),Cal)){
                            // Diagnostic readback only. Do not change, bypass or
                            // widen any existing actual automatic-eye condition.
                            if(Now>=GateLogAt){GateLogAt=Now+2.;WildwoodStudio::AutoEye::Result Measured;
                                const bool Full=AutoEyeWindow.Measure(Lens->GetFloat(),Extended->GetFloat(),Measured);
                                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_AUTO_EYE_UNSETTLED station=%d view=%d samples=%u full_window=%d first_scene=%llu last_scene=%llu gain_ratio=%.9g luminance_ratio=%.9g raw_ratio=%.9g gain_limit=%.3f luminance_raw_limit=%.3f derived_ev=%.9g camera_identity=1 capture_ready=1 diagnostic_only=1 optical_qualified=0 release=0"),
                                    Station,View,AutoEyeWindow.Size,int32(Full),Measured.FirstScene,Measured.LastScene,Measured.ExposureSpread,Measured.LuminanceSpread,Measured.RawSpread,WildwoodStudio::AutoEye::ExposureRatio,WildwoodStudio::AutoEye::LuminanceRatio,Measured.EV);}
                            return true;
                        }
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_AUTO_EYE_SETTLED station=%d view=%d samples=12 first_scene=%llu last_scene=%llu exposure=%.9g luminance=%.9g raw_mid=%.9g q=%.9g extended=%.0f derived_fixed_ev=%.9g gain_ratio=%.9g luminance_ratio=%.9g raw_ratio=%.9g fixed=0 release=0"),Station,View,Cal.FirstScene,Cal.LastScene,Cal.Exposure,Cal.Luminance,Cal.RawMid,Lens->GetFloat(),Extended->GetFloat(),Cal.EV,Cal.ExposureSpread,Cal.LuminanceSpread,Cal.RawSpread);
                    }
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_AUTO_EYE_TRANSPORT station=%d view=%d render_frame=%llu request_frame=%llu fixed=0 main=1 lit=1 eye=%.6f,%.6f,%.6f direction=%.9f,%.9f,%.9f fov=%.6f depth=%d"),Station,View,Observed.Frame,uint64(GFrameCounter),Observed.Eye.X,Observed.Eye.Y,Observed.Eye.Z,Observed.Direction.X,Observed.Direction.Y,Observed.Direction.Z,Observed.Fov,int32(Depth));
                }else{
                if(!WildwoodStudio::CanonicalTransport::Read(GFrameCounter,Eye,Aim.Vector(),PC->PlayerCameraManager->GetFOVAngle(),Observed,TypedSurvey?WildwoodStudio::HanamiPreview02ReferenceEV():-4.614979)||(Pair&&Observed.Frame<WildwoodStudio::Preview02EyePairState.Start))return true;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CANONICAL_TRANSPORT station=%d view=%d render_frame=%llu request_frame=%llu fixed=1 ev=%.6f main=1 lit=1 eye=%.6f,%.6f,%.6f direction=%.9f,%.9f,%.9f fov=%.6f"),Station,View,Observed.Frame,uint64(GFrameCounter),Observed.EV,Observed.Eye.X,Observed.Eye.Y,Observed.Eye.Z,Observed.Direction.X,Observed.Direction.Y,Observed.Direction.Z,Observed.Fov);
                }
            }
            if(TypedSurvey){
                const double Live=HUD.GetWorld()->GetTimeSeconds();
                const double Phase=WildwoodStudio::Preview02ClimateTime(HUD.GetWorld(),Site->HasAuthority(),Live);
                if(Phase!=WildwoodStudio::Preview02SurveyClimateSeconds)return Abort(TEXT("matched survey actual climate clock unbound"));
                const FVector2D Wind=Site->WindAt(Phase);
                if(Pair&&AutoEye){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_EYE_PAIR_AUTO_CLIMATE station=%d view=%d frame=%llu owner_time=%.6f live_time=%.6f wind=%.6f,%.6f rain=%.6f wet=%.6f actual_owner=1 diagnostic_only=1"),Station,View,GFrameCounter,Phase,Live,Wind.X,Wind.Y,Site->RainAt(Eye,Phase),Site->GroundWetness(Phase));}
                else {UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_OPTICAL_CLIMATE station=%d view=%d frame=%llu owner_time=%.6f live_time=%.6f wind=%.6f,%.6f rain=%.6f wet=%.6f actual_owner=1 diagnostic_only=1"),Station,View,GFrameCounter,Phase,Live,Wind.X,Wind.Y,Site->RainAt(Eye,Phase),Site->GroundWetness(Phase));}
            }
            FString CaptureDir=FPaths::ProjectSavedDir()/TEXT("Screenshots");
            if(GroupedWalk==2||GroupedWalk==3){
                CaptureDir=CaptureDir/(GroupedWalk==2?TEXT("Preview02Forest"):TEXT("Preview02Field"));
                if(!IFileManager::Get().DirectoryExists(*CaptureDir)&&!IFileManager::Get().MakeDirectory(*CaptureDir,true))return Abort(TEXT("grouped fresh survey capture folder refused"));
            }
            Pending=CaptureDir/(Label+(Depth&&PrimaryDepth?TEXT(".r32"):TEXT(".png")));if(FPaths::FileExists(Pending)||FScreenshotRequest::IsScreenshotRequested())return Abort(TEXT("fresh mixed forest raster required"));
            if(Pair&&AutoEye){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_EYE_PAIR_AUTO_SHOT station=%d view=%d epoch=%u frame=%llu eye=%.6f,%.6f,%.6f aim=%.6f,%.6f,%.6f fov=%.6f no_fixed=1"),Station,View,WildwoodStudio::Preview02EyePairState.Epoch,GFrameCounter,Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,PC->PlayerCameraManager->GetFOVAngle());}
            else {UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_SHOT station=%d view=%d leg=%d walked_m=%.6f first_person=%d diagnostic_eye=%d eye_cm=%.5f,%.5f,%.5f eye_height_cm=%.5f aim=%.5f,%.5f,%.5f fov=%.5f buffer=%s frame=%llu"),Station,View,Leg,Walk,int32(PC->FirstPersonWalk()),int32(CanonicalEye),Eye.X,Eye.Y,Eye.Z,EyeHeight,Aim.Pitch,Aim.Yaw,Aim.Roll,PC->PlayerCameraManager->GetFOVAngle(),Depth?(PrimaryDepth?TEXT("PrimaryDeviceDepthR32"):TEXT("SceneDepthWorldUnits")):TEXT("Lit"),GFrameCounter);}
            ShotEye=Eye;ShotFov=PC->PlayerCameraManager->GetFOVAngle();RequestFrame=GFrameCounter;PriorBytes=-1;
            if(Depth&&PrimaryDepth){
                if(!Radiance::HanamiDepth::Request({uint32(Station*3+View-3),Eye,Aim.Vector(),ShotFov}))return Abort(TEXT("actual primary depth owner busy"));
            }else FScreenshotRequest::RequestScreenshot(Pending,false,false);
            SetStage(6);return true;
        }
        if(Stage==6){
            if(!Settled()||FVector::Dist(StationPawn,Walker->GetActorLocation())>8.)return true;
            if(CanonicalEye){
                const int32 PriorMasked=CanonicalSelfHidden.Num();
                if(!CanonicalSelfMask()||CanonicalSelfHidden.Num()!=PriorMasked)return Abort(TEXT("canonical own-avatar visibility changed during actual capture"));
            }
            if(!PC->PlayerCameraManager||FVector::Dist(ShotEye,PC->PlayerCameraManager->GetCameraLocation())>.25||
               FMath::Abs(ShotFov-PC->PlayerCameraManager->GetFOVAngle())>.03||FMath::RadiansToDegrees(ShotAim.Quaternion().AngularDistance(PC->PlayerCameraManager->GetCameraRotation().Quaternion()))>.1)return Abort(TEXT("actual mixed walk capture camera changed"));
            const bool RawDepth=PrimaryDepth&&View>=4&&View<7;
            if(RawDepth){
                Radiance::HanamiDepth::FResult D;
                if(!Radiance::HanamiDepth::Poll(uint32(Station*3+View-3),D))return true;
                if(D.Size!=FIntPoint(1280,720)||D.Device.Num()!=1280*720||!D.Frame||
                   FVector::Dist(D.Eye,ShotEye)>.25||FVector::DotProduct(D.Direction,ShotAim.Vector())<.999998||FMath::Abs(D.Fov-ShotFov)>.1||
                   VP->ViewModeIndex!=VMI_Lit||FPaths::FileExists(Pending))return Abort(TEXT("actual main primary depth identity or readback refused"));
                for(float Z:D.Device)if(!FMath::IsFinite(Z)||Z<0.f||Z>1.f)return Abort(TEXT("actual primary device depth invalid"));
                if(!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(reinterpret_cast<const uint8*>(D.Device.GetData()),D.Device.Num()*sizeof(float)),*Pending))return Abort(TEXT("actual raw depth write failed"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PRIMARY_DEPTH station=%d view=%d id=%u render_frame=%llu size=%d,%d eye=%.6f,%.6f,%.6f direction=%.9f,%.9f,%.9f fov=%.6f z=%.12g,%.12g,%.12g,%.12g main=1 lit=1 device_r32=1"),Station,View,D.Id,D.Frame,D.Size.X,D.Size.Y,D.Eye.X,D.Eye.Y,D.Eye.Z,D.Direction.X,D.Direction.Y,D.Direction.Z,D.Fov,D.Z.X,D.Z.Y,D.Z.Z,D.Z.W);
            }
            const int64 Bytes=IFileManager::Get().FileSize(*Pending);
            if(!RawDepth&&(FScreenshotRequest::IsScreenshotRequested()||Bytes<=8192||Bytes!=PriorBytes||GFrameCounter<=RequestFrame)){PriorBytes=Bytes;return true;}
            if(RawDepth&&(Bytes!=1280*720*4||GFrameCounter<=RequestFrame))return Abort(TEXT("actual primary depth file incomplete"));
            if(Pair&&AutoEye){
                if(RawDepth||Pending.EndsWith(TEXT(".r32")))return Abort(TEXT("paired auto must be ordinary Lit"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_EYE_PAIR_AUTO_IMAGE station=%d view=%d epoch=%u request=%llu completion=%llu bytes=%lld"),Station,View,WildwoodStudio::Preview02EyePairState.Epoch,RequestFrame,uint64(GFrameCounter),Bytes);
                WildwoodStudio::SetPreview02EyePairAuto(false,GFrameCounter);SetStage(5,60.);return true;
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_IMAGE station=%d view=%d bytes=%lld completion_frame=%llu"),Station,View,Bytes,GFrameCounter);
            if(++View<(Hanami?8:7)){SetStage(4);return true;}
            RestoreBuffer();RestoreCanonical();Motion->UnlockCapture();
            ++Station;NextStation=Station*28.;
            if(Leg==Route.Points.Num()-1){
                if(Hanami?(Walk<Route.Length*.90||Walk>Route.Length*1.1||Station!=5||Motion->Events()<40):(Walk<200.||Walk>300.||Station<7||Motion->Events()<100))return Abort(TEXT("actual mixed forest walk insufficient"));
                if(Hanami)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_NATIVE_WALK_PASS stations=%d walked_m=%.6f source_route=1 post_commit_relocations=0 geography=rosewater_lake_candidate release=0"),Station,Walk);
                UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_PASS stations=%d walked_m=%.6f legs=%d owner_events=%llu post_commit_relocations=0 depth_visualization_only=%d release=0"),Station,Walk,Leg,Motion->Events(),int32(!PrimaryDepth));Stop();
                if(GroupedWalk==2||GroupedWalk==3){
                    const auto Expected=GroupedWalk==2?WildwoodStudio::HanamiPreview02::GroupPhase::Forest:WildwoodStudio::HanamiPreview02::GroupPhase::Field;
                    if(!WildwoodStudio::HanamiPreview02AdvanceGrouped(Expected,GFrameCounter))return Fail(TEXT("grouped survey phase handoff refused"));
                    if(WildwoodStudio::HanamiPreview02GroupPhase()!=WildwoodStudio::HanamiPreview02::GroupPhase::Done)return true;
                    // Stop() already flushed the measured attribution; this
                    // capture-local bank optical result is a separate HOLD/PASS
                    // and never changes the movement result or camera authority.
                    if(GroupedWalk==3&&WildwoodStudio::HanamiPreview02ArtSurfaceRiparianScope()&&FParse::Param(Args,TEXT("StudioHanamiRiparianNomination"))){
                        const bool BankOptical=Site->StudioGroundTextureReadback(TEXT("HanamiBankOpticalPostMeasure"),true);
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BANK_OPTICAL_GATE crown_over_water=%d woody_branch_review_hold=1 post_performance=1 release=0"),int32(BankOptical));
                    }
                    if(FParse::Param(Args,TEXT("StudioHanamiPreview02OpticalTriage"))){
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_OPTICAL_TRIAGE_PASS mask=%u single_world=1 forest_field=1 new_long_claim=0 new_geo_claim=0 owner_activation=0 release=0"),WildwoodStudio::HanamiPreview02Mask());
                    }else if(FParse::Param(Args,TEXT("StudioHanamiPreview02LandscapeGeoTriage"))){
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LANDSCAPE_GEO_TRIAGE_PASS mask=%u single_world=1 geography_forest_field=1 new_long_claim=0 new_full_group_claim=0 same_camera_claim=0 owner_activation=0 release=0"),WildwoodStudio::HanamiPreview02Mask());
                    }else if(FParse::Param(Args,TEXT("StudioHanamiPreview02GeoTriage"))){
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_GEO_TRIAGE_PASS mask=%u single_world=1 geography_forest_field=1 new_long_claim=0 owner_activation=0 release=0"),WildwoodStudio::HanamiPreview02Mask());
                    }else{
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_GROUP_PASS mask=%u single_world=1 actual_independent_routes=1 owner_activation=0 release=0"),WildwoodStudio::HanamiPreview02Mask());
                    }
                }
                FPlatformMisc::RequestExit(false);return false;}
            SetStage(CanonicalEye?7:2);return true;
        }
        if(Stage==8){ // real short W correction; release before next settled station check.
            if(!CanonicalEye||!Held||Suppressed||CorrectionLeg!=Leg)return Abort(TEXT("canonical endpoint correction authority changed"));
            const double Distance=FVector2D::Distance(M,Route.Points[Leg]),Travel=FVector2D::Distance(M,CorrectionStart);
            if(Distance<=.45||Travel>=.60||Now-CorrectionStarted>=.12){
                Release();MoveLease(true);
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CANONICAL_REACQUIRE_RELEASE station=%d leg=%d pulse=%d actual=%.6f,%.6f distance_m=%.6f travel_m=%.6f pawn_relocated=0"),Station,Leg,CorrectionPulses,M.X,M.Y,Distance,Travel);
                SetStage(2);return true;
            }
            return true;
        }
        if(Stage==7){ // restore actual player view before the next real movement leg, never teleport
            if(!PC->FirstPersonWalk()||!Settled()||FVector::Dist(StationPawn,Walker->GetActorLocation())>8.)return true;
            SetStage(2);return true;
        }
        return Abort(TEXT("unknown mixed walk state"));
}

// Separate actual positive-opportunity survey from ordinary five-station
// lake route. Source-ranked terrain proposals were emitted by the strict
// two-seed screen (seed31, raw SHA256 4015c42e9c76ef1833eefdbe98c065d0e5b7339c378314044ac2dd62350d0b95).
// These are NOT native admissions; actual light/halo/root and player sweep
// are required before a continuous short walk can begin.
static FORCENOINLINE bool StudioCloverPositiveSiteStep(AWayfinderHUD& HUD,AHorizonController* PC,ACharacter* Walker,AIsland* Site,double Now,
    TFunctionRef<bool(const TCHAR*)> Fail,TFunctionRef<void(FKey,bool)> GameKey,TFunctionRef<bool()> Grounded,
    TFunctionRef<bool(const FVector&,const FVector&,double,double&,int32&,FString*)> DryCorridor)
{
    static const FVector2D Proposals[]={{-82,198},{158,58},{-162,202},{-58,202},{190,58},{-102,194},{-142,190}};
    const bool Known=WildwoodStudio::HanamiCloverKnownSiteRequested();
    static int32 Stage=0,Rank=0,SeatTry=0,Relocations=0,Stable=0;static uint64 StableFrame=0,RequestFrame=0;static double Deadline=0.,TotalDeadline=0.,ToggleAt=0.,Planned=0.;
    static bool Suppressed=false,Held=false,InitialFirst=false,Changed=false;static FVector2D Start,Direction,SeatM;static FVector ActualEye;static FRotator ActualAim;static double Fov=0.;static int64 PriorBytes=-1;
    static FVector PreviousCameraEye;static FRotator PreviousCameraAim;static double PreviousCameraFov=0.;static uint64 CameraFrame=0;static int32 CameraStable=0;static FVector2D CapturePixel;

    static AIsland::FStudioCloverTarget Target;static TStrongObjectPtr<UStudioTransectMovementWitness> Motion;
    static WildwoodStudio::FStudioCaptureReadiness Ready;
    const auto Lease=[&](bool b){if(Suppressed!=b){PC->SetIgnoreMoveInput(b);Suppressed=b;}};
    const auto Release=[&](){GameKey(EKeys::W,false);Held=false;Lease(true);};
    const auto Clean=[&](){Release();Lease(false);if(Motion.IsValid()){Motion->End();Motion.Reset();}if(Changed&&PC->ProvinceFirstPerson()!=InitialFirst)PC->ToggleView();};
    const auto Abort=[&](const TCHAR* Reason){Clean();UE_LOG(LogTemp,Error,TEXT("STUDIO_CLOVER_SITE_END code=1 rank=%d reason=%s release=0"),Rank,Reason);return Fail(Reason);};
    const auto Local=[&](){const FVector P=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;return FVector2D(P.X,P.Y);};
    const auto SetStage=[&](int32 S,double Seconds){Stage=S;Deadline=Now+Seconds;Stable=0;StableFrame=0;};
    const auto Settled=[&](){if(StableFrame==GFrameCounter)return false;const bool Seq=StableFrame&&StableFrame+1==GFrameCounter;StableFrame=GFrameCounter;
        if(Walker->GetVelocity().Size2D()>5.||HUD.GetWorld()->GetDeltaSeconds()>.08){Stable=0;return false;}Stable=Seq?Stable+1:1;return Stable>=3;};
    const auto Reject=[&](const TCHAR* Reason){
        if(Motion.IsValid()||Held)return Abort(TEXT("precommit reselection attempted after real walk"));
        if(Known)return Abort(Reason); // targeted retry never searches another site or silently substitutes the source instance.

        UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_SITE_REJECT rank=%d seat=%d reason=%s native=1"),Rank,SeatTry,Reason);
        if(++SeatTry>=3){SeatTry=0;++Rank;}SetStage(0,90.);return true;};
    if(!TotalDeadline){
        if(!Site->StudioCloverSurveySeed()||(Known&&!WildwoodStudio::HanamiCloverKnownSiteScope()))return Abort(TEXT("actual seed31 V7 identity or exact known-site scope refused"));
        if(Known){
            // Actual terminal 1013 prior site evidence (raw SHA256 d1fdbaecc73457d7fcc81312828312bd36c985779235cad52e41eb9462117b02).
            // Only capture completion held; the original physical admission and
            // registered source must be measured again, not synthesized.
            Rank=4;SeatTry=1;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_SITE_KNOWN rank=4 seat=1 prior_native_physical=1 prior_optical_hold=1"));
        }
        InitialFirst=PC->ProvinceFirstPerson();TotalDeadline=Now+(Known?300.:600.);Release();
    }
    if(Now>TotalDeadline)return Abort(TEXT("bounded actual site survey exhausted"));
    if(Deadline&&Now>Deadline){if(Stage==1)return Reject(TEXT("actual halo or ground readiness timed out"));return Abort(TEXT("committed site route timed out"));}
    if(Stage==0){
        if(!Site->StudioCloverSurveySeed()||Rank>=int32(UE_ARRAY_COUNT(Proposals)))return Abort(TEXT("no admitted physical clover opportunity in bounded source-ranked sites"));
        const FVector2D Offset=SeatTry==0?FVector2D::ZeroVector:SeatTry==1?FVector2D(3.5,0):FVector2D(0,3.5);
        SeatM=Proposals[Rank]+Offset;FVector Seat;
        if(!Site->StudioCoverageSeat(SeatM,Walker,Seat))return Reject(TEXT("actual initial capsule seat refused"));
        const FVector P=Site->GetActorTransform().InverseTransformPosition(Seat)*.01;
        if(FVector2D::Distance(FVector2D(P.X,P.Y),SeatM)>.0001)return Reject(TEXT("initial exact nominal seat fallback refused"));
        if(!Walker->TeleportTo(Seat,FRotator::ZeroRotator,false,false))return Reject(TEXT("actual precommit relocation refused"));
        ++Relocations;Walker->GetCharacterMovement()->StopMovementImmediately();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_SITE_SEAT rank=%d seat=%d proposal=%.6f,%.6f local=%.6f,%.6f initial_relocation=%d source_screen_only=1"),Rank,SeatTry,Proposals[Rank].X,Proposals[Rank].Y,SeatM.X,SeatM.Y,Relocations);
        SetStage(1,85.);return true;
    }
    const FVector2D M=Local();
    if(Stage==1){
        if(Grounded()&&PC->GetViewTarget()==Walker&&!PC->ProvinceFirstPerson()&&Now>=ToggleAt){ToggleAt=Now+.5;PC->ToggleView();Changed|=PC->ProvinceFirstPerson()!=InitialFirst;}
        int32 Near=0,Far=0;if(!Grounded()||!PC->FirstPersonWalk()||!Settled()||!Site->StudioCoverageResident(M,Near,Far))return true;
        if(FVector2D::Distance(M,SeatM)>.35)return Reject(TEXT("actual seat drift"));
        if(!Site->StudioCloverSurveyTarget(M,Target))return Reject(TEXT("no locally registered sixteen-plus clover pocket with a short observer approach"));
        if(Known&&(Target.Tile!=FIntPoint(12,3)||Target.Index!=7||Target.Digest!=0xcb83c0f1cc866f88ull||
            FVector::Dist(Target.Heel,FVector(19643.859060,5581.032352,8259.300733))>.05))return Reject(TEXT("actual known registered source target differs"));

        const FVector T=Site->GetActorTransform().InverseTransformPosition(Target.Heel)*.01;const FVector2D Delta=FVector2D(T.X,T.Y)-M;
        Planned=Delta.Size()-1.65;Direction=Delta.GetSafeNormal();Start=M;
        const auto D=Site->GetActorTransform().TransformVectorNoScale(FVector(Direction.X,Direction.Y,0.));const auto* Move=Walker->GetCharacterMovement();double Required=0.;int32 Samples=0;FString Why;
        if(Planned<1.5||Planned>3.9||!Move||Move->GetMaxSpeed()<=0.||!DryCorridor(Walker->GetActorLocation(),D,100.*Planned/Move->GetMaxSpeed(),Required,Samples,&Why))return Reject(TEXT("actual short dry capsule corridor refused"));
        Motion.Reset(NewObject<UStudioTransectMovementWitness>(&HUD));if(!Motion.IsValid()||!Motion->Begin(*Walker))return Abort(TEXT("actual movement owner unavailable"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_SITE_COMMIT rank=%d seat=%d tile=%d,%d index=%d digest=%016llx heel_cm=%.6f,%.6f,%.6f planned_m=%.6f samples=%d required_cm=%.6f precommit_relocations=%d postcommit_relocations=0"),Rank,SeatTry,Target.Tile.X,Target.Tile.Y,Target.Index,Target.Digest,Target.Heel.X,Target.Heel.Y,Target.Heel.Z,Planned,Samples,Required,Relocations);
        PC->SetControlRotation(FRotator(0,D.Rotation().Yaw,0));Lease(false);if(PC->IsMoveInputIgnored())return Abort(TEXT("actual move authority suppressed"));
        GameKey(EKeys::W,true);Held=true;SetStage(2,20.);return true;
    }
    FString Why;if(!Grounded()||!Motion.IsValid()||!Motion->ReadCurrent(Why))return Abort(TEXT("actual grounded continuous movement owner lost"));
    const FVector2D Offset=M-Start;const double Along=FVector2D::DotProduct(Offset,Direction),Cross=FMath::Abs(Offset.X*Direction.Y-Offset.Y*Direction.X);
    if(Cross>.65||Along<-.35||Along>Planned+1.2)return Abort(TEXT("actual walk left dry capsule approach"));
    if(Stage==2){if(!Held||Suppressed)return Abort(TEXT("actual W lease lost"));if(Along>=Planned-.35){Release();SetStage(3,60.);}return true;}
    FVector Heel;if(!Site->StudioCloverSurveyRead(Target,Heel)||FVector::Dist(Heel,Target.Heel)>.05)return Abort(TEXT("actual admitted target identity/root changed"));
    if(Stage==3){
        if(!Settled())return true;int32 Near=0,Far=0;if(!Site->StudioCoverageResident(M,Near,Far))return true;
        const FVector T=Site->GetActorTransform().InverseTransformPosition(Heel)*.01;const double Distance=FVector2D::Distance(M,FVector2D(T.X,T.Y));
        if(!PC->FirstPersonWalk()||!PC->PlayerCameraManager||FMath::Abs(Along-Planned)>.75||Distance<.85||Distance>2.45||Motion->TravelM()<1.15||Motion->Events()<5)return Abort(TEXT("actual short walk endpoint or first-person authority refused"));
        PC->SetControlRotation((Heel+FVector(0,0,2.)-PC->PlayerCameraManager->GetCameraLocation()).Rotation());
        Motion->LockCapture();CameraStable=0;CameraFrame=0;SetStage(4,60.);return true;
    }
    const FString Label=TEXT("HanamiCloverPositiveSite");const FString File=FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Label+TEXT(".png"));
    if(Stage==4){
        if(!Settled()||!PC->FirstPersonWalk()||PC->GetViewTarget()!=Walker||!PC->PlayerCameraManager||!Site->StudioGroundTextureReadback(Label,false)||!Ready.Poll(Label))return true;
        ActualEye=PC->PlayerCameraManager->GetCameraLocation();ActualAim=PC->PlayerCameraManager->GetCameraRotation();Fov=PC->PlayerCameraManager->GetFOVAngle();
        if(CameraFrame==GFrameCounter)return true;
        const bool Same=CameraFrame&&CameraFrame+1==GFrameCounter&&FVector::Dist(PreviousCameraEye,ActualEye)<=.1&&
            FMath::Abs(PreviousCameraFov-Fov)<=.03&&FMath::RadiansToDegrees(PreviousCameraAim.Quaternion().AngularDistance(ActualAim.Quaternion()))<=.1;
        CameraStable=Same?CameraStable+1:1;CameraFrame=GFrameCounter;PreviousCameraEye=ActualEye;PreviousCameraAim=ActualAim;PreviousCameraFov=Fov;
        // Actual first-person camera can settle later than the pawn. Do not
        // request until the real eye/aim/FOV are stable for three frames.
        if(CameraStable<3)return true;
        const auto Contact=Site->SampleEnvironment(ActualEye);FVector2D Pixel,Size;HUD.GetWorld()->GetGameViewport()->GetViewportSize(Size);
        if(!Contact.bValid||Contact.Water.Valid||ActualEye.Z-Contact.FloorZ<115.||ActualEye.Z-Contact.FloorZ>215.||!PC->ProjectWorldLocationToScreen(Heel,Pixel)||Pixel.X<40||Pixel.Y<40||Pixel.X>Size.X-40||Pixel.Y>Size.Y-40||
           FPaths::FileExists(File)||FScreenshotRequest::IsScreenshotRequested())return Abort(TEXT("actual first-person ground sightline or fresh capture refused"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_SITE_FRAME rank=%d walked_m=%.6f events=%llu eye_cm=%.6f,%.6f,%.6f aim=%.6f,%.6f,%.6f fov=%.6f heel_pixel=%.6f,%.6f first_person=1 actual_ground=1 optical_pending=1"),Rank,Motion->TravelM(),Motion->Events(),ActualEye.X,ActualEye.Y,ActualEye.Z,ActualAim.Pitch,ActualAim.Yaw,ActualAim.Roll,Fov,Pixel.X,Pixel.Y);
        CapturePixel=Pixel;RequestFrame=GFrameCounter;PriorBytes=-1;FScreenshotRequest::RequestScreenshot(File,false,false);SetStage(5,60.);return true;
    }
    if(Stage==5){
        // SetStage resets the three-frame settling counter. Its initial
        // false result means "wait", never that the requested camera changed.
        // Independently verify the original camera and true target each tick.
        if(!PC->FirstPersonWalk()||PC->GetViewTarget()!=Walker||!PC->PlayerCameraManager)return Abort(TEXT("actual first-person capture authority changed"));
        const double EyeDrift=FVector::Dist(ActualEye,PC->PlayerCameraManager->GetCameraLocation());
        const double FovDrift=FMath::Abs(Fov-PC->PlayerCameraManager->GetFOVAngle());
        const double AimDrift=FMath::RadiansToDegrees(ActualAim.Quaternion().AngularDistance(PC->PlayerCameraManager->GetCameraRotation().Quaternion()));
        FVector2D Projected;const bool Projection=PC->ProjectWorldLocationToScreen(Heel,Projected);
        const double PixelDrift=Projection?FVector2D::Distance(CapturePixel,Projected):999.;
        const double PawnDrift=Motion->CaptureDriftM();
        if(PawnDrift>.08||EyeDrift>.1||FovDrift>.03||AimDrift>.1||!Projection||PixelDrift>.5){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_CLOVER_SITE_CAPTURE_HOLD frame=%llu pawn_drift_m=%.9f eye_drift_cm=%.9f fov_drift=%.9f aim_drift_deg=%.9f target_pixel_drift=%.9f projection=%d"),uint64(GFrameCounter),PawnDrift,EyeDrift,FovDrift,AimDrift,PixelDrift,int32(Projection));
            return Abort(TEXT("actual first-person capture identity changed"));
        }
        if(!Settled())return true;
        const int64 Bytes=IFileManager::Get().FileSize(*File);

        if(FScreenshotRequest::IsScreenshotRequested()||Bytes<=8192||Bytes!=PriorBytes||GFrameCounter<=RequestFrame){PriorBytes=Bytes;return true;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_SITE_CAPTURE_COMMIT frame=%llu request_frame=%llu stable=%d pawn_drift_m=%.9f eye_drift_cm=%.9f fov_drift=%.9f aim_drift_deg=%.9f target_pixel_drift=%.9f projection=1"),uint64(GFrameCounter),RequestFrame,Stable,PawnDrift,EyeDrift,FovDrift,AimDrift,PixelDrift);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_SITE_END code=0 rank=%d tile=%d,%d index=%d digest=%016llx walked_m=%.6f bytes=%lld frame=%llu postcommit_relocations=0 static_only=1 optical_pending=1 release=0"),Rank,Target.Tile.X,Target.Tile.Y,Target.Index,Target.Digest,Motion->TravelM(),Bytes,uint64(GFrameCounter));
        Motion->UnlockCapture();Clean();FPlatformMisc::RequestExit(false);return false;
    }
    return Abort(TEXT("invalid clover site study state"));
}

// Keep these sizeable diagnostics out of the legacy giant coverage dispatcher.
// Explicit no-inline is a code-size boundary, not warning suppression.
namespace
{
// Instantiate one real non-inlined free dispatcher per distinct diagnostic
// state machine. The closure is invoked immediately, never retained; references
// and static state are the original HUD locals. This bounds MSVC function size
// without disabling optimization or changing any diagnostic state transition.
template<class StageBody>
FORCENOINLINE bool StudioCoverageDispatch(const StageBody& Step)
{
    return Step();
}
struct FGeoFrameWitness{uint64 Frame,Previous;double WallMs,DeltaMs,CaptureAgeMs;uint32 GameActive,GameWait,RenderActive,RenderWait,RHI,Swap,Gpu;bool CapturePending;};
FORCENOINLINE bool StudioCoverageSampleFrame(const TCHAR* Scene,double Now,bool GeoFrameWitnessScope,TArray<double>& Wall,TArray<double>& Gpu,TArray<double>& Game,uint64& PriorFrame,double& PriorWall,int32& Drop,TArray<FGeoFrameWitness>& GeoFrameWitness,uint64& GeoWideRequestFrame,double& GeoWideRequestWall)
{
        // Sample actual engine-frame cadence, not display refresh or timer
        // frequency. Skip nonconsecutive samples instead of inventing time.
        const uint64 Frame=GFrameCounter;
        if(Frame==PriorFrame)return false;
        if(PriorFrame&&Frame==PriorFrame+1&&Now>PriorWall){
            Wall.Add((Now-PriorWall)*1000.);
            Game.Add(FApp::GetDeltaTime()*1000.);
            const uint32 Cycle=GDynamicRHI?RHIGetGPUFrameCycles(0):0;
            if(Cycle)Gpu.Add(FPlatformTime::ToMilliseconds(Cycle));
            if(GeoFrameWitnessScope&&GeoFrameWitness.Num()<180){
                GeoFrameWitness.Add(FGeoFrameWitness{Frame,PriorFrame,(Now-PriorWall)*1000.,FApp::GetDeltaTime()*1000.,GeoWideRequestWall>0.?(Now-GeoWideRequestWall)*1000.:-1.,GGameThreadTime,GGameThreadWaitTime,GRenderThreadTime,GRenderThreadWaitTime,GRHIThreadTime,GSwapBufferTime,Cycle,FScreenshotRequest::IsScreenshotRequested()});
            }
        }else if(PriorFrame)++Drop;
        PriorFrame=Frame;PriorWall=Now;
        if(Wall.Num()<180)return false;
        Wall.Sort();Game.Sort();Gpu.Sort();double Sum=0.,Tail=0.;
        for(double M:Wall)Sum+=M;const int32 Count=Wall.Num(),TailCount=FMath::Max(1,FMath::CeilToInt(Count*.01));
        for(int32 I=Count-TailCount;I<Count;++I)Tail+=Wall[I];
        FTextureMemoryStats Mem;if(GDynamicRHI)RHIGetTextureMemoryStats(Mem);
        const auto Host=FPlatformMemory::GetStats();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_PERF scene=%s frames=%d skipped=%d wall_fps=%.3f one_percent_low_fps=%.3f p95_ms=%.3f p99_ms=%.3f engine_dt_p50_ms=%.3f gpu_cycle_ms_p50=%.3f gpu_samples=%d process_ram_bytes=%llu available_ram_bytes=%llu texture_stream_bytes=%llu texture_nonstream_bytes=%llu dedicated_bytes=%lld graphics_budget_bytes=%lld"),
            Scene,Count,Drop,1000.*Count/Sum,1000.*TailCount/Tail,Wall[Count*95/100],Wall[Count*99/100],Game[Game.Num()/2],Gpu.IsEmpty()?-1.:Gpu[Gpu.Num()/2],Gpu.Num(),
            static_cast<unsigned long long>(Host.UsedPhysical),static_cast<unsigned long long>(Host.AvailablePhysical),
            static_cast<unsigned long long>(Mem.StreamingMemorySize),static_cast<unsigned long long>(Mem.NonStreamingMemorySize),static_cast<long long>(Mem.DedicatedVideoMemory),static_cast<long long>(Mem.TotalGraphicsMemory));
        if(GeoFrameWitnessScope){
            // Same exact wall intervals as the summary above. Latest published
            // engine counters are context only, not a same-frame GPU attribution.
            UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_FRAME_WITNESS scene=%s rows=%d summary_rows=%d screenshot_request_frame=%llu first_frame=%llu last_frame=%llu counters_latest=1 deferred=1"),Scene,GeoFrameWitness.Num(),Count,GeoWideRequestFrame,GeoFrameWitness.IsEmpty()?uint64(0):GeoFrameWitness[0].Frame,Frame);
            GeoFrameWitness.Sort([](const FGeoFrameWitness& A,const FGeoFrameWitness& B){return A.WallMs>B.WallMs;});
            for(int32 Rank=0;Rank<GeoFrameWitness.Num();++Rank){
                const auto& S=GeoFrameWitness[Rank];if(Rank>=2&&S.WallMs<25.)break;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_FRAME_TAIL scene=%s rank=%d frame=%llu previous=%llu wall_ms=%.6f engine_dt_ms=%.6f capture_age_ms=%.6f capture_pending=%d game_latest_ms=%.6f game_wait_latest_ms=%.6f render_latest_ms=%.6f render_wait_latest_ms=%.6f rhi_latest_ms=%.6f swap_latest_ms=%.6f gpu_latest_ms=%.6f"),Scene,Rank,S.Frame,S.Previous,S.WallMs,S.DeltaMs,S.CaptureAgeMs,int32(S.CapturePending),FPlatformTime::ToMilliseconds(S.GameActive),FPlatformTime::ToMilliseconds(S.GameWait),FPlatformTime::ToMilliseconds(S.RenderActive),FPlatformTime::ToMilliseconds(S.RenderWait),FPlatformTime::ToMilliseconds(S.RHI),FPlatformTime::ToMilliseconds(S.Swap),FPlatformTime::ToMilliseconds(S.Gpu));
            }
            GeoFrameWitness.Reset();GeoWideRequestFrame=0;GeoWideRequestWall=0.;
        }
        Wall.Reset();Game.Reset();Gpu.Reset();PriorFrame=0;PriorWall=0.;Drop=0;
    return true;
}
FORCENOINLINE bool StudioCoverageBeginTerrainRaw(APlayerCameraManager& Camera,FVector& TerrainRawEye,FRotator& TerrainRawAim,double& TerrainRawFov,uint64& TerrainRawRequestFrame)
{
            TerrainRawEye=Camera.GetCameraLocation();TerrainRawAim=Camera.GetCameraRotation();TerrainRawFov=Camera.GetFOVAngle();TerrainRawRequestFrame=GFrameCounter;
            if(!Radiance::HanamiTerrainRaw::Request({0x48545201u,TerrainRawEye,TerrainRawAim.Vector(),TerrainRawFov}))return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TERRAIN_RAW_REQUEST scene=Offtrail frame=%llu eye=%.6f,%.6f,%.6f aim=%.9f,%.9f,%.9f fov=%.6f same_wide_request=1 release=0"),TerrainRawRequestFrame,TerrainRawEye.X,TerrainRawEye.Y,TerrainRawEye.Z,TerrainRawAim.Vector().X,TerrainRawAim.Vector().Y,TerrainRawAim.Vector().Z,TerrainRawFov);
    return true;
}
enum class EStudioCoverageRawState{Pending,Failed,Complete};
FORCENOINLINE EStudioCoverageRawState StudioCoveragePollTerrainRaw(APlayerCameraManager& Camera,const FVector& TerrainRawEye,const FRotator& TerrainRawAim,double TerrainRawFov,uint64 TerrainRawRequestFrame,bool& TerrainRawDone,const TCHAR*& Error)
{
        if(FVector::Dist(TerrainRawEye,Camera.GetCameraLocation())>.25||FMath::RadiansToDegrees(TerrainRawAim.Quaternion().AngularDistance(Camera.GetCameraRotation().Quaternion()))>.1||FMath::Abs(TerrainRawFov-Camera.GetFOVAngle())>.03){Radiance::HanamiTerrainRaw::Cancel();Error=TEXT("terrain raw exact wide pose changed");return EStudioCoverageRawState::Failed;}
        Radiance::HanamiTerrainRaw::FResult Result;if(!Radiance::HanamiTerrainRaw::Poll(0x48545201u,Result))return EStudioCoverageRawState::Pending;
        if(Result.Frame<TerrainRawRequestFrame||Result.Size!=FIntPoint(1280,720)||Result.Planes.Num()!=5||!FMath::IsFinite(Result.PreExposure)||Result.PreExposure<=0.f||FVector::Dist(Result.Eye,TerrainRawEye)>.25||FVector::DotProduct(Result.Direction,TerrainRawAim.Vector())<.999998||FMath::Abs(Result.Fov-TerrainRawFov)>.1){Error=TEXT("terrain raw actual primary family mismatch");return EStudioCoverageRawState::Failed;}
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("Screenshots");const TCHAR* PlaneNames[]={TEXT("GBufferA"),TEXT("GBufferB"),TEXT("GBufferC"),TEXT("SceneColor"),TEXT("DeviceDepthR32")};
        for(int32 I=0;I<5;++I){const auto& P=Result.Planes[I];if(P.Name!=FName(PlaneNames[I])||P.BytesPerPixel<=0||P.BytesPerPixel>16||P.Bytes.Num()!=1280*720*P.BytesPerPixel){Error=TEXT("terrain raw actual plane format/bytes refused");return EStudioCoverageRawState::Failed;}
            if(I==4){if(P.BytesPerPixel!=sizeof(float)||P.Format!=int32(PF_R32_FLOAT)){Error=TEXT("terrain raw depth format refused");return EStudioCoverageRawState::Failed;}for(int32 K=0;K<P.Bytes.Num();K+=sizeof(float)){float Z=0;FMemory::Memcpy(&Z,P.Bytes.GetData()+K,sizeof(float));if(!FMath::IsFinite(Z)||Z<0.f||Z>1.f){Error=TEXT("terrain raw depth invalid");return EStudioCoverageRawState::Failed;}}}
            const FString Path=Folder/(FString(TEXT("OfftrailRaw"))+PlaneNames[I]+TEXT(".bin"));if(FPaths::FileExists(Path)||!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(P.Bytes.GetData(),P.Bytes.Num()),*Path)){Error=TEXT("terrain raw fresh plane write failed");return EStudioCoverageRawState::Failed;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TERRAIN_RAW_PLANE name=%s frame=%llu width=1280 height=720 format=%d bytes_per_pixel=%d srgb=%d bytes=%d packed_native=1 decoded=0 release=0"),PlaneNames[I],Result.Frame,P.Format,P.BytesPerPixel,int32(P.SRGB),P.Bytes.Num());}
        // Raw depth uses the render-family jittered clip transform, not the requested camera FOV.
        for(int32 Row=0;Row<4;++Row)for(int32 Col=0;Col<4;++Col)if(!FMath::IsFinite(Result.ClipToWorld.M[Row][Col])){Error=TEXT("terrain raw actual projection nonfinite");return EStudioCoverageRawState::Failed;}
        if(Result.ViewOrigin.ContainsNaN()||!FMath::IsFinite(Result.Jitter.X)||!FMath::IsFinite(Result.Jitter.Y)){Error=TEXT("terrain raw actual view origin or jitter nonfinite");return EStudioCoverageRawState::Failed;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TERRAIN_RAW_PROJECTION frame=%llu rect=0,0,1280,720 view_origin_cm=%.17g,%.17g,%.17g jitter_ndc=%.17g,%.17g pixel_center=0.5 matrix=row_vector_clip_to_world_cm"),Result.Frame,Result.ViewOrigin.X,Result.ViewOrigin.Y,Result.ViewOrigin.Z,Result.Jitter.X,Result.Jitter.Y);
        for(int32 Row=0;Row<4;++Row)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TERRAIN_RAW_PROJECTION_ROW frame=%llu row=%d m=%.17g,%.17g,%.17g,%.17g"),Result.Frame,Row,Result.ClipToWorld.M[Row][0],Result.ClipToWorld.M[Row][1],Result.ClipToWorld.M[Row][2],Result.ClipToWorld.M[Row][3]);
        TerrainRawDone=true;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TERRAIN_RAW_COMPLETE scene=Offtrail request_frame=%llu render_frame=%llu completion_frame=%llu planes=5 pre_exposure=%.9g depth_z=%.12g,%.12g,%.12g,%.12g eye=%.6f,%.6f,%.6f aim=%.9f,%.9f,%.9f fov=%.6f main=1 lit=1 decoded_material_claim=0 release=0"),TerrainRawRequestFrame,Result.Frame,GFrameCounter,Result.PreExposure,Result.Z.X,Result.Z.Y,Result.Z.Z,Result.Z.W,Result.Eye.X,Result.Eye.Y,Result.Eye.Z,Result.Direction.X,Result.Direction.Y,Result.Direction.Z,Result.Fov);
    return EStudioCoverageRawState::Complete;
}
}

// Geography diagnostics use explicit test-only relocations between regions;
// actual ordinary local walking, crouch, ground contact and rendered captures
// are independently witnessed. Never report a continuous walked route.
bool AWayfinderHUD::StudioCoverageStep(float)
{
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    if(!WildwoodStudio::Visiting(GetWorld())||!FApp::IsUnattended()||
       !FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
       !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||
       !(FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-"))||
         (FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&
          FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Review-Preview02-"),ESearchCase::CaseSensitive)&&
          WildwoodStudio::HanamiPreview02RichVisual()&&WildwoodStudio::HanamiPreview02GroupedScope()&&
          ((WildwoodStudio::HanamiPreview02MappedWoodlandScope()&&(FParse::Param(Args,TEXT("StudioHanamiPreview02TerrainRaw"))||(WildwoodStudio::HanamiPreview02WoodlandMapArm()!=0&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-WoodlandMap-"),ESearchCase::CaseSensitive))))||
           (WildwoodStudio::HanamiPreview02PhotometricArm()!=0&&FParse::Param(Args,TEXT("StudioHanamiPreview02OpticalTriage"))&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-RichPhoto-"),ESearchCase::CaseSensitive))))||
         (WildwoodStudio::ReviewedV2Requested()&&WildwoodStudio::ReviewedV2CommandMask()==WildwoodStudio::ReviewedPreview::Bit(WildwoodStudio::ReviewedPreview::Feature::MossColonies)&&
          FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-V2-Coverage-")))))return false;
    if(FParse::Param(Args,TEXT("StudioClovirenLifecycleWitness"))){
        FPaths::NormalizeDirectoryName(Dir);
        if(WildwoodStudio::LocalPreviewRequested()||WildwoodStudio::ReviewedV2Requested()||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Bermuda-VendorGrassDense-Interaction-"))||!FParse::Param(Args,TEXT("StudioVendorGrassTrial"))||!FParse::Param(Args,TEXT("StudioVendorGrassDenseTrial"))||!FParse::Param(Args,TEXT("StudioVendorGrassPlayerInteraction"))||!FParse::Param(Args,TEXT("WildwoodStudioProject"))||!FParse::Param(Args,TEXT("SaveToUserDir"))){UE_LOG(LogTemp,Error,TEXT("STUDIO_CLOVIREN_LIFECYCLE_END code=1 reason=invalid_isolated_scope frames=0 native_optical_qualified=0 release=0"));FPlatformMisc::RequestExitWithStatus(false,1);return false;}
        // Before the normal mandatory-character route: a true unpossessed
        // interval must not be mistaken for a missing game instance.
        static WildwoodStudio::FStudioClovirenLifecycleWitness Witness;static const double LifecycleWait=FPlatformTime::Seconds();
        if(!Session||!Session->PC.IsValid()||!Session->Island()||!Session->Island()->Ready){if(FPlatformTime::Seconds()-LifecycleWait<180.)return true;UE_LOG(LogTemp,Error,TEXT("STUDIO_CLOVIREN_LIFECYCLE_END code=1 reason=actual_studio_owner_timeout frames=0 native_optical_qualified=0 release=0"));FPlatformMisc::RequestExitWithStatus(false,1);return false;}
        return Witness.Step(*Session->Island(),*Session->PC.Get());
    }
    if(FParse::Param(Args,TEXT("StudioTransportSequence"))){
        TArray<int32> ConflictingSlopeModes;bool ConflictingSlopeSequence=false;
        if(!WildwoodStudio::SlopeSequence::Parse(Args,ConflictingSlopeModes,ConflictingSlopeSequence)||ConflictingSlopeSequence){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_COVERAGE FAIL reason=invalid_slope_sequence_transport_conflict"));FPlatformMisc::RequestExitWithStatus(false,1);return false;}
        return StudioLightTransportStep(0.f);
    }
    const bool MappedWaveOnly=WildwoodStudio::MappedWaveNative::Requested();
    const bool GustSeries=FParse::Param(Args,TEXT("StudioWaterGustSeries"));
    const bool WaveCPUStudy=WildwoodStudio::GustFrontWitness::CPUStudyRequested();
    const bool WaveGPUStudy=!MappedWaveOnly&&WildwoodStudio::GustFrontWitness::GPUStudyRequested();
    if(WildwoodStudio::GustFrontWitness::SteadyControlRequested()&&!WaveCPUStudy)return false;
    FString InvalidGpuAction;if(FParse::Value(Args,TEXT("StudioWaveActionGpuTrial="),InvalidGpuAction)||FParse::Value(Args,TEXT("StudioWaveActionGpuSteady="),InvalidGpuAction))return false;
    if(!MappedWaveOnly&&WildwoodStudio::GustFrontWitness::GPUSteadyRequested()&&!WaveGPUStudy)return false;
    if(WaveGPUStudy&&(WaveCPUStudy||!FParse::Param(Args,TEXT("StudioWaveActionPreview"))||!FParse::Param(Args,TEXT("StudioWaveActionLinearSeed"))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-ActionGPU-"),ESearchCase::CaseSensitive)))return false;
    if(FParse::Param(Args,TEXT("StudioWaveActionLinearSeed"))&&(!FParse::Param(Args,TEXT("StudioWaveActionPreview"))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-LinearSeed-"),ESearchCase::CaseSensitive)))return false;
    if(FParse::Param(Args,TEXT("StudioWaveActionPreview"))&&(!GustSeries||!WildwoodStudio::GustFrontWitness::Requested()||!FParse::Param(Args,TEXT("StudioControlledGustDetail"))||!FParse::Param(Args,TEXT("WildwoodStudioWaterPixelFootprintTrial"))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-WaveAction-"),ESearchCase::CaseSensitive)))return false;
    if(WildwoodStudio::GustStreamline::Requested()&&!GustSeries)return false;
    if(!MappedWaveOnly&&WildwoodStudio::GustFrontWitness::Requested()&&(!GustSeries||!WildwoodStudio::GustStreamline::Requested()))return false;
    if(!MappedWaveOnly&&WildwoodStudio::GustFrontWitness::StrongRequested()&&(!GustSeries||!WildwoodStudio::GustFrontWitness::Requested()||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-Strong-"),ESearchCase::CaseSensitive)))return false;
    if(FParse::Param(Args,TEXT("StudioControlledGustDetail"))&&(!GustSeries||!WildwoodStudio::GustFrontWitness::Requested()))return false;
    FString GustSurfaceBuffer;
    const bool GustSurfaceRequested=FParse::Value(Args,TEXT("StudioGustSurfaceBuffer="),GustSurfaceBuffer);
    if((FParse::Param(Args,TEXT("StudioGustSurfaceBuffer"))&&!GustSurfaceRequested)||
       (GustSurfaceRequested&&(!GustSeries||!WildwoodStudio::GustFrontWitness::Requested()||
        !FParse::Param(Args,TEXT("StudioControlledGustDetail"))||
        (GustSurfaceBuffer!=TEXT("Lit")&&GustSurfaceBuffer!=TEXT("WorldNormal")&&GustSurfaceBuffer!=TEXT("Roughness")))))return false;
    if(GustSeries){
        FString WeatherMode;
        if(WildwoodStudio::LocalPreviewRequested()||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-WaterAB-GustSeries-"))||
            !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
            (FParse::Param(Args,TEXT("WildwoodStudioWaterLocalAirSpectrumTrial"))==FParse::Param(Args,TEXT("WildwoodStudioWaterPixelFootprintTrial")))||!FParse::Param(Args,TEXT("StudioWaterLocalAirWitness"))||
            !FParse::Param(Args,TEXT("StudioWaterWeatherWitness"))||!FParse::Value(Args,TEXT("StudioWaterWeather="),WeatherMode)||
            (WeatherMode!=TEXT("breeze")&&WeatherMode!=TEXT("calm"))||
            !FParse::Param(Args,TEXT("StudioLightingReadback"))||!FParse::Param(Args,TEXT("StudioHydraulicWitness"))||
            FParse::Param(Args,TEXT("StudioMaterialMatched"))||FParse::Param(Args,TEXT("StudioSurfaceReadback"))||FParse::Param(Args,TEXT("StudioRockShelfReliefTrial")))
            {UE_LOG(LogTemp,Error,TEXT("STUDIO_COVERAGE FAIL reason=invalid_gust_series_scope"));FPlatformMisc::RequestExitWithStatus(false,1);return false;}
    }
    const bool MatchedMaterial=FParse::Param(Args,TEXT("StudioMaterialMatched"));
    FString ScopedShrubMode;
    if((FParse::Value(Args,TEXT("StudioShrubMotionBuffer="),ScopedShrubMode)||FParse::Param(Args,TEXT("StudioShrubMotionBuffer"))||FParse::Value(Args,TEXT("StudioShrubStemBearing="),ScopedShrubMode)||FParse::Param(Args,TEXT("StudioShrubStemBearing")))&&!FParse::Param(Args,TEXT("StudioShrub03OpticalWitness")))return false;
    FString BermudaAlphaBuffer;const bool BermudaAlphaBufferRequested=FParse::Value(Args,TEXT("StudioBermudaAlphaBuffer="),BermudaAlphaBuffer);
    if((FParse::Param(Args,TEXT("StudioBermudaAlphaBuffer"))&&!BermudaAlphaBufferRequested)||
       (BermudaAlphaBufferRequested&&(!FParse::Param(Args,TEXT("StudioBermudaOpticalWitness"))||
        WildwoodStudio::BermudaAlphaEdge::Selection(Args)==WildwoodStudio::BermudaAlphaEdge::Arm::Ordinary||
        BermudaAlphaBuffer!=TEXT("BaseColor"))))return false;
    const bool GroundMacro=FParse::Param(Args,TEXT("StudioGroundAccentMacro"));
    const bool GroundMotion=FParse::Param(Args,TEXT("StudioGroundAccentMotion"));
    const bool FernMotion=FParse::Param(Args,TEXT("StudioFernTransmissionMotion"));
    FString FernMotionBuffer;
    const bool FernBufferRequested=FParse::Value(Args,TEXT("StudioFernMotionBuffer="),FernMotionBuffer);
    if((FParse::Param(Args,TEXT("StudioFernMotionBuffer"))&&!FernBufferRequested)||
        (FernBufferRequested&&(!FernMotion||(FernMotionBuffer!=TEXT("BaseColor")&&FernMotionBuffer!=TEXT("ShadingModel")))))return false;
    if(FernMotion&&(!GroundMacro||!GroundMotion||!WildwoodStudio::SSSTrial::FernCandidate(WildwoodStudio::SSSTrial::Selection(GetWorld()))))return false;
    const bool GroundTransmission=FParse::Param(Args,TEXT("StudioGroundTransmissionWitness"));
    const bool GroundMaterialPhysics=FParse::Param(Args,TEXT("StudioGroundMaterialPhysicsWitness"));
    if(GroundMaterialPhysics&&!GroundTransmission)return false;
    if(GroundTransmission){
        FString Transport,EVText;float GroundEV=0.f;
        const bool SSSRequested=FParse::Param(Args,TEXT("StudioGroundSSSControl"));
        const auto SSSArm=WildwoodStudio::SSSTrial::Selection(GetWorld());
        const bool ValidProfile=SSSRequested?
            (SSSArm!=WildwoodStudio::SSSTrial::Arm::Invalid&&SSSArm!=WildwoodStudio::SSSTrial::Arm::Ordinary):
            FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-GroundTransmission-"));
        if(!GroundMacro||!GroundMotion||WildwoodStudio::LocalPreviewRequested()||
           !ValidProfile||
           !FParse::Param(Args,TEXT("StudioLightingReadback"))||
           !FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
           !FParse::Value(Args,TEXT("StudioFixedEV="),EVText)||!LexTryParseString(GroundEV,*EVText)||
           !FMath::IsNearlyEqual(GroundEV,-4.614979f,.0001f)){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_COVERAGE FAIL reason=invalid_ground_transmission_fixed_readback"));
            FPlatformMisc::RequestExitWithStatus(false,1);return false;
        }
    }
    if(GroundMotion&&(!GroundMacro||FParse::Param(Args,TEXT("StudioWaterWeatherWitness"))))return false;
    const bool WeightDebug=FParse::Param(Args,TEXT("StudioGroundWeightsA"))||FParse::Param(Args,TEXT("StudioGroundWeightsB"));
    FPaths::NormalizeDirectoryName(Dir);
    TArray<int32> SlopeModes;bool SlopeSequenceRequested=false;
    int32 SequenceStartupMode=-1;FParse::Value(Args,TEXT("StudioSlopeDiagnosticMode="),SequenceStartupMode);
    if(!WildwoodStudio::SlopeSequence::Parse(Args,SlopeModes,SlopeSequenceRequested)||
        (SlopeSequenceRequested&&(!WildwoodStudio::SlopeSequence::Scope(Args,FPaths::GetCleanFilename(Dir),SequenceStartupMode)||!MatchedMaterial))){
        UE_LOG(LogTemp,Error,TEXT("STUDIO_COVERAGE FAIL reason=invalid_slope_sequence_scope"));FPlatformMisc::RequestExitWithStatus(false,1);return false;
    }
    const bool HabitatOptics=FParse::Param(Args,TEXT("StudioDuffHabitatOpticsWitness"));
    if((HabitatOptics||FParse::Param(Args,TEXT("StudioDuffHabitatOpticsTrial")))&&!WildwoodStudio::DuffHabitatOpticsScope(Args))return false;
    const bool SurfaceReadback=FParse::Param(Args,TEXT("StudioSurfaceReadback"));
    FString MaterialBuffer;const bool HasMaterialBuffer=FParse::Value(Args,TEXT("StudioMaterialBuffer="),MaterialBuffer);
    if(SurfaceReadback||HasMaterialBuffer||SlopeSequenceRequested){
        const FString ProfileName=FPaths::GetCleanFilename(Dir);
        int32 SlopeMode=-1;const bool SlopeDiagnostic=FParse::Value(Args,TEXT("StudioSlopeDiagnosticMode="),SlopeMode);
        const bool SlopeScope=ProfileName.StartsWith(TEXT("WayfinderTest-Studio-Coverage-SteepSlope-Diagnostic-"));
        const bool TileableRockScope=ProfileName.StartsWith(TEXT("WayfinderTest-Studio-Coverage-SteepSlope-TileableRock-"));
        const bool TileableRockWitness=FParse::Param(Args,TEXT("StudioTileableRockWitness"));
        const bool TileableRockTrial=FParse::Param(Args,TEXT("StudioTileableRockTrial"));
        const bool WaterSurface=ProfileName.StartsWith(TEXT("WayfinderTest-Studio-Coverage-WaterAB-SurfaceReadback-"));
        const bool LocalV5=FParse::Param(Args,TEXT("WildwoodStudioWaterLocalAirSpectrumTrial"));
        const bool LocalV6=FParse::Param(Args,TEXT("WildwoodStudioWaterPixelFootprintTrial"));
        const bool LocalSpectrum=LocalV5||LocalV6;
        if(LocalV5&&LocalV6)return false;
        const bool LocalAirWitness=FParse::Param(Args,TEXT("StudioWaterLocalAirWitness"));
        const bool FixedWaterWeather=FParse::Param(Args,TEXT("StudioWaterWeatherWitness"));
        FString WaterWeather;
        const bool ExactWaterWeather=FParse::Value(Args,TEXT("StudioWaterWeather="),WaterWeather)&&(WaterWeather==TEXT("breeze")||WaterWeather==TEXT("calm"));
        const bool OtherWaterTrial=FParse::Param(Args,TEXT("WildwoodStudioWaterOpticsTrial"))||FParse::Param(Args,TEXT("WildwoodStudioWaterOpticsV2Trial"))||
            FParse::Param(Args,TEXT("WildwoodStudioWaterOpticsV3Trial"))||FParse::Param(Args,TEXT("WildwoodStudioWaterLocalAirTrial"));
        bool AllowedTarget=false;
        for(const TCHAR* Target:{TEXT("Lit"),TEXT("BaseColor"),TEXT("Roughness"),TEXT("WorldNormal"),TEXT("ShadingModel"),TEXT("SubsurfaceColor")})if(MaterialBuffer==Target)AllowedTarget=true;
        if(WaterSurface){
            // Opaque SingleLayerWater writes a dedicated GBuffer pass. These
            // are actual viewport diagnostics, not guaranteed water pixels;
            // the separate ShadingModel mask must establish water coverage.
            AllowedTarget=MaterialBuffer==TEXT("Lit")||MaterialBuffer==TEXT("WorldNormal")||MaterialBuffer==TEXT("Roughness")||
                MaterialBuffer==TEXT("Specular")||MaterialBuffer==TEXT("ShadingModel")||MaterialBuffer==TEXT("SceneDepth");
            if(!FixedWaterWeather||!ExactWaterWeather||OtherWaterTrial||LocalSpectrum!=LocalAirWitness)AllowedTarget=false;
            FString LeafEndpoint;if(FParse::Param(Args,TEXT("StudioLeafTintWitness"))||FParse::Value(Args,TEXT("StudioLeafTintEndpoint="),LeafEndpoint))AllowedTarget=false;
        }else if(FixedWaterWeather||LocalSpectrum||LocalAirWitness||OtherWaterTrial)AllowedTarget=false;
        if(SlopeDiagnostic||SlopeScope){
            if(!SlopeDiagnostic||!SlopeScope||SlopeMode<0||SlopeMode>12||MaterialBuffer!=TEXT("BaseColor")||WaterSurface||FixedWaterWeather||LocalSpectrum||LocalAirWitness||OtherWaterTrial)AllowedTarget=false;
        }
        if(TileableRockScope||TileableRockWitness||TileableRockTrial){
            if(!TileableRockScope||!TileableRockWitness||SlopeDiagnostic||SlopeSequenceRequested||
                (MaterialBuffer!=TEXT("Lit")&&MaterialBuffer!=TEXT("BaseColor"))||
                !FParse::Param(Args,TEXT("StudioSlopeFaceWitness"))||!FParse::Param(Args,TEXT("StudioSeatWitness")))AllowedTarget=false;
        }
        FString Transport,FixedEV;
        const bool HasTransport=FParse::Value(Args,TEXT("StudioLightTransport="),Transport)&&Transport==TEXT("baseline");
        const bool HasFixedEV=FParse::Value(Args,TEXT("StudioFixedEV="),FixedEV)&&!FixedEV.IsEmpty();
        bool UnrelatedTrial=false;
        for(const TCHAR* Flag:{TEXT("StudioBiomePopulationTrial"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioDirectKeyWitness"),TEXT("StudioHighlightContrastWitness"),TEXT("StudioGroundAccentMacro"),TEXT("StudioTemporal1600"),TEXT("StudioHydraulicWitness"),TEXT("StudioCanopyTransect"),TEXT("StudioSteepSlopeMaterial"),TEXT("StudioSteepSlopeMaterialV2"),TEXT("StudioSteepSlopeMaterialV3"),TEXT("StudioRockShelfReliefTrial"),TEXT("StudioSlopePockets"),TEXT("StudioGroundArtTrial")})UnrelatedTrial|=FParse::Param(Args,Flag);
        if(!SurfaceReadback||!HasMaterialBuffer||!AllowedTarget||!MatchedMaterial||WeightDebug||UnrelatedTrial||WildwoodStudio::LocalPreviewRequested()||
            !HasTransport||!HasFixedEV||!FParse::Param(Args,TEXT("WildwoodStudioGroundTrial"))||!FParse::Param(Args,TEXT("StudioLightingReadback"))||
            !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||!(HabitatOptics||SlopeScope||TileableRockScope||WaterSurface||ProfileName.StartsWith(TEXT("WayfinderTest-Studio-Coverage-SurfaceReadback-")))){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_COVERAGE FAIL reason=invalid_surface_readback_scope"));FPlatformMisc::RequestExitWithStatus(false,1);return false;
        }
    }
    const bool BufferDebug=WeightDebug||(SurfaceReadback&&MaterialBuffer!=TEXT("Lit"));
    const FString ActualBuffer=WeightDebug?FString(TEXT("BaseColor")):SurfaceReadback?MaterialBuffer:FString(TEXT("Lit"));
    if((MatchedMaterial||WeightDebug)&&(!MatchedMaterial||!FParse::Param(Args,TEXT("WildwoodStudioProject"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))))return false;
    const bool Temporal1600=FParse::Param(Args,TEXT("StudioTemporal1600"));
    if(!WildwoodStudio::FStudioTemporalMotionWindow::ValidateVelocityScope())return false;
    if(GroundMacro&&(MatchedMaterial||WeightDebug||Temporal1600||FParse::Param(Args,TEXT("StudioHydraulicWitness"))||
        !FParse::Param(Args,TEXT("WildwoodStudioProject"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||
        !FParse::Param(Args,TEXT("StudioGroundArtTrial"))||!FParse::Param(Args,TEXT("StudioGroundArtVariations"))||
        !FParse::Param(Args,TEXT("StudioGroundAccentPositions"))||!FParse::Param(Args,TEXT("StudioSeatWitness"))||
        !FParse::Param(Args,TEXT("StudioGroundLifeWitness"))||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))))return false;

    FString ShaftPhaseArm;
    const bool ShaftPhaseStudy=FParse::Value(Args,TEXT("StudioShaftPhaseStudy="),ShaftPhaseArm);
    if(ShaftPhaseStudy&&(ShaftPhaseArm!=TEXT("baseline")&&ShaftPhaseArm!=TEXT("phase45")))return false;
    const bool DirectKeyStudy=FParse::Param(Args,TEXT("StudioDirectKeyWitness"))||ShaftPhaseStudy;
    if(DirectKeyStudy&&(!MatchedMaterial||WeightDebug||GroundMacro||Temporal1600||FParse::Param(Args,TEXT("StudioHydraulicWitness"))||
        FParse::Param(Args,TEXT("StudioTransportSequence"))||FParse::Param(Args,TEXT("StudioHighlightContrastWitness"))))return false;
    static FRotator DirectShaftAim=FRotator::ZeroRotator;
    static FString HabitatPending,HabitatPendingLabel;static int64 HabitatPendingBytes=-1;static uint64 HabitatPendingFrame=0;static int32 HabitatCompleted=0;
    if(Temporal1600&&(!MatchedMaterial||WeightDebug||FParse::Param(Args,TEXT("StudioHydraulicWitness"))||!FParse::Param(Args,TEXT("StudioLightingReadback"))||!FParse::Param(Args,TEXT("WildwoodStudioProject"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))))return false;
    static WildwoodStudio::FStudioTemporalMotionWindow MotionWindow;
    static FVector MotionSeat=FVector::ZeroVector;
    static WildwoodStudio::FStudioCaptureReadiness CaptureReady;static bool WideDiagnosticsDone=false,ResidentReseated=false;static int32 MatchedNeighborStage=0;static double MatchedLowHalf=0.;static FVector2D MatchedNeighborM;static int32 Region=0;static AIsland::FStudioCoveragePoint Anchor,FirstAnchor;
    static TArray<FVector2D> Chosen;static TArray<double> Wall,Gpu,Game;
    static uint64 PriorFrame=0,ResidentFrame=0;static double PriorWall=0.,StageDeadline=0.;
    // Only disposable typed geography: retain the exact existing cadence samples,
    // but defer per-frame attribution output until sampling is finished.
    static TArray<FGeoFrameWitness> GeoFrameWitness;
    static uint64 GeoWideRequestFrame=0;static double GeoWideRequestWall=0.;
    static FVector TerrainRawEye=FVector::ZeroVector;static FRotator TerrainRawAim=FRotator::ZeroRotator;static double TerrainRawFov=0.;
    static uint64 TerrainRawRequestFrame=0;static bool TerrainRawDone=false;
    static TWeakObjectPtr<UMaterialInstanceDynamic> TerrainRoleMID;static uint64 TerrainRoleSetFrame=0,TerrainRoleRequestFrame=0;
    FString TerrainRoleUnused;const bool TerrainRoleScope=FParse::Param(Args,TEXT("StudioHanamiPreview02TerrainRaw"))&&FParse::Value(Args,TEXT("StudioHanamiPreview02AntiRepeat3m="),TerrainRoleUnused);
    const bool TerrainRawScope=WildwoodStudio::HanamiPreview02RichVisual()&&FParse::Param(Args,TEXT("StudioHanamiPreview02TerrainRaw"));
    const bool AstraShadowScope=WildwoodStudio::HanamiPreview02ArtCarpetBankApronScope()&&FParse::Param(Args,TEXT("StudioAstraShadowWitness"))&&FPaths::GetCleanFilename(Dir).EndsWith(TEXT("-AstraShadow-r01"),ESearchCase::CaseSensitive);
    static StudioShadowWitness::FState AstraShadowState;
    const bool GeoFrameWitnessScope=WildwoodStudio::HanamiPreview02GroupedScope();
    static FVector LocalWalkStart=FVector::ZeroVector,GroundWalkStart=FVector::ZeroVector,WindCamera=FVector::ZeroVector;
    static FKey SideKey=EKeys::D;
    static FRotator WindRotation=FRotator::ZeroRotator;
    static int32 Drop=0;
    const TCHAR* Names[]={TEXT("Forest"),TEXT("Bank"),TEXT("Raised"),TEXT("Slope"),TEXT("Offtrail"),TEXT("ForestReturn")};
    const double Now=FPlatformTime::Seconds();
    const bool Hydraulic=FParse::Param(Args,TEXT("StudioHydraulicWitness"));
    const bool HydraulicClose=Hydraulic&&FParse::Param(Args,TEXT("StudioHydraulicCloseWitness"));
    static AIsland::FStudioHydraulicOutlet Outlet;
    static bool PondCrouchRequested=false;static double PondGateLogAt=0.,PondActualCrouchAt=0.;
    static FVector2D ShrubPopAnchor;static FVector ShrubPopTargetSeat,ShrubPopRoot,ShrubPopEye,ShrubPopPawn;static FRotator ShrubPopAim;static TArray<FVector> ShrubPopTriedSeats;static TArray<TWeakObjectPtr<UTexture2D>> ShrubPopTextures;static uint64 ShrubPopId=0,ShrubPopRequestFrame=0;
    static int32 ShrubPopReturnFov=0;static bool ShrubPopAimSet=false;static int64 ShrubPopShotBytes=-1;static double ShrubPopCrouchAt=0.,ShrubPopCrouchInputAt=0.;
    const bool ShrubPopulationWitness=FParse::Param(Args,TEXT("StudioShrubPopulationTrial"));
    const TCHAR* SceneName=Region<int32(UE_ARRAY_COUNT(Names))?Names[Region]:ReviewIndex<6?TEXT("Shore"):TEXT("PondOutlet");
    const auto Fail=[&](const TCHAR* Why){
        if(TerrainRawScope||AstraShadowScope)Radiance::HanamiTerrainRaw::Cancel();
        if(auto* RoleMID=TerrainRoleMID.Get())RoleMID->SetScalarParameterValue(TEXT("StudioWeightDebug"),0.f);
        UE_LOG(LogTemp,Error,TEXT("STUDIO_COVERAGE FAIL region=%d step=%d reason=%s"),Region,ReviewIndex,Why);
        FPlatformMisc::RequestExitWithStatus(false,1);return false;
    };
    if(Region>=int32(UE_ARRAY_COUNT(Names))&&!Hydraulic){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6"));
        FPlatformMisc::RequestExit(false);return false;
    }
    if(GetWorld()->HasBegunPlay()&&Session)
        if(const auto* Refused=Session->Island();Refused&&Refused->StudioWorld&&!Refused->Ready)return Fail(TEXT("actual Studio admission refused"));
    if(!Session||!Session->IsReady()||!Session->PC.IsValid())return Now<ReviewAt+180.?true:Fail(TEXT("real player unavailable"));
    auto* PC=Session->PC.Get();auto* Walker=PC->GetCharacter();auto* Site=Session->Island();
    const auto AstraShadow=[&](uint32 Id,const TCHAR* Scene){auto* Camera=PC->PlayerCameraManager.Get();return Camera?StudioShadowWitness::Capture(AstraShadowState,*Camera,*GetWorld(),Id,Scene):StudioShadowWitness::EState::Failed;};
    if(!Walker||!Site||!Site->StudioWorld||PC->LocalWalkState().bWaymarks||Menu)return Fail(TEXT("incorrect private studio owner"));
    // The actual isolated Development game viewport owns diagnostic display.
    // No user settings, lighting controls or normal routes are modified.
    static bool WeightViewportConfigured=false;
    if(BufferDebug&&!WeightViewportConfigured){
        auto* VP=GetWorld()->GetGameViewport();auto* Target=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
        if(!VP||!Target)return Fail(TEXT("actual material debug viewport unavailable"));
        Target->Set(*ActualBuffer,ECVF_SetByCode);VP->SetViewMode(VMI_VisualizeBuffer);WeightViewportConfigured=true;
        return true; // Wait for actual game viewport Draw to resolve the selected buffer.
    }
    if(Now<ReviewAt||FScreenshotRequest::IsScreenshotRequested())return true;
    if(HabitatOptics&&!HabitatPending.IsEmpty()){
        if(StageDeadline>0.&&Now>StageDeadline)return Fail(TEXT("bounded habitat screenshot completion deadline"));
        const int64 ActualHabitatBytes=IFileManager::Get().FileSize(*HabitatPending);
        if(ActualHabitatBytes<=8192||ActualHabitatBytes!=HabitatPendingBytes){HabitatPendingBytes=ActualHabitatBytes;return true;}
        ++HabitatCompleted;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_HABITAT_FRAME_COMPLETE label=%s request_frame=%llu complete_frame=%llu bytes=%lld"),*HabitatPendingLabel,HabitatPendingFrame,uint64(GFrameCounter),ActualHabitatBytes);
        HabitatPending.Empty();HabitatPendingLabel.Empty();HabitatPendingBytes=-1;
    }
    if(StageDeadline>0.&&Now>StageDeadline){
        const FVector Local=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;
        int32 Near=0,Canopy=0;Site->StudioCoverageResident(FVector2D(Local.X,Local.Y),Near,Canopy,true);
        UE_LOG(LogTemp,Warning,TEXT("STUDIO_COVERAGE_TIMEOUT scene=%s nominal_m=%.3f,%.3f actual_seat_m=%.3f,%.3f near=%d canopy=%d"),SceneName,Anchor.LocalM.X,Anchor.LocalM.Y,Local.X,Local.Y,Near,Canopy);
        return Fail(TEXT("bounded scene admission/frame deadline"));
    }
    const auto Next=[&](double Wait=.5,double Limit=150.){++ReviewIndex;ReviewAt=Now+Wait;StageDeadline=Now+Limit;};
    const auto GameKey=[&](FKey K,bool Down){PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(K),Down?IE_Pressed:IE_Released,Down?1.f:0.f));};
    const auto Tap=[&](FKey K){GameKey(K,true);GameKey(K,false);};
    const auto IsCaptureReady=[&](const TCHAR* Suffix){return CaptureReady.Poll(FString(SceneName)+Suffix);};
    const auto ReadSurfaceSlots=[&](const TCHAR* Suffix){
        // Distinct actual MegaPlant health/season collection, not the separate
        // MSPresets Alder wind MPC. Do not write season, weather or tint.
        constexpr TCHAR SeasonPath[]=TEXT("/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MaterialFunctions/MPC_GlobalFoliageActor.MPC_GlobalFoliageActor");
        auto* SeasonCollection=LoadObject<UMaterialParameterCollection>(nullptr,SeasonPath);
        auto* SeasonLive=SeasonCollection?GetWorld()->GetParameterCollectionInstance(SeasonCollection):nullptr;
        if(!SeasonCollection||SeasonCollection->GetPathName()!=SeasonPath||!SeasonLive)return false;
        bool FoundHealth=false,FoundSeason=false;float LiveHealth=0.f,LiveSeason=0.f;
        const float DefaultHealth=SeasonCollection->GetScalarParameterDefaultValue(FName(TEXT("Health")),FoundHealth);
        const float DefaultSeason=SeasonCollection->GetScalarParameterDefaultValue(FName(TEXT("Season Strength")),FoundSeason);
        if(!FoundHealth||!FoundSeason||!SeasonLive->GetScalarParameterValue(FName(TEXT("Health")),LiveHealth)||!SeasonLive->GetScalarParameterValue(FName(TEXT("Season Strength")),LiveSeason)||
            !FMath::IsFinite(DefaultHealth)||!FMath::IsFinite(DefaultSeason)||!FMath::IsFinite(LiveHealth)||!FMath::IsFinite(LiveSeason))return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SURFACE_SEASON scene=%s shot=%s collection=%s default_health=%.8f default_season=%.8f live_health=%.8f live_season=%.8f read_only=1"),SceneName,Suffix,*SeasonCollection->GetPathName(),DefaultHealth,DefaultSeason,LiveHealth,LiveSeason);
        TInlineComponentArray<UInstancedSkinnedMeshComponent*> Batches(Site);
        TSet<FString> Observed;int32 Registered=0;
        for(auto* Batch:Batches){
            if(!IsValid(Batch)||!Batch->IsRegistered()||!Batch->ComponentHasTag(TEXT("StudioNativeTree")))continue;
            auto* Skin=Cast<USkeletalMesh>(Batch->GetSkinnedAsset());
            if(!Skin||Skin->IsCompiling()||Skin->GetMaterials().IsEmpty()||Batch->GetInstanceCount()<=0)continue;
            ++Registered;
            for(int32 SlotIndex=0;SlotIndex<Skin->GetMaterials().Num();++SlotIndex){
                const UMaterialInterface* SourceMaterial=Skin->GetMaterials()[SlotIndex].MaterialInterface;
                const auto* EffectiveMaterial=Batch->GetMaterial(SlotIndex);
                const auto* Master=EffectiveMaterial?EffectiveMaterial->GetMaterial():nullptr;
                if(!SourceMaterial||!EffectiveMaterial||!Master)return false;
                const FString Key=FString::Printf(TEXT("%s:%d:%s"),*Skin->GetPathName(),SlotIndex,*EffectiveMaterial->GetPathName());
                if(Observed.Contains(Key))continue;Observed.Add(Key);
                const auto Models=EffectiveMaterial->GetShadingModels();
                const auto TintChoice=WildwoodStudio::LeafTint::Selection();
                if(TintChoice!=WildwoodStudio::LeafTint::EEndpoint::Absent){
                    if(TintChoice==WildwoodStudio::LeafTint::EEndpoint::Invalid)return false;
                    const int32 SpeciesId=WildwoodStudio::LeafTint::Species(SourceMaterial->GetPathName());
                    if(SpeciesId){
                        FLinearColor SourceTint,EffectiveTint;const bool bNeutral=WildwoodStudio::LeafTint::Neutral(TintChoice,SpeciesId);
                        const auto* MID=Cast<UMaterialInstanceDynamic>(EffectiveMaterial);
                        if(!SourceMaterial->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColor Tint")),SourceTint)||!EffectiveMaterial->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColor Tint")),EffectiveTint)||
                            !SourceTint.Equals(WildwoodStudio::LeafTint::Authored(SpeciesId),.00001f)||!EffectiveTint.Equals(WildwoodStudio::LeafTint::EndpointTint(SourceTint,bNeutral),.00001f)||
                            SourceMaterial->GetNaniteOverride()!=nullptr||EffectiveMaterial->GetNaniteOverride()!=nullptr||
                            (bNeutral?(!MID||MID->Parent!=SourceMaterial):EffectiveMaterial!=SourceMaterial))return false;
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_SURFACE_LEAF_TINT scene=%s shot=%s source=%s slot=%d species=%d neutral=%d authored=%.8f,%.8f,%.8f,%.8f actual=%.8f,%.8f,%.8f,%.8f shared_mid=%u parent_exact=1"),SceneName,Suffix,*Skin->GetPathName(),SlotIndex,SpeciesId,int32(bNeutral),SourceTint.R,SourceTint.G,SourceTint.B,SourceTint.A,EffectiveTint.R,EffectiveTint.G,EffectiveTint.B,EffectiveTint.A,MID?MID->GetUniqueID():0u);
                    }else if(EffectiveMaterial!=SourceMaterial)return false;
                }
                UE_LOG(LogTemp,Display,TEXT("STUDIO_SURFACE_SLOT scene=%s shot=%s source=%s slot=%d source_material=%s effective=%s master=%s same_source=%d blend=%d two_sided=%d default_lit=%d foliage=%d"),
                    SceneName,Suffix,*Skin->GetPathName(),SlotIndex,*SourceMaterial->GetPathName(),*EffectiveMaterial->GetPathName(),*Master->GetPathName(),int32(SourceMaterial==EffectiveMaterial),int32(EffectiveMaterial->GetBlendMode()),int32(EffectiveMaterial->IsTwoSided()),int32(Models.HasShadingModel(MSM_DefaultLit)),int32(Models.HasShadingModel(MSM_TwoSidedFoliage)));
            }
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SURFACE_SLOT_SUMMARY scene=%s shot=%s actual_registered=%d unique_bindings=%d"),SceneName,Suffix,Registered,Observed.Num());
        // Registered material fields are capabilities, not per-pixel proof;
        // actual GBuffer ShadingModel/SSS views independently witness pixels.
        return Registered>0&&Observed.Num()>0;
    };
    const auto Shot=[&](const TCHAR* Suffix){
        if(MatchedMaterial){
            auto* VP=GetWorld()->GetGameViewport();const auto* Flags=VP?VP->GetEngineShowFlags():nullptr;
            if(!VP||!Flags||!PC->PlayerCameraManager||(BufferDebug&&(!Flags->VisualizeBuffer||VP->GetCurrentBufferVisualizationMode()!=FName(*ActualBuffer)))||(!BufferDebug&&Flags->VisualizeBuffer)){
                Fail(TEXT("actual matched material viewport failed"));return;}
            if(HabitatOptics){
                if(!Site->StudioGroundTextureReadback(FString(TEXT("Habitat"))+Names[Region]+Suffix,true)){Fail(TEXT("actual habitat optics material and film owner refused"));return;}
                auto* HabitatTerrain=Site->FindComponentByClass<UGenesisTerrain>();
                if(!HabitatTerrain||!VP->Viewport){Fail(TEXT("actual habitat terrain viewport missing"));return;}
                const auto HabitatViewport=VP->Viewport->GetSizeXY();int32 HabitatCandidates=0;
                FCollisionQueryParams HabitatQuery(SCENE_QUERY_STAT(StudioHabitatOptics),true);
                for(int32 GridY=0;GridY<10;++GridY)for(int32 GridX=0;GridX<16;++GridX){
                    const float PX=float((GridX+.5)*HabitatViewport.X/16.),PY=float((GridY+.5)*HabitatViewport.Y/10.);
                    FVector Ray,DirRay;FHitResult Hit;
                    if(!PC->DeprojectScreenPositionToWorld(PX,PY,Ray,DirRay)||!GetWorld()->LineTraceSingleByChannel(Hit,Ray,Ray+DirRay*5000.,ECC_Visibility,HabitatQuery)||Hit.GetComponent()!=HabitatTerrain)continue;
                    ++HabitatCandidates;
                    const FVector LocalHit=Site->GetActorTransform().InverseTransformPosition(Hit.ImpactPoint);
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_HABITAT_TERRAIN_CANDIDATE scene=%s shot=%s frame=%llu grid=%d,%d pixel=%.3f,%.3f local_cm=%.4f,%.4f,%.4f collision_normal=%.6f,%.6f,%.6f raster_occupancy_verified=0"),Names[Region],Suffix,GFrameCounter,GridX,GridY,PX,PY,LocalHit.X,LocalHit.Y,LocalHit.Z,Hit.ImpactNormal.X,Hit.ImpactNormal.Y,Hit.ImpactNormal.Z);
                }
                UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_HABITAT_TERRAIN_CANDIDATES scene=%s shot=%s frame=%llu count=%d viewport=%d,%d raster_occupancy_verified=0"),Names[Region],Suffix,GFrameCounter,HabitatCandidates,HabitatViewport.X,HabitatViewport.Y);
            }
            if(SurfaceReadback&&!ReadSurfaceSlots(Suffix)){Fail(TEXT("actual surface material slots unavailable"));return;}
            const FVector Eye=PC->PlayerCameraManager->GetCameraLocation();const FRotator Aim=PC->PlayerCameraManager->GetCameraRotation();
            const FVector Local=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation());
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MATERIAL_SHOT scene=%s shot=%s frame=%llu visual=%d buffer=%s eye=%.4f,%.4f,%.4f rotation=%.5f,%.5f,%.5f fov=%.4f pawn_local_cm=%.4f,%.4f,%.4f"),Names[Region],Suffix,GFrameCounter,int32(Flags->VisualizeBuffer),*ActualBuffer,Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,PC->PlayerCameraManager->GetFOVAngle(),Local.X,Local.Y,Local.Z);
        }
        const FString CapturePath=FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("StudioCoverage"))+Names[Region]+Suffix+(SurfaceReadback?FString(TEXT("-Readback-"))+ActualBuffer:FString())+TEXT(".png"));
        if(HabitatOptics){
            if(!HabitatPending.IsEmpty()||IFileManager::Get().FileExists(*CapturePath)){Fail(TEXT("habitat optics screenshot destination not fresh"));return;}
            HabitatPending=CapturePath;HabitatPendingLabel=FString(Names[Region])+Suffix;HabitatPendingFrame=GFrameCounter;HabitatPendingBytes=-1;
        }
        FScreenshotRequest::RequestScreenshot(CapturePath,!BufferDebug&&!SurfaceReadback,false);
        if(GeoFrameWitnessScope&&FCString::Strcmp(Suffix,TEXT("Wide"))==0){
            GeoWideRequestFrame=GFrameCounter;GeoWideRequestWall=FPlatformTime::Seconds();
            GeoFrameWitness.Reset(180);
        }
    };
    const auto Grounded=[&](){const auto Read=Site->SampleEnvironment(Walker->GetActorLocation());return Walker->GetCharacterMovement()->IsMovingOnGround()&&Read.bValid&&!Read.Water.Valid;};
    if(WildwoodStudio::PveGapSurveyRequested())
    {
        return StudioCoverageDispatch([&]() -> bool { // PveGap
        if(!WildwoodStudio::PveGapSurveyCommandScope())return Fail(TEXT("invalid isolated PVE gap survey scope"));
        static int32 SurveyStation=0;static bool SurveySeated=false;static double SurveyDeadline=0.;static FVector2D SurveyAnchor;static TArray<FVector2D> SurveyAvoid;
        if(SurveyStation>=4){UE_LOG(LogTemp,Display,TEXT("STUDIO_PVE_GAP_SURVEY PASS stations=4 checked=100 terrain_mutation=0 placement=0 collision_qualified=0 release=0"));FPlatformMisc::RequestExit(false);return false;}
        if(!SurveySeated){AIsland::FStudioCoveragePoint Point;const int32 Kinds[4]={0,2,4,4};FVector Seat;
            if(!Site->StudioCoverageProbe(Kinds[SurveyStation],SurveyAvoid,Point)||!Site->StudioCoverageSeat(Point.LocalM,Walker,Seat)||!Walker->TeleportTo(Seat,FRotator::ZeroRotator,false,false))return Fail(TEXT("PVE survey actual region seat unavailable"));
            Walker->GetCharacterMovement()->StopMovementImmediately();const FVector Local=Site->GetActorTransform().InverseTransformPosition(Seat)*.01;SurveyAnchor=FVector2D(Local.X,Local.Y);SurveyAvoid.Add(Point.LocalM);SurveySeated=true;SurveyDeadline=Now+60.;ReviewAt=Now+1.;return true;}
        int32 Near=0,Canopy=0;if(!Grounded()||!Site->StudioCoverageResident(SurveyAnchor,Near,Canopy)){if(Now>SurveyDeadline)return Fail(TEXT("PVE gap survey actual region residency deadline"));ReviewAt=Now+.5;return true;}
        AIsland::FStudioCoveragePoint SurveyPoint;SurveyPoint.LocalM=SurveyAnchor;
        if(!Site->StudioCoverageArtWitness(SurveyPoint,*FString::Printf(TEXT("PveGapStation%d"),SurveyStation)))return Fail(TEXT("actual bounded gap survey failed"));
        ++SurveyStation;SurveySeated=false;ReviewAt=Now+.25;return true;
    
        });
    }
    if(FParse::Param(Args,TEXT("StudioShrub03OpticalWitness")))
    {
        return StudioCoverageDispatch([&]() -> bool { // ShrubOptics
        // One real native variant per isolated process. Four separately pinned
        // executions, twelve committed images each; no ecological role or save.
        static int32 Variant=INDEX_NONE,Stage=0,Arm=0,Sample=0,Attempt=0,Committed=0,BearingAttempt=0;
        static double Deadline=0.,SeatDeadline=0.,SeatGateLogAt=0.,StanceAt=0.,CrouchInputAt=0.;static FVector2D AnchorM,TargetM,SeatM,ReturnWind;
        static TArray<FVector2D> AvoidShrubAnchors,TriedBearingSeats;
        static FVector Root,Pawn,Eye;static FRotator Aim;static int32 ReturnFov=0;
        static bool Owned=false,BufferPrepared=false;static FString PriorBuffer;
        FString ShrubBuffer,StemBearing;const bool BufferRequested=FParse::Value(Args,TEXT("StudioShrubMotionBuffer="),ShrubBuffer),OppositeBearing=FParse::Value(Args,TEXT("StudioShrubStemBearing="),StemBearing);
        const auto BufferHeld=[&](){auto* V=GetWorld()->GetGameViewport();if(!V||!V->GetEngineShowFlags())return false;return V->GetEngineShowFlags()->VisualizeBuffer==BufferRequested&&(!BufferRequested||V->GetCurrentBufferVisualizationMode()==FName(*ShrubBuffer));};
        const auto RestoreBuffer=[&](){if(!BufferPrepared)return;
            if(auto* V=GetWorld()->GetGameViewport())V->SetViewMode(VMI_Lit);
            if(auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget")))C->Set(*PriorBuffer,ECVF_SetByCode);
            BufferPrepared=false;
        };static TWeakObjectPtr<UStaticMeshComponent> Specimen;
        static TArray<TWeakObjectPtr<UTexture2D>> Textures;static TArray<double> Light;
        static FString Pending;static uint64 SRequestFrame=0;static int64 SPendingBytes=-1;
        const TCHAR* ShrubPhaseNames[]={TEXT("CalmA"),TEXT("BreezeA"),TEXT("CalmB"),TEXT("BreezeB")};
        const auto Restore=[&](){
            RestoreBuffer();Shrub::ReleaseShrub(Specimen);
            for(auto& W:Textures)if(auto* T=W.Get())T->SetForceMipLevelsToBeResident(0.f);Textures.Reset();
            if(Owned){Site->ApplyLocalWindEdit([&]{Site->WindVelocity=ReturnWind;});if(Session->Preferences.IsValid())Session->Preferences->Options.FieldOfView=ReturnFov;Owned=false;}
        };
        const auto SFail=[&](const TCHAR* Why){Restore();UE_LOG(LogTemp,Error,TEXT("STUDIO_SHRUB_OPTICAL_FAIL variant=%d stage=%d arm=%d sample=%d reason=%s"),Variant,Stage,Arm,Sample,Why);return Fail(Why);};
        FString ScopedDir;
        if(!Shrub::Scope(*Site,ScopedDir)||!Session->Preferences.IsValid())return SFail(TEXT("private rooted shrub scope unavailable"));
        if(!Deadline){
            if(!FParse::Value(Args,TEXT("StudioShrubVariant="),Variant)||!Shrub::Source(Variant)||!Shrub::VerifyPrivateAssets(*Site))return SFail(TEXT("reviewed exact four asset graph pins missing"));
            Deadline=Now+240.;ReturnWind=Site->WindVelocity;ReturnFov=Session->Preferences->Options.FieldOfView;Owned=true;Session->Preferences->Options.FieldOfView=65;
        }
        if(Now>Deadline)return SFail(TEXT("bounded native shrub seat/capture timeout"));
        const auto* Src=Shrub::Source(Variant);if(!Src)return SFail(TEXT("exact variant unavailable"));
        const FTransform Frame=Site->GetActorTransform();
        const auto ActualWalkerM=[&](){const FVector Local=Frame.InverseTransformPosition(Walker->GetActorLocation())*.01;return FVector2D(Local.X,Local.Y);};
        const auto RejectBearing=[&](const TCHAR* Why){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_BEARING_REJECT variant=%d root_m=%.6f,%.6f bearing=%d seat_m=%.6f,%.6f reason=%s"),Variant,TargetM.X,TargetM.Y,BearingAttempt,SeatM.X,SeatM.Y,Why);
            Shrub::ReleaseShrub(Specimen);Stage=7;ReviewAt=Now+.3;return true;
        };
        const auto Provider=[&](FVector2D& Actual,FLinearColor& Color){
            Actual=Site->WindAt(GetWorld()->GetTimeSeconds());
            auto* Collection=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));
            auto* Live=Collection?GetWorld()->GetParameterCollectionInstance(Collection):nullptr;
            return Live&&Live->GetVectorParameterValue(FName(TEXT("WindVelocity")),Color)&&FVector2D::Distance(FVector2D(Color.R,Color.G),Actual)<=.03;
        };
        const auto TextureReady=[&](){if(Textures.Num()!=4)return false;for(const auto& W:Textures){const auto* T=W.Get();if(!T||!T->GetResource()||T->IsDefaultTexture()||T->GetNumMips()<=0||T->GetNumResidentMips()!=T->GetNumMips())return false;}return true;};
        const auto Fixed=[&](FVector2D& Actual,FLinearColor& Color){
            const auto* Camera=PC->PlayerCameraManager.Get();auto* Mesh=Specimen.Get();
            if(!BufferHeld()||!Mesh||!Shrub::ReadSpecimen(*Mesh,Variant,Root)||!Grounded()||!Walker->bIsCrouched||!Walker->GetCharacterMovement()->IsCrouching()||!ExplorerCrouch::Lowered(Walker)||!PC->FirstPersonWalk()||!Camera||
                FVector::Dist(Pawn,Walker->GetActorLocation())>.25||FVector::Dist(Eye,Camera->GetCameraLocation())>.25||
                FMath::RadiansToDegrees(Aim.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion()))>.025||FMath::Abs(Camera->GetFOVAngle()-65.)>.05||!TextureReady()||!Provider(Actual,Color)||
                FVector2D::Distance(Actual,(Arm%2)?FVector2D(4.,0.):FVector2D::ZeroVector)>.03)return false;
            TArray<double> Current;if(!Site->StudioMacroLighting(Current)||Current.Num()!=11)return false;const auto& Lens=Camera->GetCameraCacheView().PostProcessSettings;Current.Add(Lens.AutoExposureBias);Current.Add(Lens.bOverride_AutoExposureBias?1.:0.);
            FVector RootReadback;if(!Site->StudioShrubRootSeat(TargetM,Variant,Walker,RootReadback)||FVector::Dist(Root,RootReadback)>.01)return false;
            if(Light.IsEmpty())Light=Current;
            const double Limits[]={.02,.02,.02,.002,.1,.002,.00001,.1,.0001,.0001,.0001,.001,0.};
            if(Current.Num()!=13||Light.Num()!=13)return false;
            for(int32 I=0;I<13;++I){const double Limit=(I==3||I==5)?Limits[I]*FMath::Max(1.,FMath::Abs(Light[I])):Limits[I];if(!FMath::IsFinite(Current[I])||FMath::Abs(Current[I]-Light[I])>Limit)return false;}
            return true;
        };
        if(!Pending.IsEmpty()){
            FVector2D Actual;FLinearColor Color;if(!Fixed(Actual,Color))return SFail(TEXT("actual pending raster changed owner/camera/seat"));
            const int64 ActualBytes=IFileManager::Get().FileSize(*Pending);
            if(FScreenshotRequest::IsScreenshotRequested()||GFrameCounter<=SRequestFrame||ActualBytes<=8192||ActualBytes!=SPendingBytes){SPendingBytes=ActualBytes;ReviewAt=Now+.2;return true;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_OPTICAL_FRAME_COMMITTED variant=%d phase=%s sample=%d request_frame=%llu complete_frame=%llu bytes=%lld wind_mps=%.6f,%.6f mpc_mps=%.6f,%.6f actual_owner_held=1 buffer=%s"),Variant,ShrubPhaseNames[Arm],Sample,SRequestFrame,uint64(GFrameCounter),ActualBytes,Actual.X,Actual.Y,Color.R,Color.G,BufferRequested?*ShrubBuffer:TEXT("Lit"));
            ++Committed;Pending.Reset();SPendingBytes=-1;
            if(++Sample>=3){Sample=0;if(++Arm>=4){if(Committed!=12)return SFail(TEXT("twelve committed native frames required"));Restore();Stage=6;}else Stage=4;}
            ReviewAt=Now+.3;return true;
        }
        if(Stage==0){
            if(!PC->FirstPersonWalk()){PC->ToggleView();ReviewAt=Now+.5;return true;}
            if(AvoidShrubAnchors.Num()>=4)return SFail(TEXT("four actual habitat anchors exhausted without valid shrub seat"));
            AIsland::FStudioCoveragePoint Candidate;if(!Site->StudioCoverageProbe(1,AvoidShrubAnchors,Candidate))return SFail(TEXT("actual shrub habitat anchor unavailable"));
            AnchorM=Candidate.LocalM;FVector Seat;
            if(!Site->StudioCoverageSeat(AnchorM,Walker,Seat)||!Walker->TeleportTo(Seat,FRotator::ZeroRotator,false,false)){
                AvoidShrubAnchors.Add(AnchorM);UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_ANCHOR_EXHAUSTED variant=%d xy_m=%.3f,%.3f candidates=0 reason=walker_seat"),Variant,AnchorM.X,AnchorM.Y);ReviewAt=Now+.5;return true;}
            Attempt=0;
            Walker->GetCharacterMovement()->StopMovementImmediately();Stage=1;SeatDeadline=Now+25.;SeatGateLogAt=0.;ReviewAt=Now+1.;return true;
        }
        if(Stage==1){
            const FVector2D ActualAnchorWalker=ActualWalkerM();
            int32 Near=0,Canopy=0;const bool AnchorResident=Site->StudioCoverageResident(ActualAnchorWalker,Near,Canopy),AnchorGrounded=Grounded();
            if(!AnchorGrounded||!AnchorResident){
                if(Now>=SeatGateLogAt){SeatGateLogAt=Now+1.;UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_ANCHOR_WAIT variant=%d anchor_m=%.3f,%.3f actual_m=%.3f,%.3f grounded=%d resident=%d near=%d canopy=%d"),Variant,AnchorM.X,AnchorM.Y,ActualAnchorWalker.X,ActualAnchorWalker.Y,int32(AnchorGrounded),int32(AnchorResident),Near,Canopy);}
                if(Now>=SeatDeadline){AvoidShrubAnchors.Add(AnchorM);UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_ANCHOR_EXHAUSTED variant=%d xy_m=%.3f,%.3f candidates=%d reason=anchor_residency_or_ground_timeout"),Variant,AnchorM.X,AnchorM.Y,Attempt);Stage=0;}
                ReviewAt=Now+.4;return true;
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_ANCHOR_RESIDENT variant=%d anchor_m=%.3f,%.3f walker_m=%.3f,%.3f near=%d canopy=%d"),Variant,AnchorM.X,AnchorM.Y,ActualAnchorWalker.X,ActualAnchorWalker.Y,Near,Canopy);
            // Bounded deterministic candidates around actual resident bank. No
            // relocation is ever accepted as the shrub's exact physical root.
            bool Found=false;
            for(;Attempt<96&&!Found;++Attempt){
                const double A=2.*PI*((Attempt*5)%24)/24.,R=1.4+.7*(Attempt/24);const FVector2D M=AnchorM+FVector2D(FMath::Cos(A),FMath::Sin(A))*R;
                if(!Site->StudioShrubRootSeat(M,Variant,Walker,Root))continue;
                TargetM=M;Found=true;
            }
            if(!Found){
                UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_ANCHOR_EXHAUSTED variant=%d xy_m=%.3f,%.3f candidates=%d reason=root_or_neighbor_seat"),Variant,AnchorM.X,AnchorM.Y,Attempt);
                AvoidShrubAnchors.Add(AnchorM);Stage=0;ReviewAt=Now+.4;return true;
            }
            BearingAttempt=0;TriedBearingSeats.Reset();Stage=7;ReviewAt=Now+.1;return true;
        }
        if(Stage==7){
            // Keep an independently admitted root while considering new actual
            // dry walker positions. Never reuse a rejected relocated camera seat.
            FVector RootAgain;if(!Site->StudioShrubRootSeat(TargetM,Variant,Walker,RootAgain)||FVector::Dist(Root,RootAgain)>.01){Stage=1;SeatDeadline=Now+25.;SeatGateLogAt=0.;ReviewAt=Now+.3;return true;}
            FVector Seat;bool Found=false;
            for(;BearingAttempt<16&&!Found;++BearingAttempt){
                const double B=2.*PI*((BearingAttempt*5+Attempt+(OppositeBearing?8:0))%16)/16.;const FVector2D Candidate=TargetM+FVector2D(FMath::Cos(B),FMath::Sin(B))*1.1;
                if(!Site->StudioCoverageSeat(Candidate,Walker,Seat))continue;
                const FVector Local=Frame.InverseTransformPosition(Seat)*.01;const FVector2D CandidateSeat(Local.X,Local.Y);
                if(FVector2D::Distance(TargetM,CandidateSeat)<.8||FVector2D::Distance(TargetM,CandidateSeat)>1.5||TriedBearingSeats.ContainsByPredicate([&](const FVector2D& Previous){return FVector2D::Distance(Previous,CandidateSeat)<.35;}))continue;
                SeatM=CandidateSeat;TriedBearingSeats.Add(SeatM);Found=true;
            }
            if(!Found){UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_NEIGHBOR_REJECT variant=%d xy_m=%.6f,%.6f reason=all_actual_distinct_walker_bearings_exhausted"),Variant,TargetM.X,TargetM.Y);Stage=1;SeatDeadline=Now+25.;SeatGateLogAt=0.;ReviewAt=Now+.3;return true;}
            if(!Walker->TeleportTo(Seat,FRotator(0,(Root-Seat).Rotation().Yaw,0),false,false))return RejectBearing(TEXT("actual private relocation refused"));
            Walker->GetCharacterMovement()->StopMovementImmediately();Stage=2;SeatDeadline=Now+25.;SeatGateLogAt=0.;StanceAt=0.;CrouchInputAt=0.;ReviewAt=Now+1.;return true;
        }
        if(Stage==2){
            const auto* Move=Walker->GetCharacterMovement();
            const FVector2D ActualSeatM=ActualWalkerM();
            int32 Near=0,Canopy=0;const bool Resident=Site->StudioCoverageResident(ActualSeatM,Near,Canopy);
            const auto Contact=Site->SampleEnvironment(Walker->GetActorLocation());
            const bool OnGround=Move&&Move->IsMovingOnGround(),Walkable=Move&&Move->CurrentFloor.IsWalkableFloor();
            const bool Dry=Contact.bValid&&!Contact.Water.Valid,Wants=Move&&Move->bWantsToCrouch,PhysicallyCrouched=Walker->bIsCrouched&&Move&&Move->IsCrouching();
            const double SeatDrift=FVector2D::Distance(ActualSeatM,SeatM),RootDistance=FVector2D::Distance(ActualSeatM,TargetM);
            const bool FloorReady=Dry&&OnGround&&Walkable&&Resident&&PC->PlayerCameraManager&&SeatDrift<=.15&&RootDistance>=.8&&RootDistance<=1.5;
            if(!FloorReady||!PhysicallyCrouched||!Wants)StanceAt=0.;else if(StanceAt<=0.)StanceAt=Now;
            if(Now>=SeatGateLogAt){SeatGateLogAt=Now+1.;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_SEAT_GATE variant=%d bearing=%d nominal_m=%.6f,%.6f actual_m=%.6f,%.6f seat_drift_m=%.6f root_distance_m=%.6f valid=%d dry=%d grounded=%d walkable=%d resident=%d near=%d canopy=%d camera=%d lowered=%d crouched=%d wants=%d stance_settled=%d"),Variant,BearingAttempt,SeatM.X,SeatM.Y,ActualSeatM.X,ActualSeatM.Y,SeatDrift,RootDistance,int32(Contact.bValid),int32(Dry),int32(OnGround),int32(Walkable),int32(Resident),Near,Canopy,int32(PC->PlayerCameraManager.Get()!=nullptr),int32(ExplorerCrouch::Lowered(Walker)),int32(PhysicallyCrouched),int32(Wants),int32(StanceAt>0.&&Now>=StanceAt+.35));
            }
            if(Now>=SeatDeadline)return RejectBearing(TEXT("bounded actual seat owner gate timeout"));
            if(!FloorReady){ReviewAt=Now+.3;return true;}
            // Input only after real floor support. Never toggle an existing owner
            // intent or force capsule dimensions; if a teleport clears intent,
            // allow another actual ordinary key after a bounded settle interval.
            if(!PhysicallyCrouched||!Wants){
                if(!Wants&&(CrouchInputAt<=0.||Now>CrouchInputAt+2.)){Tap(EKeys::C);CrouchInputAt=Now;}
                ReviewAt=Now+.4;return true;
            }
            if(StanceAt<=0.||Now<StanceAt+.35){ReviewAt=Now+.3;return true;}
            SeatM=ActualSeatM;
            FVector Rechecked;if(!Site->StudioShrubRootSeat(TargetM,Variant,Walker,Rechecked)||FVector::Dist(Root,Rechecked)>.01){Stage=1;SeatDeadline=Now+25.;SeatGateLogAt=0.;ReviewAt=Now+.2;return true;}
            Specimen=Shrub::MakeSpecimen(*Site,Variant,Root);if(!Specimen.IsValid())return SFail(TEXT("exact native mesh/material/CPD/collision admission failed"));
            PC->SetControlRotation((Root+FVector(0,0,Src->HeightCm*.5)-PC->PlayerCameraManager->GetCameraLocation()).Rotation());
            Stage=3;ReviewAt=Now+.7;return true;
        }
        if(Stage==3){
            auto* Mesh=Specimen.Get();const auto* Camera=PC->PlayerCameraManager.Get();const auto* VP=GetWorld()->GetGameViewport();
            if(!Mesh||!Camera||!VP||!VP->Viewport||VP->Viewport->GetSizeXY()!=FIntPoint(2560,1600)||FMath::Abs(Camera->GetFOVAngle()-65.)>.05||!Grounded()||!Walker->bIsCrouched||!Walker->GetCharacterMovement()->IsCrouching()||!ExplorerCrouch::Lowered(Walker))return RejectBearing(TEXT("actual first-person viewport not held"));
            const auto Pose=Mesh->GetComponentTransform();FVector2D Low=FVector2D::ZeroVector,High[2]={FVector2D::ZeroVector,FVector2D::ZeroVector},RootPx=FVector2D::ZeroVector;
            const TCHAR* FrameReason=TEXT("root_projection");
            bool Clear=PC->ProjectWorldLocationToScreen(Root,RootPx,false)&&RootPx.X>=96.&&RootPx.X<=2464.&&RootPx.Y>=96.&&RootPx.Y<=1504.;
            const auto Point=[&](const FVector& SrcPoint,FVector2D& Screen,const TCHAR* ProjectionReason,const TCHAR* SightReason){
                const FVector World=Pose.TransformPosition(SrcPoint);FrameReason=ProjectionReason;
                if(!PC->ProjectWorldLocationToScreen(World,Screen,false)||Screen.X<96.||Screen.Y<96.||Screen.X>2464.||Screen.Y>1504.)return false;
                FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioShrubSight),true,Walker);FrameReason=SightReason;
                return (!GetWorld()->LineTraceSingleByChannel(Hit,Camera->GetCameraLocation(),World,ECC_Visibility,Params)||FVector::Dist(Hit.ImpactPoint,World)<=1.)&&Site->StudioMacroClearView(Camera->GetCameraLocation(),World,0);
            };
            Clear=Clear&&Point(Src->LowerStem,Low,TEXT("lower_stem_projection"),TEXT("lower_stem_occluded"))&&Point(Src->Upper[0],High[0],TEXT("upper0_projection"),TEXT("upper0_occluded"))&&Point(Src->Upper[1],High[1],TEXT("upper1_projection"),TEXT("upper1_occluded"));
            if(Clear){FrameReason=TEXT("actual_source_projected_separation");Clear=FVector2D::Distance(Low,High[0])>=64.&&FVector2D::Distance(Low,High[1])>=64.&&FVector2D::Distance(High[0],High[1])>=20.;}
            if(!Clear){
                UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_FRAMING_REJECT variant=%d bearing=%d root_px=%.3f,%.3f stem_px=%.3f,%.3f upper0_px=%.3f,%.3f upper1_px=%.3f,%.3f reason=%s"),Variant,BearingAttempt,RootPx.X,RootPx.Y,Low.X,Low.Y,High[0].X,High[0].Y,High[1].X,High[1].Y,FrameReason);
                return RejectBearing(FrameReason);
            }
            TArray<UTexture*> Used;Mesh->GetMaterial(0)->GetUsedTextures(Used);
            for(const TCHAR* Name:{TEXT("T_ARM"),TEXT("T_Alpha"),TEXT("T_Diffuse"),TEXT("T_NormalGL")}){const FString Path=FString::Printf(TEXT("/Game/Foundry/StudioBankBotanyCC0/shrub_03/Textures/%s.%s"),Name,Name);auto* T=FindObject<UTexture2D>(nullptr,*Path);if(!T||!Used.Contains(T)||T->GetImportedSize()!=FIntPoint(2048,2048))return SFail(TEXT("actual exact native texture graph unavailable"));Textures.Add(T);T->SetForceMipLevelsToBeResident(60.f);}
            Pawn=Walker->GetActorLocation();Eye=Camera->GetCameraLocation();Aim=Camera->GetCameraRotation();
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_OPTICAL_TARGET variant=%d mesh=%s material=%s root_m=%.6f,%.6f seat_m=%.6f,%.6f cpd=%.8f,%.8f,%.8f,%.8f root_px=%.4f,%.4f stem_px=%.4f,%.4f upper0_px=%.4f,%.4f upper1_px=%.4f,%.4f dry=1 basal_support=6 ring_support=8 no_collision_nav=1 source_projection=1 optical_motion=0"),Variant,Src->Path,*Mesh->GetMaterial(0)->GetPathName(),TargetM.X,TargetM.Y,SeatM.X,SeatM.Y,Src->ActualRoot.Z,Src->HeightCm,Src->ActualRoot.X,Src->ActualRoot.Y,RootPx.X,RootPx.Y,Low.X,Low.Y,High[0].X,High[0].Y,High[1].X,High[1].Y);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_OPTICAL_CAMERA variant=%d opposite=%d eye_cm=%.6f,%.6f,%.6f aim=%.6f,%.6f,%.6f pawn_cm=%.6f,%.6f,%.6f fov=65"),Variant,int32(OppositeBearing),Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,Pawn.X,Pawn.Y,Pawn.Z);
            if(BufferRequested){auto* V=GetWorld()->GetGameViewport();auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
                if(!V||!C)return SFail(TEXT("actual shrub BaseColor diagnostic unavailable"));
                PriorBuffer=C->GetString();C->Set(*ShrubBuffer,ECVF_SetByCode);V->SetViewMode(VMI_VisualizeBuffer);BufferPrepared=true;}
            Stage=4;ReviewAt=Now+.65;return true;
        }
        if(Stage==4){const FVector2D Wind=(Arm%2)?FVector2D(4.,0.):FVector2D::ZeroVector;Site->ApplyLocalWindEdit([&]{Site->WindVelocity=Wind;});Stage=5;ReviewAt=Now+2.;return true;}
        if(Stage==5){
            if(!TextureReady()){ReviewAt=Now+.3;return true;}
            if(!CaptureReady.Poll(FString::Printf(TEXT("Shrub%d%s%d"),Variant,ShrubPhaseNames[Arm],Sample)))return true;
            FVector2D Actual;FLinearColor Color;if(!Fixed(Actual,Color))return SFail(TEXT("actual wind/camera/lighting/source changed before capture"));
            FString LightText;for(double V:Light){if(!LightText.IsEmpty())LightText+=TEXT(",");LightText+=FString::Printf(TEXT("%.8f"),V);}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_OPTICAL_FRAME variant=%d phase=%s sample=%d frame=%llu wind_mps=%.6f,%.6f mpc_mps=%.6f,%.6f fov=65 light=%s buffer=%s"),Variant,ShrubPhaseNames[Arm],Sample,GFrameCounter,Actual.X,Actual.Y,Color.R,Color.G,*LightText,BufferRequested?*ShrubBuffer:TEXT("Lit"));
            Pending=FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("StudioShrub%d%s%d.png"),Variant,ShrubPhaseNames[Arm],Sample);if(FPaths::FileExists(Pending))return SFail(TEXT("fresh screenshot path required"));
            SRequestFrame=GFrameCounter;SPendingBytes=-1;FScreenshotRequest::RequestScreenshot(Pending,false,false);if(!FScreenshotRequest::IsScreenshotRequested())return SFail(TEXT("actual native screenshot request failed"));ReviewAt=Now+.4;return true;
        }
        if(Stage==6){
            FVector2D Actual;FLinearColor Color;auto* RestoredViewport=GetWorld()->GetGameViewport();auto* RestoredTarget=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
            if(BufferPrepared||!RestoredViewport||!RestoredViewport->GetEngineShowFlags()||RestoredViewport->GetEngineShowFlags()->VisualizeBuffer||(BufferRequested&&(!RestoredTarget||RestoredTarget->GetString()!=PriorBuffer))||Owned||Specimen.IsValid()||!Session->Preferences.IsValid()||Session->Preferences->Options.FieldOfView!=ReturnFov||FVector2D::Distance(Site->WindVelocity,ReturnWind)>.00001||!Provider(Actual,Color))return SFail(TEXT("actual wind/FOV/temporary component restore unavailable"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_OPTICAL_CAPTURE PASS variant=%d arms=4 samples=3 committed=12 restored=1 component_retired=1 persistent_write=0 optical_motion=0 release=0 buffer=%s"),Variant,BufferRequested?*ShrubBuffer:TEXT("Lit"));FPlatformMisc::RequestExit(false);return false;
        }
        return SFail(TEXT("invalid private shrub optical stage"));
    
        });
    }

    if(FParse::Param(Args,TEXT("StudioBermudaOpticalWitness")))
    {
        return StudioCoverageDispatch([&]() -> bool { // BermudaOptics
        // Dedicated actual selected near-instance proof. No alternate camera,
        // no new terrain/grass roles, no persistent profile or weather edit.
        static int32 BStage=0,BArm=0,BSample=0,BAttempt=0;
        static double BDeadline=0.;static uint64 BId=0;
        static FVector2D BTarget=FVector2D::ZeroVector,BSeatM=FVector2D::ZeroVector;
        static FVector BPawn=FVector::ZeroVector,BEye=FVector::ZeroVector;
        static FRotator BAim=FRotator::ZeroRotator;static double BFov=0.;
        static TArray<double> BLight;static TArray<int32> BOrdinals;
        static TOptional<FVector2D> BOriginalWind;static TOptional<int32> BOriginalFov;
        static FVector2D BReturnWind=FVector2D::ZeroVector;static int32 BReturnFov=0;static bool BCrouchRequested=false;
        static TArray<TWeakObjectPtr<UTexture2D>> BTextures;
        static bool BBufferPrepared=false;static FString BPreviousBuffer;
        const auto BBufferHeld=[&](){auto* V=GetWorld()->GetGameViewport();return V&&V->GetEngineShowFlags()&&V->GetEngineShowFlags()->VisualizeBuffer==BermudaAlphaBufferRequested&&(!BermudaAlphaBufferRequested||V->GetCurrentBufferVisualizationMode()==FName(*BermudaAlphaBuffer));};
        static FString BPendingShot;static uint64 BRequestFrame=0;static int64 BPendingBytes=-1;static int32 BCommitted=0;
        const TCHAR* BNames[]={TEXT("CalmA"),TEXT("BreezeA"),TEXT("CalmB"),TEXT("BreezeB")};
        const auto BRestore=[&](){
            if(BBufferPrepared){if(auto* V=GetWorld()->GetGameViewport())V->SetViewMode(VMI_Lit);
                if(auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget")))C->Set(*BPreviousBuffer,ECVF_SetByCode);
                BBufferPrepared=false;}
            if(BOriginalWind.IsSet()){const FVector2D Prior=BOriginalWind.GetValue();Site->ApplyLocalWindEdit([&]{Site->WindVelocity=Prior;});BOriginalWind.Reset();}
            if(BOriginalFov.IsSet()&&Session->Preferences.IsValid()){Session->Preferences->Options.FieldOfView=BOriginalFov.GetValue();BOriginalFov.Reset();}
            for(auto& Weak:BTextures)if(auto* T=Weak.Get())T->SetForceMipLevelsToBeResident(0.f);BTextures.Reset();
        };
        const auto BFail=[&](const TCHAR* Why){BRestore();UE_LOG(LogTemp,Error,TEXT("STUDIO_BERMUDA_OPTICAL_FAILED stage=%d arm=%d sample=%d reason=%s"),BStage,BArm,BSample,Why);return Fail(Why);};
        if(!FParse::Param(Args,TEXT("StudioBermudaNearTrial"))||!FParse::Param(Args,TEXT("WildwoodStudioGroundTrial"))||!FParse::Param(Args,TEXT("StudioReferenceVolume"))||!FParse::Param(Args,TEXT("StudioLightingReadback"))||
           !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Bermuda-"))||WildwoodStudio::LocalPreviewRequested()||Hydraulic||GroundMacro||MatchedMaterial||Temporal1600||!Site->HasAuthority()||GetWorld()->GetNetMode()!=NM_Standalone)return BFail(TEXT("private exact Bermuda optical scope unavailable"));
        if(BDeadline==0.){BDeadline=Now+180.;FString IdText,XText,YText;double X=0.,Y=0.;
            if(!FParse::Value(Args,TEXT("StudioBermudaTargetId="),IdText)||IdText.Len()!=16||!FParse::Value(Args,TEXT("StudioBermudaTargetX="),XText)||!FParse::Value(Args,TEXT("StudioBermudaTargetY="),YText)||!LexTryParseString(X,*XText)||!LexTryParseString(Y,*YText)||!FMath::IsFinite(X)||!FMath::IsFinite(Y)||FMath::Abs(X)>=256.||FMath::Abs(Y)>=256.)return BFail(TEXT("exact prior admitted instance ID and coordinates required"));
            for(TCHAR C:IdText)if(!FChar::IsHexDigit(C))return BFail(TEXT("invalid actual instance ID"));
            BId=FCString::Strtoui64(*IdText,nullptr,16);if(!BId||!Session->Preferences.IsValid())return BFail(TEXT("actual instance ID or lens owner absent"));
            BTarget=FVector2D(X,Y);BOriginalFov=Session->Preferences->Options.FieldOfView;BReturnFov=BOriginalFov.GetValue();Session->Preferences->Options.FieldOfView=65;BOriginalWind=Site->WindVelocity;BReturnWind=BOriginalWind.GetValue();
        }
        if(Now>BDeadline)return BFail(TEXT("bounded actual Bermuda seat/capture deadline"));
        const auto& BFrame=Site->GetActorTransform();
        const auto BRead=[&](WildwoodStudio::FStudioBermudaOpticalWitness& W){if(!WildwoodStudio::ReadStudioBermudaOptical(*Site,BId,W))return false;const FVector P=BFrame.InverseTransformPosition(W.Pose.GetLocation())*.01;return FVector2D::Distance(FVector2D(P.X,P.Y),BTarget)<.001&&W.Blades.Num()==762;};
        const auto BLightMatches=[&](const TArray<double>& Current){
            if(Current.Num()!=13||BLight.Num()!=13)return false;
            const double Limits[]={.02,.02,.02,.002,.1,.002,.00001,.1,.0001,.0001,.0001,.001,0.};
            for(int32 I=0;I<Current.Num();++I){const double Limit=(I==3||I==5)?Limits[I]*FMath::Max(1.,FMath::Abs(BLight[I])):Limits[I];
                if(!FMath::IsFinite(Current[I])||!FMath::IsFinite(BLight[I])||FMath::Abs(Current[I]-BLight[I])>Limit)return false;}
            return true;
        };
        // Do not advance an arm or restore any owner state at screenshot request.
        // The renderer processes the queued capture later; positive same-size
        // file readback on two distinct ticks and a fresh owner readback close
        // each actual capture interval. Static source markers are not WPO proof.
        if(!BPendingShot.IsEmpty()){
            WildwoodStudio::FStudioBermudaOpticalWitness W;const auto* Camera=PC->PlayerCameraManager.Get();
            if(!BBufferHeld()||BStage!=4||BArm<0||BArm>=4||BSample<0||BSample>=3||!Grounded()||!ExplorerCrouch::Lowered(Walker)||!PC->FirstPersonWalk()||!Camera||!BRead(W)||
               FVector::Dist(BPawn,Walker->GetActorLocation())>.25||FVector::Dist(BEye,Camera->GetCameraLocation())>.25||FMath::RadiansToDegrees(BAim.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion()))>.025||FMath::Abs(BFov-Camera->GetFOVAngle())>.01)return BFail(TEXT("actual committed capture source/fixed camera drifted"));
            const FVector2D Expected=(BArm%2)?FVector2D(3.,1.):FVector2D::ZeroVector,Actual=Site->WindAt(GetWorld()->GetTimeSeconds());
            auto* Collection=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));auto* Live=Collection?GetWorld()->GetParameterCollectionInstance(Collection):nullptr;FLinearColor Provider;
            if(FVector2D::Distance(Actual,Expected)>.03||!Live||!Live->GetVectorParameterValue(FName(TEXT("WindVelocity")),Provider)||FVector2D::Distance(FVector2D(Provider.R,Provider.G),Actual)>.03)return BFail(TEXT("actual committed capture wind owner changed"));
            TArray<double> Current;if(!Site->StudioMacroLighting(Current)||Current.Num()!=11)return BFail(TEXT("actual committed capture lighting unavailable"));const auto& Lens=Camera->GetCameraCacheView().PostProcessSettings;Current.Add(Lens.AutoExposureBias);Current.Add(Lens.bOverride_AutoExposureBias?1.:0.);
            if(!BLightMatches(Current))return BFail(TEXT("actual committed capture light/lens changed"));
            for(const auto& Weak:BTextures){const auto* T=Weak.Get();if(!T||!T->GetResource()||T->IsDefaultTexture()||T->GetNumMips()<=0||T->GetNumResidentMips()!=T->GetNumMips())return BFail(TEXT("actual committed capture texture residency lost"));}
            const int64 ActualBytes=IFileManager::Get().FileSize(*BPendingShot);
            if(FScreenshotRequest::IsScreenshotRequested()||GFrameCounter<=BRequestFrame||ActualBytes<=8192||ActualBytes!=BPendingBytes){BPendingBytes=ActualBytes;ReviewAt=Now+.2;return true;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_OPTICAL_FRAME_COMMITTED id=%016llx phase=%s sample=%d request_frame=%llu complete_frame=%llu bytes=%lld fov=%.6f wind_mps=%.6f,%.6f mpc_mps=%.6f,%.6f actual_owner_held=1"),BId,BNames[BArm],BSample,BRequestFrame,uint64(GFrameCounter),ActualBytes,Camera->GetFOVAngle(),Actual.X,Actual.Y,Provider.R,Provider.G);
            if(WildwoodStudio::BermudaAlphaEdge::Selection(Args)!=WildwoodStudio::BermudaAlphaEdge::Arm::Ordinary)
                UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_ALPHA_BUFFER_COMMIT id=%016llx phase=%s sample=%d request_frame=%llu complete_frame=%llu buffer=%s"),BId,BNames[BArm],BSample,BRequestFrame,uint64(GFrameCounter),BermudaAlphaBufferRequested?*BermudaAlphaBuffer:TEXT("Lit"));
            ++BCommitted;BPendingShot.Reset();BPendingBytes=-1;BRequestFrame=0;
            if(++BSample>=3){if(++BArm>=4){if(BCommitted!=12)return BFail(TEXT("actual twelve committed captures required"));BRestore();BStage=5;ReviewAt=Now+1.;return true;}BStage=3;}
            ReviewAt=Now+.2;return true;
        }
        if(BStage==0){
            if(!PC->FirstPersonWalk()){PC->ToggleView();ReviewAt=Now+.5;return true;}
            bool Found=false;FVector ChosenSeat=FVector::ZeroVector;
            for(double Radius:{1.0,1.2,1.4})for(int32 I=0;I<16&&!Found;++I){const double A=2.*PI*(I+BAttempt*5)/16.;const FVector2D Candidate=BTarget+FVector2D(FMath::Cos(A),FMath::Sin(A))*Radius;
                if(!Site->StudioCoverageSeat(Candidate,Walker,ChosenSeat))continue;const FVector Local=BFrame.InverseTransformPosition(ChosenSeat)*.01;BSeatM=FVector2D(Local.X,Local.Y);Found=FVector2D::Distance(BTarget,BSeatM)>.8&&FVector2D::Distance(BTarget,BSeatM)<1.6;}
            if(!Found)return BFail(TEXT("actual neighboring dry capsule seat unavailable"));
            const FVector FocusWorld=BFrame.TransformPosition(FVector(BTarget.X*100.,BTarget.Y*100.,0.));const double Yaw=(FocusWorld-ChosenSeat).Rotation().Yaw;
            if(!Walker->TeleportTo(ChosenSeat,FRotator(0,Yaw,0),false,false))return BFail(TEXT("private diagnostic relocation refused"));
            Walker->GetCharacterMovement()->StopMovementImmediately();PC->SetControlRotation(FRotator(-20.,Yaw,0.));BCrouchRequested=ExplorerCrouch::Lowered(Walker);BStage=1;ReviewAt=Now+1.;return true;
        }
        if(BStage==1){int32 Near=0,Canopy=0;WildwoodStudio::FStudioBermudaOpticalWitness W;
            if(!Grounded()||!Site->StudioCoverageResident(BSeatM,Near,Canopy)||!BRead(W)||!PC->PlayerCameraManager){ReviewAt=Now+.25;return true;}
            if(!ExplorerCrouch::Lowered(Walker)){if(!BCrouchRequested){Tap(EKeys::C);BCrouchRequested=true;}ReviewAt=Now+.75;return true;}
            PC->SetControlRotation((W.Bounds.GetCenter()-PC->PlayerCameraManager->GetCameraLocation()).Rotation());BStage=2;ReviewAt=Now+.6;return true;
        }
        if(BStage==2){WildwoodStudio::FStudioBermudaOpticalWitness W;const auto* Camera=PC->PlayerCameraManager.Get();
            if(!Grounded()||!ExplorerCrouch::Lowered(Walker)||!PC->FirstPersonWalk()||!Camera||!BRead(W))return BFail(TEXT("actual chosen instance or crouched seat lost"));
            const auto* VP=GetWorld()->GetGameViewport();if(!VP||!VP->Viewport||VP->Viewport->GetSizeXY()!=FIntPoint(2560,1600)||FMath::Abs(Camera->GetFOVAngle()-65.f)>.05f)return BFail(TEXT("actual optical viewport/lens not exact"));
            struct FMark{int32 Ord;FVector2D Root,Tip;double Separation;};TArray<FMark> Marks;
            for(const auto& B:W.Blades){FVector2D P,Q;if(!PC->ProjectWorldLocationToScreen(B.Root,P,false)||!PC->ProjectWorldLocationToScreen(B.Tip,Q,false))continue;
                if(P.X<96.||P.X>2464.||P.Y<96.||P.Y>1504.||Q.X<96.||Q.X>2464.||Q.Y<96.||Q.Y>1504.||FVector2D::Distance(P,Q)<28.)continue;
                FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioBermudaOpticalSight),true,Walker);
                const auto PhysicallyExposed=[&](const FVector& Point){FHitResult Hit;return !GetWorld()->LineTraceSingleByChannel(Hit,Camera->GetCameraLocation(),Point,ECC_Visibility,Params)||FVector::Dist(Hit.ImpactPoint,Point)<=1.;};
                // The original test checked only tips. Reject physical occluders
                // at both endpoints, but no-query leaves and raster texture can
                // still obscure identity; the actual optical analysis must hold.
                if(!PhysicallyExposed(B.Root)||!PhysicallyExposed(B.Tip))continue;
                Marks.Add({B.Ordinal,P,Q,FVector2D::Distance(P,Q)});}
            Marks.Sort([](const FMark& A,const FMark& B){return A.Separation==B.Separation?A.Ord<B.Ord:A.Separation>B.Separation;});
            BOrdinals.Reset();TArray<FMark> ChosenMarks;
            for(const auto& M:Marks){if(ChosenMarks.ContainsByPredicate([&](const FMark& P){return FVector2D::Distance(P.Root,M.Root)<42.||FVector2D::Distance(P.Tip,M.Tip)<42.;}))continue;ChosenMarks.Add(M);BOrdinals.Add(M.Ord);if(BOrdinals.Num()==3)break;}
            if(BOrdinals.Num()!=3){if(++BAttempt>=3)return BFail(TEXT("actual three independent root/tip projections unresolved"));BStage=0;ReviewAt=Now+.3;return true;}
            BPawn=Walker->GetActorLocation();BEye=Camera->GetCameraLocation();BAim=Camera->GetCameraRotation();BFov=Camera->GetFOVAngle();
            const auto AlphaArm=WildwoodStudio::BermudaAlphaEdge::Selection(Args);const TCHAR* SelectedAlphaMaterial=WildwoodStudio::BermudaAlphaEdge::Material(AlphaArm);auto* Mat=SelectedAlphaMaterial?FindObject<UMaterialInterface>(nullptr,SelectedAlphaMaterial):nullptr;if(!Mat)return BFail(TEXT("actual matched material unloaded"));
            TArray<UTexture*> Used;Mat->GetUsedTextures(Used);
            for(const TCHAR* Name:{TEXT("T_ARM"),TEXT("T_Alpha"),TEXT("T_Diffuse"),TEXT("T_NormalDX")}){const FString Path=FCString::Strcmp(Name,TEXT("T_Diffuse"))==0?FString(WildwoodStudio::BermudaAlphaEdge::Diffuse(AlphaArm)):FString::Printf(TEXT("/Game/Foundry/StudioMeadowPrototype/grass_bermuda_01/Textures/%s.%s"),Name,Name);auto* T=FindObject<UTexture2D>(nullptr,*Path);if(!T||!Used.Contains(T)||T->GetImportedSize()!=FIntPoint(2048,2048))return BFail(TEXT("actual exact four source textures unavailable"));BTextures.Add(T);T->SetForceMipLevelsToBeResident(30.f);}
            if(AlphaArm!=WildwoodStudio::BermudaAlphaEdge::Arm::Ordinary)
                UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_ALPHA_EDGE_TEXTURE arm=%s material=%s diffuse=%s source_textures=4 requested_full_mips=1"),WildwoodStudio::BermudaAlphaEdge::Name(AlphaArm),SelectedAlphaMaterial,WildwoodStudio::BermudaAlphaEdge::Diffuse(AlphaArm));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_OPTICAL_TARGET id=%016llx x_m=%.6f y_m=%.6f seat_m=%.6f,%.6f root_count=762 projected_independent=3 diagnostic_relocation=1 wpo_geometry_claim=0"),BId,BTarget.X,BTarget.Y,BSeatM.X,BSeatM.Y);
            if(BermudaAlphaBufferRequested){
                auto* V=GetWorld()->GetGameViewport();auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
                if(!V||!C||!V->GetEngineShowFlags()||V->GetEngineShowFlags()->VisualizeBuffer)return BFail(TEXT("private original Lit buffer control unavailable"));
                BPreviousBuffer=C->GetString();C->Set(*BermudaAlphaBuffer,ECVF_SetByCode);V->SetViewMode(VMI_VisualizeBuffer);BBufferPrepared=true;
            }
            BStage=3;ReviewAt=Now+.5;return true;
        }
        if(BStage==3){const FVector2D Wind=(BArm%2)?FVector2D(3.,1.):FVector2D::ZeroVector;Site->ApplyLocalWindEdit([&]{Site->WindVelocity=Wind;});
            UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_OPTICAL_ARM id=%016llx phase=%s requested_mps=%.6f,%.6f actual_base_mps=%.6f,%.6f"),BId,BNames[BArm],Wind.X,Wind.Y,Site->WindVelocity.X,Site->WindVelocity.Y);
            BSample=0;BStage=4;ReviewAt=Now+2.;return true;}
        if(BStage==4){WildwoodStudio::FStudioBermudaOpticalWitness W;const auto* Camera=PC->PlayerCameraManager.Get();
            if(!Grounded()||!ExplorerCrouch::Lowered(Walker)||!Camera||!BRead(W)||FVector::Dist(BPawn,Walker->GetActorLocation())>.25||FVector::Dist(BEye,Camera->GetCameraLocation())>.25||FMath::RadiansToDegrees(BAim.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion()))>.025||FMath::Abs(BFov-Camera->GetFOVAngle())>.01)return BFail(TEXT("actual selected source/fixed camera drifted"));
            for(const auto& Weak:BTextures){const auto* T=Weak.Get();if(!T||!T->GetResource()||T->IsDefaultTexture()||T->GetNumMips()<=0||T->GetNumResidentMips()!=T->GetNumMips()){ReviewAt=Now+.25;return true;}}
            if(!BBufferHeld()){ReviewAt=Now+.15;return true;}
            if(!CaptureReady.Poll(FString(TEXT("Bermuda"))+BNames[BArm]+FString::FromInt(BSample)))return true;
            const FVector2D Expected=(BArm%2)?FVector2D(3.,1.):FVector2D::ZeroVector,Actual=Site->WindAt(GetWorld()->GetTimeSeconds());
            auto* Collection=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));auto* Live=Collection?GetWorld()->GetParameterCollectionInstance(Collection):nullptr;FLinearColor Provider;
            if(FVector2D::Distance(Actual,Expected)>.03||!Live||!Live->GetVectorParameterValue(FName(TEXT("WindVelocity")),Provider)||FVector2D::Distance(FVector2D(Provider.R,Provider.G),Actual)>.03)return BFail(TEXT("actual shared wind provider did not match requested owner weather"));
            TArray<double> Current;if(!Site->StudioMacroLighting(Current)||Current.Num()!=11)return BFail(TEXT("actual lighting owner unavailable"));const auto& Lens=Camera->GetCameraCacheView().PostProcessSettings;Current.Add(Lens.AutoExposureBias);Current.Add(Lens.bOverride_AutoExposureBias?1.:0.);
            if(BLight.IsEmpty())BLight=Current;
            if(!BLightMatches(Current))return BFail(TEXT("actual sunlight/sky/fog/lens state changed"));
            FString Fields;for(double V:Current){if(!Fields.IsEmpty())Fields+=TEXT(",");Fields+=FString::Printf(TEXT("%.8f"),V);}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_OPTICAL_FRAME id=%016llx phase=%s sample=%d frame=%llu wind_mps=%.6f,%.6f mpc_mps=%.6f,%.6f drift_cm=%.6f angle_deg=%.6f fov=%.6f light=%s actual_shader_ready=1"),BId,BNames[BArm],BSample,GFrameCounter,Actual.X,Actual.Y,Provider.R,Provider.G,FVector::Dist(BEye,Camera->GetCameraLocation()),FMath::RadiansToDegrees(BAim.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion())),Camera->GetFOVAngle(),*Fields);
            for(int32 Ord:BOrdinals){if(!W.Blades.IsValidIndex(Ord))return BFail(TEXT("actual root ordinal missing"));const auto& Blade=W.Blades[Ord];FVector2D R,T;if(!PC->ProjectWorldLocationToScreen(Blade.Root,R,false)||!PC->ProjectWorldLocationToScreen(Blade.Tip,T,false))return BFail(TEXT("actual projected root/tip unavailable"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_OPTICAL_MARK id=%016llx phase=%s sample=%d ordinal=%d root_px=%.4f,%.4f tip_px=%.4f,%.4f source_projection=1"),BId,BNames[BArm],BSample,Ord,R.X,R.Y,T.X,T.Y);}
            BPendingShot=FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("StudioBermuda%s%d.png"),BNames[BArm],BSample);if(FPaths::FileExists(BPendingShot))return BFail(TEXT("fresh screenshot path required"));
            BRequestFrame=GFrameCounter;BPendingBytes=-1;FScreenshotRequest::RequestScreenshot(BPendingShot,false,false);
            if(!FScreenshotRequest::IsScreenshotRequested())return BFail(TEXT("actual Bermuda screenshot not requested"));
            ReviewAt=Now+.5;return true;
        }
        if(BStage==5){if(BCommitted!=12||!BPendingShot.IsEmpty()||BOriginalWind.IsSet()||BOriginalFov.IsSet()||BBufferPrepared||!Session->Preferences.IsValid()||Session->Preferences->Options.FieldOfView!=BReturnFov||FVector2D::Distance(Site->WindVelocity,BReturnWind)>.00001)return BFail(TEXT("original wind/lens owner restoration failed"));
            auto* Collection=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));auto* Live=Collection?GetWorld()->GetParameterCollectionInstance(Collection):nullptr;FLinearColor Provider;const FVector2D Actual=Site->WindAt(GetWorld()->GetTimeSeconds());
            if(!Live||!Live->GetVectorParameterValue(FName(TEXT("WindVelocity")),Provider)||FVector2D::Distance(FVector2D(Provider.R,Provider.G),Actual)>.03)return BFail(TEXT("restored actual shared wind provider mismatch"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_OPTICAL_RESTORE wind=%.6f,%.6f mpc_mps=%.6f,%.6f fov_option=%d persistent_write=0"),Site->WindVelocity.X,Site->WindVelocity.Y,Provider.R,Provider.G,BReturnFov);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_OPTICAL_CAPTURE PASS id=%016llx arms=4 samples=3 independent_roots=3 actual_shared_wind=1 fixed_camera=1 optical_motion=0 release=0"),BId);FPlatformMisc::RequestExit(false);return false;}
        return BFail(TEXT("unknown private optical stage"));
    
        });
    }

    // Private one-session mode sequence. Only the actual registered terrain's
    // retained diagnostic MID is eligible; never create or replace a material.
    static FString SequencePose,SequencePending;
    static int32 SequenceModeIndex=0,SequenceReturn=0,SequenceCompleted=0,SequencePoses=0;
    static uint64 SequenceWriteFrame=0,SequenceRequestFrame=0;static int64 SequenceBytes=-1;
    static bool SequenceWritten=false;
    static FVector SequenceEye,SequencePawn;static FRotator SequenceAim;static float SequenceFov=0.f;
    static TWeakObjectPtr<UMaterialInstanceDynamic> SequenceMaterial;
    const auto FindSequenceMaterial=[&]()->UMaterialInstanceDynamic*{
        TInlineComponentArray<UGenesisTerrain*> TerrainComponents(Site);
        UMaterialInstanceDynamic* Result=nullptr;
        for(auto* Terrain:TerrainComponents){
            if(!IsValid(Terrain)||Terrain->GetOwner()!=Site||!Terrain->IsRegistered()||Terrain->GetNumSections()!=1)continue;
            auto* MID=Cast<UMaterialInstanceDynamic>(Terrain->GetMaterial(0));
            if(!MID||!MID->Parent||!MID->GetMaterial()||
                MID->Parent->GetPathName()!=TEXT("/Game/Foundry/StudioTerrain/SlopeLayerDiagnostic/MI_WildwoodStudioGroundSlopeLayerDiagnostic.MI_WildwoodStudioGroundSlopeLayerDiagnostic")||
                MID->GetMaterial()->GetPathName()!=TEXT("/Game/Foundry/StudioTerrain/SlopeLayerDiagnostic/M_WildwoodStudioGroundSlopeLayerDiagnostic.M_WildwoodStudioGroundSlopeLayerDiagnostic"))continue;
            if(Result)return nullptr;
            Result=MID;
        }
        return Result;
    };
    const auto ReadSequenceScalar=[&](UMaterialInstanceDynamic* MID,int32 Mode){
        float ActualMode=-1.f;return MID&&MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioSlopeDiagnosticMode")),ActualMode)&&ActualMode==float(Mode);
    };
    const auto StartSlopeSequence=[&](const TCHAR* Pose,int32 Return){
        auto* View=PC->PlayerCameraManager.Get();auto* MID=FindSequenceMaterial();
        if(!SlopeSequenceRequested||Region!=3||!SurfaceReadback||ActualBuffer!=TEXT("BaseColor")||!View||!Grounded()||
            !ReadSequenceScalar(MID,0)||!SequencePending.IsEmpty()||SequencePoses>=3)return Fail(TEXT("actual slope sequence start refused"));
        SequencePose=Pose;SequenceReturn=Return;SequenceModeIndex=0;SequenceWritten=false;SequenceWriteFrame=0;SequenceRequestFrame=0;SequenceBytes=-1;
        SequenceEye=View->GetCameraLocation();SequenceAim=View->GetCameraRotation();SequencePawn=Walker->GetActorLocation();SequenceFov=View->GetFOVAngle();SequenceMaterial=MID;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SLOPE_SEQUENCE_BEGIN pose=%s count=%d mid=%u frame=%llu eye=%.4f,%.4f,%.4f rotation=%.5f,%.5f,%.5f fov=%.4f pawn_world_cm=%.4f,%.4f,%.4f fixed_camera=1 geometry=unchanged"),
            Pose,SlopeModes.Num(),MID->GetUniqueID(),uint64(GFrameCounter),SequenceEye.X,SequenceEye.Y,SequenceEye.Z,SequenceAim.Pitch,SequenceAim.Yaw,SequenceAim.Roll,SequenceFov,SequencePawn.X,SequencePawn.Y,SequencePawn.Z);
        ReviewIndex=260;ReviewAt=0.;StageDeadline=Now+90.;return true;
    };
    // A coverage walk is not a teleport or a reduced threshold. Probe the
    // full held-input travel envelope with the actual walking capsule and
    // physical terrain/contact authority; water and blocking obstacles are
    // rejected along the entire footprint, not merely at a short endpoint.
    const auto DryCorridor=[&](const FVector& Start,const FVector& Direction,double HoldSeconds,double& Required,int32& Samples,FString* Diagnostic=nullptr){
        const auto* Move=Walker->GetCharacterMovement();const auto* Capsule=Walker->GetCapsuleComponent();
        if(!Move||!Capsule){if(Diagnostic)*Diagnostic=TEXT("missing_real_capsule");return false;}
        const double Radius=Capsule->GetScaledCapsuleRadius(),Half=Capsule->GetScaledCapsuleHalfHeight();
        const double Speed=Move->GetMaxSpeed();
        if(!FMath::IsFinite(Speed)||Speed<=0.||Radius<=0.||Half<=0.){if(Diagnostic)*Diagnostic=TEXT("invalid_real_capsule_speed");return false;}
        // Two frame/input latencies plus physical braking/sampling margin.
        Required=Speed*HoldSeconds+FMath::Max(50.,Radius*1.5);
        Samples=FMath::Max(1,FMath::CeilToInt(Required/25.));
        const FVector Side(-Direction.Y,Direction.X,0);
        FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioDryFullCorridor),true);Params.AddIgnoredActor(Walker);
        const FCollisionShape Shape=FCollisionShape::MakeCapsule(float(Radius),float(Half));
        FVector Previous=FVector::ZeroVector;double PreviousFloor=0.;
        for(int32 I=0;I<=Samples;++I){
            const FVector XY=Start+Direction*(Required*double(I)/double(Samples));
            const auto RejectSample=[&](const TCHAR* Why,const UObject* Blocker=nullptr){if(Diagnostic)*Diagnostic=FString::Printf(TEXT("%s sample=%d/%d world_cm=%.3f,%.3f blocker=%s"),Why,I,Samples,XY.X,XY.Y,*GetPathNameSafe(Blocker));return false;};
            FVector N;const auto Contact=Site->SampleContact(XY,&N);
            if(!Contact.bValid||Contact.Water.Valid||N.Z<Move->GetWalkableFloorZ())return RejectSample(TEXT("contact_wet_or_grade"));
            for(double Sign:{-1.,1.}){
                const auto Edge=Site->SampleEnvironment(XY+Side*(Sign*Radius));
                if(!Edge.bValid||Edge.Water.Valid||FMath::Abs(Edge.FloorZ-Contact.FloorZ)>Move->MaxStepHeight)return RejectSample(TEXT("capsule_edge_water_or_step"));
            }
            if(I>0&&FMath::Abs(Contact.FloorZ-PreviousFloor)>Move->MaxStepHeight)return RejectSample(TEXT("successive_floor_step"));
            const double Grade=FMath::Sqrt(N.X*N.X+N.Y*N.Y)/FMath::Max(.01,N.Z);
            const double Lift=FMath::Min(double(Move->MaxStepHeight),FMath::Max(5.,Radius*Grade+2.));
            const FVector Centre(XY.X,XY.Y,Contact.FloorZ+Half+Lift);
            if(GetWorld()->OverlapBlockingTestByChannel(Centre,FQuat::Identity,ECC_Pawn,Shape,Params))return RejectSample(TEXT("capsule_overlap"));
            FHitResult Hit;
            if(I>0&&GetWorld()->SweepSingleByChannel(Hit,Previous,Centre,FQuat::Identity,ECC_Pawn,Shape,Params))return RejectSample(TEXT("capsule_sweep"),Hit.GetComponent());
            Previous=Centre;PreviousFloor=Contact.FloorZ;
        }
        return true;
    };
    // A real open-world walk, separate from the 32m station transect. All
    // post-commit movement is ordinary W input through the existing owner.
    if(WildwoodStudio::HanamiThe8FloorNative::Requested())
    {
        return StudioCoverageDispatch([&]() -> bool { // The8Floor
        using namespace WildwoodStudio::HanamiThe8FloorNative;
        // Disposable, explicit diagnostic camera and native ground seats. The
        // real Hanami terrain, lighting, canopy and foliage remain untouched.
        // No gameplay use, extra petal stock, population or wind changes.
        static int32 Variant=INDEX_NONE,Stage=0,Arm=0,Committed=0,Qualified=0,Held=0;
        static double FloorDeadline=0.,SeatDeadline=0.;
        static FVector2D AnchorM;
        static FPlacement Placement;
        static TWeakObjectPtr<UStaticMeshComponent> Specimen;
        static TWeakObjectPtr<ACameraActor> Camera;
        static TArray<TWeakObjectPtr<UTexture2D>> Textures;
        static FString Pending;
        static int64 PreviousBytes=-1;
        static uint64 RequestFrame=0;
        static bool ExactOne=false;
        static bool OwnMove=false;
        const bool Motion=FParse::Param(Args,TEXT("StudioHanamiThe8MotionWitness"));
        FString MotionArm;FParse::Value(Args,TEXT("StudioHanamiThe8MotionArm="),MotionArm);
        static FMotionControl MotionControl;static TOptional<FVector2D> PriorMotionWind;static TArray<double> MotionLight;
        const auto RestoreWind=[&](){if(PriorMotionWind.IsSet()){const auto Prior=PriorMotionWind.GetValue();Site->ApplyLocalWindEdit([&]{Site->WindVelocity=Prior;});PriorMotionWind.Reset();}};

        const auto Clean=[&](){
            Release(Specimen);MotionControl.Reset();MotionLight.Reset();
            for(auto& W:Textures)if(auto* T=W.Get())T->SetForceMipLevelsToBeResident(0.f);Textures.Reset();
            if(auto* C=Camera.Get()){PC->SetViewTarget(Walker);C->Destroy();}Camera.Reset();
            if(OwnMove){PC->SetIgnoreMoveInput(false);OwnMove=false;}
        };
        const auto Abort=[&](const TCHAR* Why){Clean();RestoreWind();UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_THE8_FLOOR_FAIL variant=%d stage=%d reason=%s"),Variant,Stage,Why);return Fail(Why);};
        FString PrivateDir;
        if(!Scope(*Site,PrivateDir)||!Session->Preferences.IsValid())return Abort(TEXT("exact private V7 ground fixture scope unavailable"));
        if(!FloorDeadline){
            int32 RequestedVariant=INDEX_NONE;
            ExactOne=FParse::Value(Args,TEXT("StudioHanamiThe8FloorVariant="),RequestedVariant);
            if((ExactOne&&!Source(RequestedVariant))||(!ExactOne&&FParse::Param(Args,TEXT("StudioHanamiThe8FloorVariant")))||
                ((ExactOne&&RequestedVariant==0)!=FParse::Param(Args,TEXT("StudioHanamiThe8GrassACorrection")))||!VerifyPrivateAssets(*Site))return Abort(TEXT("exact donor closure/private variant admission failed"));
            if(Motion){
                if(ExactOne||GetWorld()->GetNetMode()!=NM_Standalone)return Abort(TEXT("exact B/C motion cohort required"));
                PriorMotionWind=Site->WindVelocity;const auto Wind=FMotionControl::RequestedWind(MotionArm);Site->ApplyLocalWindEdit([&]{Site->WindVelocity=Wind;});
            }
            Variant=ExactOne?RequestedVariant:1;FloorDeadline=Now+780.;PC->SetIgnoreMoveInput(true);OwnMove=true;
        }
        if(Now>FloorDeadline)return Abort(TEXT("bounded V7 floor fixture deadline"));
        if(!Pending.IsEmpty()){
            const int64 Bytes=IFileManager::Get().FileSize(*Pending);
            if(Bytes<=8192||Bytes!=PreviousBytes||GFrameCounter<=RequestFrame){PreviousBytes=Bytes;return true;}
            if(Motion){
                if(!Specimen.IsValid()||!MotionControl.Observe(*Site,*Specimen.Get(),Placement,MotionArm,false))return Abort(TEXT("actual committed source/physical wind changed"));
                FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);auto* C=Camera.Get();
                if(!C||PC->GetViewTarget()!=C||!Eye.Equals(Placement.Eye,.1)||!View.Equals(C->GetActorRotation(),.02))return Abort(TEXT("actual committed motion camera changed"));
                TArray<double> Current;if(!Site->StudioMacroLighting(Current)||Current.Num()!=MotionLight.Num())return Abort(TEXT("actual committed motion lighting unavailable"));
                for(int32 I=0;I<Current.Num();++I)if(!FMath::IsNearlyEqual(Current[I],MotionLight[I],.01))return Abort(TEXT("actual committed motion lighting changed"));
            }
            ++Committed;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_THE8_FLOOR_COMPLETE variant=%d arm=%d request_frame=%llu complete_frame=%llu bytes=%lld"),Variant,Arm,RequestFrame,uint64(GFrameCounter),Bytes);
            Pending.Empty();PreviousBytes=-1;
            if(Motion){
                if(++Arm<8){ReviewAt=Now+.35;return true;}
                ++Qualified;Clean();if(Variant>=2){RestoreWind();UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_THE8_MOTION_END qualified=%d held=%d frames=%d static_stock=0 optical_pending=1 amplitude_si_calibrated=0 release=0"),Qualified,Held,Committed);FPlatformMisc::RequestExitWithStatus(false,Held?1:0);return false;}
                ++Variant;Stage=0;Arm=0;PC->SetIgnoreMoveInput(true);OwnMove=true;ReviewAt=Now+.3;return true;
            }
            if(Arm==0){
                Specimen=Make(*Site,Placement);if(!Specimen.IsValid())return Abort(TEXT("actual registered native fixture source unavailable"));
                Arm=1;ReviewAt=Now+1.;return true;
            }
            ++Qualified;Clean();if(ExactOne||Variant>=7){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_THE8_FLOOR_END qualified=%d held=%d frames=%d actual_world_geometry=1 static_only=1 wpo=0 cohort_stock=0 release=0"),Qualified,Held,Committed);FPlatformMisc::RequestExitWithStatus(false,Held?1:0);return false;}
            ++Variant;Stage=0;Arm=0;PC->SetIgnoreMoveInput(true);OwnMove=true;ReviewAt=Now+.3;return true;
        }
        if(Stage==0){
            FVector Seat;if(!Site->StudioHanamiThe8Anchor(Variant,AnchorM)||!Site->StudioCoverageSeat(AnchorM,Walker,Seat)||!Walker->TeleportTo(Seat,FRotator::ZeroRotator,false,false))return Abort(TEXT("actual mapped candidate region cannot seat observer"));
            Walker->GetCharacterMovement()->StopMovementImmediately();
            Stage=1;SeatDeadline=Now+85.;ReviewAt=Now+1.;return true;
        }
        if(Stage==1){
            if(Now>SeatDeadline){
                ++Held;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_THE8_FLOOR_HELD variant=%d reason=no_actual_uneven_dry_clear_site"),Variant);
                Clean();if(Motion){RestoreWind();return Abort(TEXT("actual B/C motion seat missing"));}if(ExactOne||Variant>=7){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_THE8_FLOOR_END qualified=%d held=%d frames=%d actual_world_geometry=1 static_only=1 wpo=0 cohort_stock=0 release=0"),Qualified,Held,Committed);FPlatformMisc::RequestExitWithStatus(false,1);return false;}
                ++Variant;Stage=0;Arm=0;PC->SetIgnoreMoveInput(true);OwnMove=true;ReviewAt=Now+.3;return true;
            }
            int32 Near=0,Canopy=0;if(!Site->StudioCoverageResident(AnchorM,Near,Canopy,false)||!Site->StudioHanamiThe8Placement(Variant,AnchorM,Walker,Placement)){ReviewAt=Now+1.;return true;}
            const auto* S=Source(Variant);auto* Mesh=LoadObject<UStaticMesh>(nullptr,S->Mesh);auto* Mat=Mesh?Mesh->GetMaterial(0):nullptr;
            if(!Mesh||!Mat||Mat->GetPathName()!=S->Material)return Abort(TEXT("actual source material residency unavailable"));
            TArray<UTexture*> Used;Mat->GetUsedTextures(Used);for(auto* U:Used)if(auto* T=Cast<UTexture2D>(U)){T->SetForceMipLevelsToBeResident(300.f);Textures.AddUnique(T);}
            if(Textures.IsEmpty())return Abort(TEXT("no actual native source textures"));
            auto* C=GetWorld()->SpawnActor<ACameraActor>();if(!C)return Abort(TEXT("actual diagnostic camera unavailable"));Camera=C;
            C->SetActorLocationAndRotation(Placement.Eye,(Placement.LookAt-Placement.Eye).Rotation());C->GetCameraComponent()->SetFieldOfView(45.f);PC->SetViewTarget(C);
            Stage=2;Arm=0;ReviewAt=Now+1.5;return true;
        }
        if(Stage!=2||!Camera.IsValid())return Abort(TEXT("invalid camera fixture state"));
        for(const auto& W:Textures){auto* T=W.Get();if(!T||T->IsCompiling()||T->IsDefaultTexture()||!T->IsFullyStreamedIn()||T->GetNumResidentMips()<=0)return true;}
        if(!Site->StudioGroundTextureReadback(TEXT("HanamiThe8Floor"),false)||!CaptureReady.Poll(FString::Printf(TEXT("HanamiThe8Floor%dArm%d"),Variant,Arm)))return true;
        FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);auto* C=Camera.Get();
        if(PC->GetViewTarget()!=C||!Eye.Equals(Placement.Eye,.1)||!View.Equals(C->GetActorRotation(),.02))return Abort(TEXT("actual same camera changed"));
        FVector2D Pixel;if(!PC->ProjectWorldLocationToScreen(Placement.LookAt,Pixel))return Abort(TEXT("native target projection unavailable"));
        if(Motion){
            if(!Specimen.IsValid()){
                Specimen=Make(*Site,Placement);if(!Specimen.IsValid()||!MotionControl.Observe(*Site,*Specimen.Get(),Placement,MotionArm,true))return Abort(TEXT("exact actual motion source and direction binding failed"));
                ReviewAt=Now+1.5;return true;
            }
            if(!MotionControl.Observe(*Site,*Specimen.Get(),Placement,MotionArm,false))return Abort(TEXT("actual motion source/physical direction changed"));
        }else if(Arm==1&&(!Specimen.IsValid()||!Read(*Specimen.Get(),Placement)))return Abort(TEXT("native source transform/contact readback changed"));
        TArray<double> Light;if(!Site->StudioMacroLighting(Light)||Light.Num()!=11)return Abort(TEXT("actual Hanami light readback unavailable"));
        if(Motion){
            if(MotionLight.IsEmpty())MotionLight=Light;
            if(Light.Num()!=MotionLight.Num())return Abort(TEXT("actual motion light cardinality"));
            for(int32 I=0;I<Light.Num();++I)if(!FMath::IsNearlyEqual(Light[I],MotionLight[I],.01))return Abort(TEXT("actual motion light changed"));
            FVector2D RootPixel,TipPixel;if(!PC->ProjectWorldLocationToScreen(Placement.Floor,RootPixel)||!PC->ProjectWorldLocationToScreen(Placement.ActualPose.TransformPosition(FVector(0,0,Source(Variant)->Max.Z)),TipPixel))return Abort(TEXT("actual source root/tip projection unavailable"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_THE8_MOTION_FRAME variant=%d arm=%s seq=%d clock=%.6f eye=%.6f,%.6f,%.6f aim=%.6f,%.6f,%.6f source_root_pixel=%.4f,%.4f source_tip_pixel=%.4f,%.4f wpo=1 amplitude_si_calibrated=0"),Variant,*MotionArm,Arm,GetWorld()->GetTimeSeconds(),Eye.X,Eye.Y,Eye.Z,View.Pitch,View.Yaw,View.Roll,RootPixel.X,RootPixel.Y,TipPixel.X,TipPixel.Y);
        }
        if(!Motion)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_THE8_FLOOR_FRAME variant=%d arm=%d eye=%.6f,%.6f,%.6f aim=%.6f,%.6f,%.6f fov=45 root_pixel=%.4f,%.4f light=%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f textures=%d native_static=1"),Variant,Arm,Eye.X,Eye.Y,Eye.Z,View.Pitch,View.Yaw,View.Roll,Pixel.X,Pixel.Y,Light[0],Light[1],Light[2],Light[3],Light[4],Light[5],Light[6],Light[7],Light[8],Light[9],Light[10],Textures.Num());
        Pending=FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Motion?FString::Printf(TEXT("StudioHanamiThe8Motion-%d-%d.png"),Variant,Arm):FString::Printf(TEXT("StudioHanamiThe8Floor-%d-%d.png"),Variant,Arm));
        if(IFileManager::Get().FileExists(*Pending))return Abort(TEXT("fresh native raster required"));
        RequestFrame=GFrameCounter;PreviousBytes=-1;FScreenshotRequest::RequestScreenshot(Pending,false,false);
        if(!FScreenshotRequest::IsScreenshotRequested())return Abort(TEXT("native screenshot request unavailable"));
        ReviewAt=Now+.5;return true;
    
        });
    }
    if(FParse::Param(Args,TEXT("StudioWaterClearFilmSightline")))
    {
        return StudioCoverageDispatch([&]() -> bool { // WaterClearFilm
        using namespace WildwoodStudio::ClearFilmNativeSightline;
        static TArray<FView> Sightlines;static int32 SightIndex=0,SightStage=0;static double SightDeadline=0.;
        static TWeakObjectPtr<ACameraActor> SightCamera;static FString SightPending;static int64 SightBytes=-1;static uint64 SightRequest=0;
        static bool SightInput=false;
        const auto CleanSight=[&](){
            if(auto* C=SightCamera.Get()){PC->SetViewTarget(Walker);C->Destroy();}
            SightCamera.Reset();if(SightInput){PC->SetIgnoreMoveInput(false);SightInput=false;}
        };
        const auto HoldSight=[&](const TCHAR* Why){CleanSight();UE_LOG(LogTemp,Error,TEXT("STUDIO_CLEAR_FILM_SIGHTLINE_HOLD index=%d stage=%d reason=%s"),SightIndex,SightStage,Why);return Fail(Why);};
        if(!Scope(*Site)||MatchedMaterial||WeightDebug||GroundMacro||Temporal1600||DirectKeyStudy)return HoldSight(TEXT("invalid private Rosewater optical scope"));
        if(!SightDeadline){
            SightDeadline=Now+360.;if(!Plan(*Site,Sightlines)||Sightlines.Num()!=3)return HoldSight(TEXT("incomplete real shallow/deep sightline geometry"));
            PC->SetIgnoreMoveInput(true);SightInput=true;
        }
        if(Now>SightDeadline)return HoldSight(TEXT("bounded actual Rosewater optical deadline"));
        const auto& V=Sightlines[SightIndex];const auto Label=FString::Printf(TEXT("CoverageClearFilmSightline%d"),SightIndex);
        const auto SightView=[&](){const auto* C=SightCamera.Get();FVector Eye;FRotator Aim;PC->GetPlayerViewPoint(Eye,Aim);
            return C&&PC->GetViewTarget()==C&&Eye.Equals(V.Eye,.1)&&Aim.Equals((V.Surface-V.Eye).Rotation(),.02)&&FMath::IsNearlyEqual(C->GetCameraComponent()->FieldOfView,60.f);};
        if(!SightPending.IsEmpty()){
            const int64 Bytes=IFileManager::Get().FileSize(*SightPending);
            if(Bytes<=8192||Bytes!=SightBytes||GFrameCounter<=SightRequest){SightBytes=Bytes;return true;}
            if(!SightView())return HoldSight(TEXT("actual fixed optical view changed while screenshot completed"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CLEAR_FILM_SIGHTLINE_COMPLETE index=%d request_frame=%llu complete_frame=%llu bytes=%lld"),SightIndex,SightRequest,uint64(GFrameCounter),Bytes);
            SightPending.Empty();SightBytes=-1;PC->SetViewTarget(Walker);if(auto* C=SightCamera.Get())C->Destroy();SightCamera.Reset();
            if(++SightIndex==3){CleanSight();UE_LOG(LogTemp,Display,TEXT("STUDIO_CLEAR_FILM_SIGHTLINE_END frames=3 actual_geometry=1 raster_review_pending=1 release=0"));FPlatformMisc::RequestExit(false);return false;}
            SightStage=0;ReviewAt=Now+.3;return true;
        }
        if(SightStage==0){
            FVector Seat;
            if(!Site->StudioCoverageSeat(FVector2D(V.Source.Seat.X,V.Source.Seat.Y),Walker,Seat)||FVector::Dist(Seat,V.Seat+FVector(0,0,112))>1.5||
               !Walker->TeleportTo(Seat,FRotator::ZeroRotator,false,false))return HoldSight(TEXT("actual exact dry optical seat unavailable"));
            Walker->GetCharacterMovement()->StopMovementImmediately();SightStage=1;ReviewAt=Now+1.;return true;
        }
        if(SightStage==1){
            int32 Near=0,Far=0;if(!Site->StudioCoverageResident(FVector2D(V.Source.Seat.X,V.Source.Seat.Y),Near,Far,false))return true;
            // Actual view target is at measured eye, not the player rig's 30cm lead.
            auto* C=GetWorld()->SpawnActor<ACameraActor>();if(!C)return HoldSight(TEXT("actual main viewport camera unavailable"));
            SightCamera=C;C->SetActorLocationAndRotation(V.Eye,(V.Surface-V.Eye).Rotation());C->GetCameraComponent()->SetFieldOfView(60.f);
            PC->SetViewTarget(C);SightStage=2;ReviewAt=Now+1.;return true;
        }
        if(SightStage!=2||!SightCamera.IsValid())return HoldSight(TEXT("invalid optical camera state"));
        if(!SightView()||!Site->StudioGroundTextureReadback(Label,false)||!CaptureReady.Poll(Label))return true;
        if(!Validate(*Site,*Walker,V,SightIndex)||!Site->StudioGroundTextureReadback(Label,true))return HoldSight(TEXT("actual terrain, wet triangle, refracted collision or optical readiness refused"));
        FVector Eye;FRotator Aim;PC->GetPlayerViewPoint(Eye,Aim);FVector2D Pixel;
        if(!PC->ProjectWorldLocationToScreen(V.Surface,Pixel))return HoldSight(TEXT("actual water intersection projection unavailable"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CLEAR_FILM_SIGHTLINE_FRAME index=%d frame=%llu eye=%.6f,%.6f,%.6f aim=%.6f,%.6f,%.6f fov=60 surface_pixel=%.4f,%.4f"),SightIndex,uint64(GFrameCounter),Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,Pixel.X,Pixel.Y);
        SightPending=FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("StudioClearFilmSightline%d.png"),SightIndex);
        if(IFileManager::Get().FileExists(*SightPending))return HoldSight(TEXT("fresh actual optical raster required"));
        SightRequest=GFrameCounter;SightBytes=-1;FScreenshotRequest::RequestScreenshot(SightPending,false,false);
        if(!FScreenshotRequest::IsScreenshotRequested())return HoldSight(TEXT("actual optical screenshot request refused"));
        ReviewAt=Now+.5;return true;
    
        });
    }
    if(WildwoodStudio::HanamiCloverSiteSurveyRequested()){
        if(!WildwoodStudio::HanamiCloverSiteSurveyScope()||MatchedMaterial||WeightDebug||GroundMacro||Temporal1600)return Fail(TEXT("invalid isolated clover site survey scope"));
        return StudioCloverPositiveSiteStep(*this,PC,Walker,Site,Now,Fail,GameKey,Grounded,DryCorridor);
    }
    if(WildwoodStudio::MappedWaveNative::Requested()){
        return StudioCoverageDispatch([&]() -> bool { // MappedWave
        namespace WMapped=WildwoodStudio::MappedWaveNative;
        static int32 WaveStage=0,WaveShots=0,WaveBaseline=0;
        static double WaveDeadline=0.,WaveNext=0.,WaveEpoch=-1.;
        static uint64 WaveRequestFrame=0;static WMapped::FSeriesCapture WaveCapture;
        static FString WavePending,WaveMaskPending,WavePreviousBuffer;static TWeakObjectPtr<ACameraActor> WaveCamera;
        static uint64 WaveMaskFrame=0;static int64 WaveMaskBytes=-1;
        static bool WaveMoveLease=false,WaveBufferLease=false,WaveAvatarLease=false,WaveAvatarWasHidden=false;
        static TWeakObjectPtr<AActor> WaveAvatar;static FVector2D WaveWetPolygons[3][4];
        auto* WaveViewport=GetWorld()->GetGameViewport();auto* WaveBuffer=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
        const auto WaveClean=[&](){
            WaveCapture.Cancel();
            if(WaveBufferLease&&WaveViewport&&WaveBuffer){WaveBuffer->Set(*WavePreviousBuffer,ECVF_SetByCode);WaveViewport->SetViewMode(VMI_Lit);WaveBufferLease=false;}
            if(WaveMoveLease){PC->SetIgnoreMoveInput(false);WaveMoveLease=false;}
            if(WaveAvatarLease){if(auto* A=WaveAvatar.Get()){A->SetActorHiddenInGame(WaveAvatarWasHidden);UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_AVATAR_RESTORE hidden=%d expected=%d actual_owner_only=1 release=0"),int32(A->IsHidden()),int32(WaveAvatarWasHidden));}WaveAvatar.Reset();WaveAvatarLease=false;}
            WildwoodStudio::CanonicalTransport::Clear();
            if(auto* C=WaveCamera.Get()){PC->SetViewTarget(Walker);C->Destroy();WaveCamera.Reset();}
        };
        const auto WaveHold=[&](const TCHAR* Why){WaveClean();return Fail(Why);};
        if(!WMapped::Scope(GetWorld(),Site->HasAuthority())||!WMapped::Prepared(GetWorld())||MatchedMaterial||WeightDebug||GroundMacro||Temporal1600||DirectKeyStudy||!WaveViewport||!WaveBuffer)
            return WaveHold(TEXT("mapped GPU wave disposable scope or actual source plan missing"));
        const auto& Plan=WMapped::State;
        if(!WaveDeadline)WaveDeadline=Now+240.;
        if(Now>WaveDeadline)return WaveHold(TEXT("mapped GPU wave bounded actual phase deadline"));
        const FVector LocalEye=Site->GetActorTransform().InverseTransformPosition(Plan.Eye)*.01;
        const FVector2D LocalSeat(LocalEye.X,LocalEye.Y);
        const auto* WaveClock=GetWorld()->GetGameState();const double Server=WaveClock?WaveClock->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
        FString WaveSelector;if(!FParse::Value(Args,TEXT("StudioHanamiPreview02MappedWaveBuffer="),WaveSelector)||
            (WaveSelector!=TEXT("Lit")&&WaveSelector!=TEXT("WorldNormal")&&WaveSelector!=TEXT("Roughness")))return WaveHold(TEXT("invalid mapped actual buffer"));
        if(WaveStage==0){
            FVector Seat;
            if(!Site->StudioCoverageSeat(LocalSeat,Walker,Seat)||!Walker->TeleportTo(Seat,FRotator::ZeroRotator,false,false))return WaveHold(TEXT("mapped wave physical dry seat unavailable"));
            PC->SetIgnoreMoveInput(true);WaveMoveLease=true;Walker->GetCharacterMovement()->StopMovementImmediately();WaveStage=1;return true;
        }
        if(WaveStage==1){
            int32 Near=0,Far=0;
            if(!Grounded()||!Site->StudioCoverageResident(LocalSeat,Near,Far,true)||Walker->GetVelocity().Size2D()>5.)return true;
            FCoastalWater DryContact{};double NativeBed=0.;
            if(!Site->StudioGround(Plan.Eye,NativeBed,&DryContact,nullptr)||DryContact.Valid||
                FMath::Abs(NativeBed-(LocalEye.Z-1.65)*100.)>1.5)return WaveHold(TEXT("mapped wave actual dry camera floor changed"));
            for(int32 I=0;I<3;++I){
                const FVector P=Plan.Stations[I];const auto L=Site->GetActorTransform().InverseTransformPosition(P)*.01;
                AIsland::FStudioCoveragePoint Proof;Proof.LocalM=FVector2D(L.X,L.Y);Proof.World=P;
                const FString Label=FString::Printf(TEXT("MappedWaveStation%d"),I);
                if(!Site->StudioHydraulicWaterWitness(Proof,*Label))return WaveHold(TEXT("mapped wave registered wet geometry rejected"));
                for(double DX:{-150.,0.,150.})for(double DY:{-150.,0.,150.}){
                    const FVector Q=P+FVector(DX,DY,0.);FCoastalWater Wet{};double Bed=0.;
                    if(!Site->StudioGround(Q,Bed,&Wet,nullptr)||!Wet.Valid||!Wet.IsCreek||Wet.HasSwell||Wet.MeanDepth<25.||FMath::Abs(Wet.SurfaceZ-P.Z)>1.5)
                        return WaveHold(TEXT("mapped wave exact three metre actual water patch refused"));
                    FHitResult PatchOcclusion;FCollisionQueryParams PatchParams(SCENE_QUERY_STAT(MappedWavePatchSight),true,Walker);
                    const FVector PatchTarget=Q+FVector(0.,0.,7.);
                    if(GetWorld()->LineTraceSingleByChannel(PatchOcclusion,Plan.Eye,PatchTarget,ECC_Visibility,PatchParams)&&FVector::Dist(PatchOcclusion.ImpactPoint,PatchTarget)>5.)
                        return WaveHold(TEXT("mapped wave native wet polygon visibility blocked"));
                }
                FHitResult Occlusion;FCollisionQueryParams Params(SCENE_QUERY_STAT(MappedWaveSight),true,Walker);
                const FVector Target=P+FVector(0.,0.,7.);
                if(GetWorld()->LineTraceSingleByChannel(Occlusion,Plan.Eye,Target,ECC_Visibility,Params)&&FVector::Dist(Occlusion.ImpactPoint,Target)>5.)
                    return WaveHold(TEXT("mapped wave actual station occluded"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_WET station=%d xyz_cm=%.6f,%.6f,%.6f support_samples=9 native_water=1 actual_sections=1 clear_sight=1 release=0"),I,P.X,P.Y,P.Z);
            }
            auto* C=GetWorld()->SpawnActor<ACameraActor>();if(!C)return WaveHold(TEXT("mapped actual camera refused"));
            WaveCamera=C;C->SetActorLocationAndRotation(Plan.Eye,(Plan.Center-Plan.Eye).Rotation());C->GetCameraComponent()->SetFieldOfView(60.f);PC->SetViewTarget(C);WildwoodStudio::CanonicalTransport::Bind(*PC,*C);
            // The camera is above the same physical pawn whose collision was intentionally ignored.
            // Exclude only its actual own body/wardrobe from this diagnostic, never world foliage.
            WaveAvatar=Walker;WaveAvatarWasHidden=Walker->IsHidden();WaveAvatarLease=true;Walker->SetActorHiddenInGame(true);
            if(!Walker->IsHidden())return WaveHold(TEXT("mapped wave diagnostic owner avatar exclusion failed"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_AVATAR_EXCLUDE pawn=%s prior_hidden=%d actual_hidden=1 actual_owner_only=1 physical_seat_unchanged=1 release=0"),*Walker->GetName(),int32(WaveAvatarWasHidden));
            WavePreviousBuffer=WaveBuffer->GetString();WaveBufferLease=true;
            if(WaveSelector==TEXT("Lit"))WaveViewport->SetViewMode(VMI_Lit);
            else{WaveBuffer->Set(*WaveSelector,ECVF_SetByCode);WaveViewport->SetViewMode(VMI_VisualizeBuffer);}
            WaveStage=2;return true;
        }
        if(!WaveCamera.IsValid()||PC->GetViewTarget()!=WaveCamera.Get())return WaveHold(TEXT("mapped wave main view ownership lost"));
        if(!WaveAvatarLease||WaveAvatar.Get()!=Walker||!Walker->IsHidden())return WaveHold(TEXT("mapped wave actual diagnostic avatar exclusion lost"));
        FVector WaveEye;FRotator WaveAim;PC->GetPlayerViewPoint(WaveEye,WaveAim);
        if(FVector::Dist(WaveEye,Plan.Eye)>.5||!WaveAim.Equals((Plan.Center-Plan.Eye).Rotation(),.03)||!PC->PlayerCameraManager||FMath::Abs(PC->PlayerCameraManager->GetFOVAngle()-60.f)>.03)return true;
        if(WaveStage==2){
            if(!CaptureReady.Poll(TEXT("MappedWaveGround"))||!Site->StudioGroundTextureReadback(TEXT("MappedWaveGround"),true))return true;
            for(int32 I=0;I<3;++I){
                auto& Poly=WaveWetPolygons[I];const FVector P=Plan.Stations[I]+FVector(0.,0.,7.);
                const FVector Corners[4]={P+FVector(-150.,-150.,0.),P+FVector(150.,-150.,0.),P+FVector(150.,150.,0.),P+FVector(-150.,150.,0.)};
                for(int32 K=0;K<4;++K)if(!PC->ProjectWorldLocationToScreen(Corners[K],Poly[K])||
                    Poly[K].X<8.||Poly[K].Y<8.||Poly[K].X>1272.||Poly[K].Y>712.)return WaveHold(TEXT("mapped wave actual wet polygon outside viewport"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_WET_POLYGON station=%d pixels=%.6f,%.6f;%.6f,%.6f;%.6f,%.6f;%.6f,%.6f actual_camera=1 actual_water_patch=1 release=0"),
                    I,Poly[0].X,Poly[0].Y,Poly[1].X,Poly[1].Y,Poly[2].X,Poly[2].Y,Poly[3].X,Poly[3].Y);
            }
            WaveBuffer->Set(TEXT("ShadingModel"),ECVF_SetByCode);WaveViewport->SetViewMode(VMI_VisualizeBuffer);WaveStage=5;return true;
        }
        if(WaveStage==5||WaveStage==6){
            const bool StartMask=WaveStage==5;
            const auto* Show=WaveViewport->GetEngineShowFlags();
            if(!Show||!Show->VisualizeBuffer||WaveViewport->GetCurrentBufferVisualizationMode()!=FName(TEXT("ShadingModel")))return true;
            if(WaveMaskPending.IsEmpty()){
                WaveMaskPending=FPaths::ProjectSavedDir()/TEXT("Screenshots")/(StartMask?TEXT("MappedWaveMaskStart.png"):TEXT("MappedWaveMaskEnd.png"));
                if(IFileManager::Get().FileExists(*WaveMaskPending))return WaveHold(TEXT("mapped wave fresh actual water mask required"));
                WaveMaskFrame=GFrameCounter;WaveMaskBytes=-1;FScreenshotRequest::RequestScreenshot(WaveMaskPending,false,false);
                if(!FScreenshotRequest::IsScreenshotRequested())return WaveHold(TEXT("mapped wave native water class mask request refused"));
                return true;
            }
            const int64 ActualBytes=IFileManager::Get().FileSize(*WaveMaskPending);
            if(FScreenshotRequest::IsScreenshotRequested()||ActualBytes<=0||ActualBytes!=WaveMaskBytes){WaveMaskBytes=ActualBytes;return true;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_MASK stage=%s clock=%.6f request_frame=%llu complete_frame=%llu bytes=%lld selector=ShadingModel actual_view=1"),
                StartMask?TEXT("Start"):TEXT("End"),Server,WaveMaskFrame,uint64(GFrameCounter),ActualBytes);
            if(StartMask&&!WMapped::ValidateStartMask(WaveMaskPending,WaveWetPolygons))return WaveHold(TEXT("mapped wave actual start mask lacks stable water-class interior"));
            WaveMaskPending.Empty();
            if(StartMask){
                if(WaveSelector==TEXT("Lit"))WaveViewport->SetViewMode(VMI_Lit);
                else{WaveBuffer->Set(*WaveSelector,ECVF_SetByCode);WaveViewport->SetViewMode(VMI_VisualizeBuffer);}
                WMapped::State.Enabled=true;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_ENABLE clock=%.6f actual_dry_camera=1 actual_world_owner=1 fixed_geometry=1 release=0"),Server);
                WaveStage=3;return true;
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_PASS shots=%d baseline=%d clock=%.6f actual_station_series=1 actual_gpu_mid=1 actual_water_masks=2 actual_visual_acceptance=0 new_long_claim=0 new_geo_claim=0 owner=0 release=0"),WaveShots,WaveBaseline,Server);
            WaveClean();FPlatformMisc::RequestExit(false);return false;
        }
        if(!WavePending.IsEmpty()){
            WMapped::FSeriesCapture::FComplete Captured;const auto CaptureStatus=WaveCapture.Poll(Captured);
            if(CaptureStatus==WMapped::FSeriesCapture::EPoll::Failed)return WaveHold(TEXT("mapped wave exact asynchronous raster write refused"));
            if(CaptureStatus==WMapped::FSeriesCapture::EPoll::Pending)return true;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_FRAME_COMPLETE index=%d request_frame=%llu complete_frame=%llu bytes=%lld clock=%.6f write_retired_frame=%llu capture_wall_ms=%.6f encode_wall_ms=%.6f actual_capture_clock=1"),WaveShots-1,WaveRequestFrame,Captured.Frame,Captured.Bytes,Captured.Clock,uint64(GFrameCounter),Captured.CaptureWallMs,Captured.EncodeWallMs);
            WavePending.Empty();
        }
        const double Spin=WMapped::Spinup(Server);
        if(WaveStage==3){
            if(Spin>63.)return WaveHold(TEXT("mapped wave actual relative spinup or quiet baseline missed"));
            if(Spin<57.)return true;
            if(WaveBaseline==0&&!Site->StudioGroundTextureReadback(TEXT("MappedWaveReady"),true))return true;
            for(const auto& Station:Plan.Stations)if(FMath::Abs(Site->GustAt(Station,Server))>.000001)
                return WaveHold(TEXT("mapped wave pre-arm actual quiet owner violated"));
            if(WaveBaseline>=8&&Spin>=60.){
                if(!Site->StudioGroundTextureReadback(TEXT("MappedWaveReady"),true)||!WildwoodStudio::GustFrontWitness::Arm(GetWorld(),Site->HasAuthority(),Server)||
                   !Site->StudioGroundTextureReadback(TEXT("WaterGustSeriesBegin"),true))return WaveHold(TEXT("mapped wave actual GPU owner/relative wind arm refused"));
                WaveEpoch=Server;WaveStage=4;
            }
        }
        if(WaveEpoch>=0.&&Server>=WaveEpoch+24.){
            if(!Site->StudioGroundTextureReadback(TEXT("WaterGustSeriesEnd"),true)||WaveShots<48||WaveBaseline<8)return WaveHold(TEXT("mapped wave actual full raster/owner station series incomplete"));
            WaveBuffer->Set(TEXT("ShadingModel"),ECVF_SetByCode);WaveViewport->SetViewMode(VMI_VisualizeBuffer);WaveStage=6;return true;
        }
        if(WaveShots>=160)return WaveHold(TEXT("mapped wave bounded actual screenshot roster exceeded"));
        if(Server<WaveNext)return true;
        if(WaveStage==3&&Spin<57.)return true;
        // Native viewport's actual projected wet stations; no inferred screen mask.
        FVector2D Px[3];for(int32 I=0;I<3;++I)if(!PC->ProjectWorldLocationToScreen(Plan.Stations[I]+FVector(0.,0.,7.),Px[I])||Px[I].X<8.||Px[I].Y<8.||Px[I].X>1272.||Px[I].Y>712.)return WaveHold(TEXT("mapped wave actual wet patch projection outside main viewport"));
        const bool Lit=WaveSelector==TEXT("Lit");
        const auto* WaveFlags=WaveViewport->GetEngineShowFlags();
        if(!WaveFlags||(Lit&&(WaveViewport->ViewModeIndex!=VMI_Lit||WaveFlags->VisualizeBuffer))||
           (!Lit&&(WaveViewport->ViewModeIndex!=VMI_VisualizeBuffer||!WaveFlags->VisualizeBuffer||WaveViewport->GetCurrentBufferVisualizationMode()!=FName(*WaveSelector))))return WaveHold(TEXT("mapped wave actual requested buffer not bound"));
        if(Lit){
            WildwoodStudio::CanonicalTransport::FObserved WaveRender;
            if(!WildwoodStudio::CanonicalTransport::Read(GFrameCounter,WaveEye,WaveAim.Vector(),60.,WaveRender))return true;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_FIXED_LIT index=%d render_frame=%llu request_frame=%llu ev=%.6f actual_main_view=1"),WaveShots,WaveRender.Frame,uint64(GFrameCounter),WaveRender.EV);
        }
        WavePending=FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("MappedWave%03d.png"),WaveShots);
        if(IFileManager::Get().FileExists(*WavePending))return WaveHold(TEXT("mapped wave fresh actual raster required"));
        WaveRequestFrame=GFrameCounter;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_FRAME index=%d frame=%llu clock=%.6f relative=%.6f baseline=%d buffer=%s eye_cm=%.6f,%.6f,%.6f aim=%.6f,%.6f,%.6f fov=60 station_pixels=%.4f,%.4f;%.4f,%.4f;%.4f,%.4f"),
            WaveShots,WaveRequestFrame,Server,WaveEpoch>=0.?Server-WaveEpoch:Spin-60.,int32(WaveStage==3),*WaveSelector,WaveEye.X,WaveEye.Y,WaveEye.Z,WaveAim.Pitch,WaveAim.Yaw,WaveAim.Roll,Px[0].X,Px[0].Y,Px[1].X,Px[1].Y,Px[2].X,Px[2].Y);
        if(!WaveCapture.Begin(*GetWorld(),WavePending,WaveShots,WaveRequestFrame,Server))return WaveHold(TEXT("mapped wave actual asynchronous screenshot refused"));
        ++WaveShots;if(WaveStage==3)++WaveBaseline;WaveNext=Server+.2;return true;
    
        });
    }
    const auto PreviewGroupPhase=WildwoodStudio::HanamiPreview02GroupPhase();
    if(PreviewGroupPhase==WildwoodStudio::HanamiPreview02::GroupPhase::Long&&FParse::Param(Args,TEXT("StudioHanamiPreview02ColdStartWitness"))){
        // Both matched cold-start arms begin from the real spawn and
        // identical curtain. Do not teleport to the route before all
        // native arrival tiles, renderer readiness and HUD reveal.
        static double ColdStartDeadline=Now+180.;
        int32 ColdNear=0,ColdCanopy=0;
        if(StudioCurtainActive||!Site->StudioArrivalResident(ColdNear,ColdCanopy))
            return Now<ColdStartDeadline?true:Fail(TEXT("actual grouped cold-start curtain did not settle"));
    }
    if(PreviewGroupPhase!=WildwoodStudio::HanamiPreview02::GroupPhase::None&&!WildwoodStudio::HanamiPreview02StartGrouped(GFrameCounter))return Fail(TEXT("grouped native fixture owner refused"));
    if(PreviewGroupPhase!=WildwoodStudio::HanamiPreview02::GroupPhase::None&&PreviewGroupPhase!=WildwoodStudio::HanamiPreview02::GroupPhase::Geography){
        if(PreviewGroupPhase==WildwoodStudio::HanamiPreview02::GroupPhase::Long)
            return StudioMixedHanamiWalkStep(*this,Args,PC,Walker,Site,Now,true,false,true,Fail,GameKey,Grounded,DryCorridor,1);
        if(PreviewGroupPhase==WildwoodStudio::HanamiPreview02::GroupPhase::Forest)
            return StudioMixedHanamiWalkStep(*this,Args,PC,Walker,Site,Now,true,true,false,Fail,GameKey,Grounded,DryCorridor,2);
        if(PreviewGroupPhase==WildwoodStudio::HanamiPreview02::GroupPhase::Field)
            return StudioMixedHanamiWalkStep(*this,Args,PC,Walker,Site,Now,true,true,false,Fail,GameKey,Grounded,DryCorridor,3);
        return Fail(TEXT("unexpected grouped terminal stage tick"));
    }
    if(FParse::Param(Args,TEXT("StudioMixedForestWalk"))||FParse::Param(Args,TEXT("StudioHanamiWalk")))
    {
        const bool Hanami=WildwoodStudio::HanamiYoshinoCommandScope();
        const bool PrimaryDepth=WildwoodStudio::HanamiPreview02SurveyScope()||FParse::Param(Args,TEXT("StudioHanamiPrimaryDepth"));
        if(PrimaryDepth&&!Hanami)return Fail(TEXT("invalid Hanami primary depth scope"));
        const bool LongHanami=WildwoodStudio::HanamiPreview02LongWalk()||FParse::Param(Args,TEXT("StudioHanamiAsyncLongWalk"));
        if(LongHanami&&(!Hanami||PrimaryDepth||(!WildwoodStudio::HanamiPreview02LongWalk()&&!FParse::Param(Args,TEXT("StudioHanamiStableStreamPacing")))))return Fail(TEXT("invalid Hanami long stream timing scope"));

        if((!Hanami&&!WildwoodStudio::OakCohortCommandScope())||MatchedMaterial||WeightDebug||GroundMacro||Temporal1600||FParse::Param(Args,TEXT("StudioCanopyTransect")))return Fail(TEXT("invalid mixed forest walk scope"));
        return StudioMixedHanamiWalkStep(*this,Args,PC,Walker,Site,Now,Hanami,PrimaryDepth,LongHanami,Fail,GameKey,Grounded,DryCorridor);
    }
    if(FParse::Param(Args,TEXT("StudioCanopyTransect")))
    {
        return StudioCoverageDispatch([&]() -> bool { // CanopyTransect
        if(MatchedMaterial||WeightDebug||GroundMacro||Temporal1600||FParse::Param(Args,TEXT("StudioHydraulicWitness"))||FParse::Param(Args,TEXT("StudioHighlightContrastTrial"))||FParse::Param(Args,TEXT("StudioHighlightContrastWitness"))||
            !FParse::Param(Args,TEXT("WildwoodStudioProject"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||!FParse::Param(Args,TEXT("StudioSeatWitness"))||!FParse::Param(Args,TEXT("StudioCC0Production"))||FParse::Param(Args,TEXT("StudioGroundArtTrial"))||FParse::Param(Args,TEXT("StudioGroundArtVariations"))||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests")))return false;
        static int32 TransectStage=0,TransectShot=0,TransectBoundaries=0,CandidateIndex=0,AdmissionRelocations=0;static uint64 TransectFrames=0;
        static FVector2D Start,Direction;static TArray<double> PlannedLight;static double Deadline=0.,AdmissionDeadline=0.,WalkSum=0.;
        static TStrongObjectPtr<UStudioTransectMovementWitness> MotionOwner;static int32 StableFrames=0;static uint64 StableFrame=0;static bool InputSuppressed=false;
        static TArray<AIsland::FStudioCanopyTransectCandidate> CandidatePlans;
        static bool InputHeld=false,RelocatedCandidate=false;static FIntPoint PriorTile;static WildwoodStudio::FStudioCaptureReadiness TransectReady;
        const auto SuppressInput=[&](bool Ignore){if(InputSuppressed!=Ignore){PC->SetIgnoreMoveInput(Ignore);InputSuppressed=Ignore;}};
        const auto ReleaseKeys=[&](){for(const FKey& Key:{EKeys::W,EKeys::A,EKeys::S,EKeys::D})GameKey(Key,false);InputHeld=false;};
        const auto EndMotion=[&](){ReleaseKeys();SuppressInput(false);if(MotionOwner.IsValid()){MotionOwner->End();MotionOwner.Reset();}};
        const auto Abort=[&](const TCHAR* Why){EndMotion();return Fail(Why);};
        const auto SettledFrame=[&](){const double Dt=GetWorld()->GetDeltaSeconds();if(StableFrame==GFrameCounter)return false;const bool Consecutive=StableFrame&&StableFrame+1==GFrameCounter;StableFrame=GFrameCounter;
            if(!FMath::IsFinite(Dt)||Dt<=0.||Dt>.08||Walker->GetVelocity().Size2D()>5.){StableFrames=0;return false;}StableFrames=Consecutive?StableFrames+1:1;return StableFrames>=3;};
        const auto RejectCandidate=[&](const TCHAR* Why){
            if(TransectStage>=2||InputHeld)return Abort(TEXT("route selection cannot change after continuous walk commit"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT_REJECT candidate=%d relocated=%d reason=%s"),CandidateIndex,int32(RelocatedCandidate),Why);
            ++CandidateIndex;RelocatedCandidate=false;TransectStage=0;Deadline=0.;return true;
        };
        if(TransectStage<2&&AdmissionDeadline>0.&&Now>AdmissionDeadline)return Abort(TEXT("bounded actual candidate admission exhausted"));
        if(Deadline>0.&&Now>Deadline){if(TransectStage==1)return RejectCandidate(TEXT("resident_or_grounded_candidate_timeout"));return Abort(TEXT("continuous canopy transect stage timed out"));}
        const auto Local=[&](){const FVector P=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;return FVector2D(P.X,P.Y);};
        const auto Tile=[](const FVector2D& P){return FIntPoint(FMath::FloorToInt(P.X/16.),FMath::FloorToInt(P.Y/16.));};
        if(TransectStage==0){
            if(CandidatePlans.IsEmpty()){
                ReleaseKeys();SuppressInput(true);
                if(!Site->StudioCanopyTransectPlans(CandidatePlans))return Abort(TEXT("no genuine dry dense-to-field geometry candidate"));
                AdmissionDeadline=Now+480.;
            }
            if(!CandidatePlans.IsValidIndex(CandidateIndex))return Abort(TEXT("all bounded genuine canopy corridors blocked before walk commit"));
            const auto& Candidate=CandidatePlans[CandidateIndex];Start=Candidate.Start;Direction=Candidate.Direction;PlannedLight=Candidate.Light;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT_PREFLIGHT candidate=%d origin=%.4f,%.4f direction=%.8f,%.8f extent_m=32"),CandidateIndex,Start.X,Start.Y,Direction.X,Direction.Y);
            FVector Seat;if(!Site->StudioCoverageSeat(Start,Walker,Seat))return RejectCandidate(TEXT("initial_candidate_seat_unavailable"));
            if(!Walker->TeleportTo(Seat,FRotator(0,0,0),false,false))return RejectCandidate(TEXT("initial_candidate_relocation_refused"));
            RelocatedCandidate=true;++AdmissionRelocations;
            const FVector D=Site->GetActorTransform().TransformVectorNoScale(FVector(Direction.X,Direction.Y,0.));
            PC->SetControlRotation(FRotator(-12.,D.Rotation().Yaw,0.));
            TransectStage=1;Deadline=Now+90.;return true;
        }
        const auto M=Local();const FVector2D Offset=M-Start;const double Progress=FVector2D::DotProduct(Offset,Direction),Cross=FMath::Abs(Offset.X*Direction.Y-Offset.Y*Direction.X);
        if(TransectStage==1){
            int32 N=0,F=0;if(!Grounded()||Walker->GetVelocity().Size2D()>5.||!Site->StudioCoverageResident(M,N,F))return true;
            if(Offset.Size()>.35)return RejectCandidate(TEXT("actual_candidate_seat_drift"));
            const double Speed=Walker->GetCharacterMovement()->GetMaxSpeed();if(Speed<=0.)return Abort(TEXT("walk speed unavailable"));
            const FVector D=Site->GetActorTransform().TransformVectorNoScale(FVector(Direction.X,Direction.Y,0.));double Required=0.;int32 Samples=0;FString Diagnostic;
            if(!DryCorridor(Walker->GetActorLocation(),D,3200./Speed,Required,Samples,&Diagnostic))return RejectCandidate(*Diagnostic);
            const auto& Candidate=CandidatePlans[CandidateIndex];
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT_PLAN origin=%.4f,%.4f direction=%.8f,%.8f dense=%.6f field=%.6f intermediate=%d boundaries=%d extent_m=32 planner_not_optical=1"),Start.X,Start.Y,Direction.X,Direction.Y,PlannedLight[0],PlannedLight[16],Candidate.Intermediate,Candidate.Boundaries);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT_INITIAL diagnostic_relocations=%d trial=%d candidate=%d preflight_attempts=%d actual_capsule_samples=%d required_cm=%.4f committed_start=1 post_commit_relocations=0"),AdmissionRelocations,int32(FParse::Param(Args,TEXT("StudioCanopyGroundResponse"))),CandidateIndex,CandidateIndex+1,Samples,Required);
            MotionOwner.Reset(NewObject<UStudioTransectMovementWitness>(this));if(!MotionOwner.IsValid()||!MotionOwner->Begin(*Walker))return Abort(TEXT("actual movement owner observer unavailable"));
            PriorTile=Tile(M);StableFrames=0;StableFrame=0;TransectStage=2;Deadline=Now+60.;return true;
        }
        if(!Grounded()||Cross>.6||Progress<-.35||Progress>33.5)return Abort(TEXT("actual continuous route left dry corridor"));
        FString MotionFailure;if(!MotionOwner.IsValid()||!MotionOwner->ReadCurrent(MotionFailure))return Abort(*FString::Printf(TEXT("actual motion-owner discontinuity: %s"),*MotionFailure));
        WalkSum=MotionOwner->TravelM();++TransectFrames;
        const auto CurrentTile=Tile(M);if(CurrentTile!=PriorTile){++TransectBoundaries;
            int32 N=0,F=0;const bool Ready=Site->StudioCoverageResident(M,N,F);UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT_CROSS index=%d from=%d,%d to=%d,%d xy=%.6f,%.6f near=%d far=%d resident=%d walked_m=%.6f"),TransectBoundaries,PriorTile.X,PriorTile.Y,CurrentTile.X,CurrentTile.Y,M.X,M.Y,N,F,int32(Ready),WalkSum);PriorTile=CurrentTile;}
        const double Target=8.*TransectShot;
        if(TransectStage==3){if(Progress>=Target-.35){ReleaseKeys();SuppressInput(true);StableFrames=0;StableFrame=0;TransectStage=2;Deadline=Now+60.;}return true;}
        if(TransectStage==2){
            if(!InputSuppressed||InputHeld)return Abort(TEXT("station input lease lost"));
            if(!SettledFrame())return true;
            if(FMath::Abs(Progress-Target)>1.15)return Abort(TEXT("actual stopped view missed station"));
            int32 N=0,F=0;if(!Site->StudioCoverageResident(M,N,F))return true;
            if(!TransectReady.Poll(FString::Printf(TEXT("CanopyTransect%d"),TransectShot)))return true;
            if(!Site->StudioGroundTextureReadback(FString::Printf(TEXT("CanopyTransect%d"),TransectShot),false))return true;
            if(!PC->PlayerCameraManager||!Site->StudioCanopyTransectWitness(M,TransectShot))return Abort(TEXT("actual station native registered witness refused"));
            TArray<double> LightRead;if(!Site->StudioMacroLighting(LightRead)||LightRead.Num()!=11)return Abort(TEXT("actual lighting owner unavailable"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT_LIGHT sample=%d values=%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f"),TransectShot,LightRead[0],LightRead[1],LightRead[2],LightRead[3],LightRead[4],LightRead[5],LightRead[6],LightRead[7],LightRead[8],LightRead[9],LightRead[10]);
            const auto Eye=PC->PlayerCameraManager->GetCameraLocation();const auto Aim=PC->PlayerCameraManager->GetCameraRotation();
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT_SHOT sample=%d planned_m=%.3f progress_m=%.6f cross_m=%.6f light=%.6f eye=%.5f,%.5f,%.5f rot=%.5f,%.5f,%.5f fov=%.5f walked_m=%.6f grounded=1 actual_input=%d"),TransectShot,Target,Progress,Cross,PlannedLight[TransectShot*4],Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,PC->PlayerCameraManager->GetFOVAngle(),WalkSum,int32(TransectShot>0));
            MotionOwner->LockCapture();StableFrame=0;StableFrames=0;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("StudioCanopyTransect%d.png"),TransectShot),true,false);
            TransectStage=4;Deadline=Now+60.;return true;
        }
        if(TransectStage==4){
            if(!InputSuppressed||InputHeld)return Abort(TEXT("capture input lease lost"));
            if(!SettledFrame())return true;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT_CAPTURE_HOLD sample=%d owner_events=%llu drift_m=%.6f fresh_stable_frames=%d suppressed=1 actual_owner=1"),TransectShot,MotionOwner->Events(),MotionOwner->CaptureDriftM(),StableFrames);
            MotionOwner->UnlockCapture();
            if(TransectShot==4){if(WalkSum<30.||TransectBoundaries<1||TransectFrames<25||MotionOwner->Events()<25)return Abort(TEXT("continuous dry route proof insufficient"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT PASS stations=5 diagnostic_relocations=%d candidate=%d post_commit_relocations=0 continuous_frames=%llu movement_owner_events=%llu max_owner_sim_seconds=%.6f max_owner_move_m=%.6f walked_m=%.6f boundaries=%d optical_cover=0 release=0"),AdmissionRelocations,CandidateIndex,TransectFrames,MotionOwner->Events(),MotionOwner->MaximumSimSeconds(),MotionOwner->MaximumMoveM(),WalkSum,TransectBoundaries);EndMotion();FPlatformMisc::RequestExit(false);return false;}
            ++TransectShot;SuppressInput(false);if(PC->IsMoveInputIgnored())return Abort(TEXT("independent movement input suppression active"));GameKey(EKeys::W,true);InputHeld=true;TransectStage=3;Deadline=Now+25.;return true;
        }
        return Abort(TEXT("unexpected continuous canopy transect state"));
    
        });
    }
    if(GroundMacro)
    {
        return StudioCoverageDispatch([&]() -> bool { // GroundMacro
        // Real stable IDs / physical coordinates from prior 8449 native readback.
        // No invented foliage, camera actor, wind or substitute target. The
        // ordinary coverage route remains unchanged when this flag is absent.
        struct FTarget {const TCHAR* Label;FVector2D M;uint64 Id;int32 Role;};
        static const FTarget Targets[]={
            {TEXT("BankCelandine"),FVector2D(72.98624,65.36767),0xeb21d94886ba946full,22},
            {TEXT("BankTuft"),FVector2D(72.92308,65.64318),0x665a67b552c794adull,21},
            {TEXT("ForestBranch"),FVector2D(-71.25290,-117.89771),0xf8b93dd8ec9107a1ull,20},
            // Exact ordinary 6dc leaf route stable fern ID and planned local point.
            {TEXT("ForestFern"),FVector2D(-57.1282,-103.5597),0x3a15379f686eec2dull,4}};
        static int32 TargetIndex=0,MacroStage=0,MacroWindSample=0,AimAttempts=0,SeatAttempt=0;
        static FBox TargetBounds(ForceInit);static TArray<FVector2D> RejectedSeats;
        static int32 TransmissionArm=0;static bool TransmissionPrepared=false;
        static FString TransmissionPendingShot;static uint64 TransmissionRequestFrame=0;static int64 TransmissionPendingBytes=-1;
        static FString FernMotionPendingShot;static uint64 FernMotionRequestFrame=0;static int64 FernMotionPendingBytes=-1;
        static bool FernMotionBufferPrepared=false;
        const auto RestoreFernMotionBuffer=[&](){
            if(!FernMotionBufferPrepared)return;
            if(auto* VP=GetWorld()->GetGameViewport())VP->SetViewMode(VMI_Lit);
            FernMotionBufferPrepared=false;
        };
        const TArray<const TCHAR*> TransmissionBuffers=GroundMaterialPhysics?
            TArray<const TCHAR*>{TEXT("Lit"),TEXT("BaseColor"),TEXT("ShadingModel"),TEXT("SubsurfaceColor"),TEXT("Roughness"),TEXT("WorldNormal")}:
            TArray<const TCHAR*>{TEXT("Lit"),TEXT("BaseColor"),TEXT("ShadingModel"),TEXT("SubsurfaceColor")};
        const auto RestoreTransmissionView=[&](){
            if(!GroundTransmission)return;
            if(auto* VP=GetWorld()->GetGameViewport())VP->SetViewMode(VMI_Lit);
            TransmissionArm=0;TransmissionPrepared=false;TransmissionPendingShot.Reset();TransmissionRequestFrame=0;TransmissionPendingBytes=-1;
        };
        static int32 MotionArm=0;static TOptional<FVector2D> MotionOriginalWind;static TOptional<int32> MotionOriginalFov;static TArray<double> MotionLight;
        const TCHAR* MotionNames[]={TEXT("CalmA"),TEXT("BreezeA"),TEXT("CalmB"),TEXT("BreezeB")};
        static double MacroDeadline=0.,HoldUntil=0.,MinWalkDistance=0.,WindFov=0.;
        static FVector MacroPawn=FVector::ZeroVector,MacroEye=FVector::ZeroVector,WalkOrigin=FVector::ZeroVector;
        static FRotator MacroRotation=FRotator::ZeroRotator;
        static FVector2D MacroSeatM=FVector2D::ZeroVector;
        static uint64 MacroResidentFrame=0;
        static TArray<TWeakObjectPtr<UTexture2D>> MacroTextures;
        if(TargetIndex>=(FernMotion?1:GroundMaterialPhysics?4:GroundTransmission?3:GroundMotion?2:3))
        {
            if(GroundTransmission){RestoreTransmissionView();UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_TRANSMISSION_MACRO PASS targets=%d channels=%d matched_camera=1 matched_owner_light=1 optical_material_identity=0 release=0"),GroundMaterialPhysics?4:3,TransmissionBuffers.Num());}
            else if(FernMotion){RestoreFernMotionBuffer();if(FernBufferRequested)UE_LOG(LogTemp,Display,TEXT("STUDIO_FERN_SHADOW_MOTION PASS buffer=%s targets=1 arms=4 samples=3 matched_camera=1 matched_light=1 optical_motion=0 release=0"),*FernMotionBuffer);
                UE_LOG(LogTemp,Display,TEXT("STUDIO_FERN_TRANSMISSION_MOTION PASS targets=1 arms=4 samples=3 matched_camera=1 matched_light=1 optical_motion=0 release=0"));}
            else if(GroundMotion){UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MOTION_CAPTURE PASS targets=2 arms=4 samples=3 matched_camera=1 matched_light=1 optical_motion=0 contact_claim=0 release=0"));}
            else{UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MACRO_CAPTURE PASS targets=3 ordinary_view=1 optical_motion=0 foot_interaction_requires_readback=1 release=0"));}
            FPlatformMisc::RequestExit(false);return false;
        }
        static FTarget ActualGrassTarget{TEXT("ForestGrass"),FVector2D::ZeroVector,0,5};
        if(GroundMaterialPhysics&&TargetIndex==3&&!ActualGrassTarget.Id){
            AIsland::FStudioCoveragePoint GrassWitness;
            if(!Site->StudioGroundPhysicsGrassTarget(Targets[3].M,GrassWitness))return Fail(TEXT("actual resident ordinary large grass specimen unavailable"));
            ActualGrassTarget.M=GrassWitness.PlannedArtM;ActualGrassTarget.Id=GrassWitness.PlannedArtId;ActualGrassTarget.Role=GrassWitness.PlannedRole;
        }
        const auto& T=GroundMaterialPhysics&&TargetIndex==3?ActualGrassTarget:Targets[FernMotion?3:GroundTransmission&&TargetIndex==2?3:TargetIndex];
        const auto ReleaseMacroTextures=[&](){for(auto& Weak:MacroTextures)if(auto* Texture=Weak.Get())Texture->SetForceMipLevelsToBeResident(0.f);MacroTextures.Reset();};
        const auto RestoreMotionWind=[&](){if(MotionOriginalWind.IsSet()){const FVector2D Prior=MotionOriginalWind.GetValue();Site->ApplyLocalWindEdit([&]{Site->WindVelocity=Prior;});
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MOTION_RESTORE target=%s wind=%.6f,%.6f"),T.Label,Site->WindVelocity.X,Site->WindVelocity.Y);MotionOriginalWind.Reset();}};
        // Use the existing local walking preference/lens owner, never a
        // diagnostic camera actor or a persisted user setting. Restore the
        // exact original option on every normal or failed target exit.
        const auto RestoreMotionFov=[&](){
            if(MotionOriginalFov.IsSet()&&Session->Preferences.IsValid()){
                Session->Preferences->Options.FieldOfView=MotionOriginalFov.GetValue();
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MOTION_FOV_RESTORE target=%s option=%d persistent_write=0"),T.Label,Session->Preferences->Options.FieldOfView);
                MotionOriginalFov.Reset();
            }
        };
        const auto MacroFail=[&](const TCHAR* Why){
            RestoreTransmissionView();RestoreMotionFov();RestoreMotionWind();RestoreFernMotionBuffer();ReleaseMacroTextures();
            if(MacroStage==7)GameKey(EKeys::W,false);
            UE_LOG(LogTemp,Error,TEXT("STUDIO_GROUND_MACRO_CAPTURE FAIL target=%s stage=%d reason=%s"),T.Label,MacroStage,Why);
            return Fail(Why);
        };
        if(MacroDeadline>0.&&Now>MacroDeadline)return MacroFail(TEXT("bounded macro target/camera deadline"));
        const auto Advance=[&](int32 Stage,double Wait,double Limit){
            MacroStage=Stage;ReviewAt=Now+Wait;MacroDeadline=Now+Limit;
        };
        const auto& Frame=Site->GetActorTransform();
        const FVector Seed=Frame.TransformPosition(FVector(T.M.X*100.,T.M.Y*100.,0.));
        double TargetHeight=0.;FCoastalWater Water{};
        if(!Site->StudioGround(Seed,TargetHeight,&Water,nullptr)||Water.Valid)return MacroFail(TEXT("exact target is not dry native ground"));
        const FVector RootWorld=Frame.TransformPosition(FVector(T.M.X*100.,T.M.Y*100.,TargetHeight));
        const FVector AimWorld=TargetBounds.IsValid?TargetBounds.GetCenter():RootWorld+FVector(0,0,T.Role==20?4.:10.);
        const auto SelectedNative=[&](bool Log){
            AIsland::FStudioCoveragePoint P;P.LocalM=MacroSeatM;P.PlannedArtM=T.M;P.PlannedArtId=T.Id;P.PlannedRole=T.Role;
            return Site->StudioCoverageArtWitness(P,T.Label,&TargetBounds,Log);
        };
        const auto TextureReady=[&](bool Log){
            // Exact target source only; real 2K texture resources, not source
            // import metadata or default gray placeholder. No global pool edits.
            const TCHAR* Asset=T.Role==20?TEXT("dry_branches_medium_01"):T.Role==21?TEXT("grass_medium_02"):TEXT("celandine_01");
            const bool ActualFern=(GroundTransmission||FernMotion)&&T.Role==4,ActualGrass=GroundMaterialPhysics&&T.Role==5;
            const FString Folder=ActualGrass?FString(TEXT("/Game/Foundry/Scans/Grass/grass_medium_01_2k")):ActualFern?FString(TEXT("/Game/Foundry/Scans/Fern/fern_02_2k")):FString::Printf(TEXT("/Game/Foundry/StudioGroundArtCC0/%s"),Asset);
            const FString MaterialPath=(ActualGrass||ActualFern)?WildwoodStudio::SSSTrial::ObjectPath(WildwoodStudio::SSSTrial::Selection(GetWorld()),ActualGrass):Folder+FString::Printf(TEXT("/Materials/M_%s.M_%s"),Asset,Asset);
            auto* Material=FindObject<UMaterialInterface>(nullptr,*MaterialPath);
            if(!Material||Material->GetPathName()!=MaterialPath)return false;
            TArray<UTexture*> Used;Material->GetUsedTextures(Used);
            if(MacroTextures.IsEmpty()){
                const TArray<const TCHAR*> TextureNames=ActualGrass?TArray<const TCHAR*>{TEXT("grass_medium_01_diff-grass_medium_01_alpha"),TEXT("grass_medium_01_nor_gl"),TEXT("grass_medium_01_rough")}:ActualFern?TArray<const TCHAR*>{TEXT("fern_02_diff-fern_02_alpha"),TEXT("fern_02_nor_gl"),TEXT("fern_02_rough")}:TArray<const TCHAR*>{TEXT("T_Diffuse"),TEXT("T_Normal"),TEXT("T_ARM")};
                for(const TCHAR* Name:TextureNames){
                    const FString Path=Folder+FString::Printf(TEXT("/Textures/%s.%s"),Name,Name);
                    auto* Texture=FindObject<UTexture2D>(nullptr,*Path);
                    if(!Texture||!Used.Contains(Texture)||Texture->GetImportedSize()!=FIntPoint(2048,2048)){ReleaseMacroTextures();return false;}
                    MacroTextures.Add(Texture);Texture->SetForceMipLevelsToBeResident(30.f);
                }
            }
            if(MacroTextures.Num()!=3)return false;
            for(const auto& Weak:MacroTextures){
                auto* Texture=Weak.Get();
                if(!Texture||!Used.Contains(Texture)||Texture->IsDefaultTexture()||!Texture->GetResource()||
                   Texture->GetSizeX()!=2048||Texture->GetSizeY()!=2048||Texture->GetNumMips()<=0||
                   Texture->GetNumResidentMips()!=Texture->GetNumMips())return false;
            }
            if(Log){UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MACRO_TEXTURES target=%s material=%s exact_sources=3 full_2k=3 resident=1"),T.Label,*MaterialPath);}
            return true;
        };
        const auto TransmissionBox=[&](FVector2D& MinPixel,FVector2D& MaxPixel){
            MinPixel=FVector2D(TNumericLimits<double>::Max(),TNumericLimits<double>::Max());
            MaxPixel=FVector2D(-TNumericLimits<double>::Max(),-TNumericLimits<double>::Max());
            for(int32 Corner=0;Corner<8;++Corner){
                const FVector WorldPoint((Corner&1)?TargetBounds.Max.X:TargetBounds.Min.X,(Corner&2)?TargetBounds.Max.Y:TargetBounds.Min.Y,(Corner&4)?TargetBounds.Max.Z:TargetBounds.Min.Z);
                FVector2D P;if(!PC->ProjectWorldLocationToScreen(WorldPoint,P,false))return false;
                MinPixel.X=FMath::Min(MinPixel.X,P.X);MinPixel.Y=FMath::Min(MinPixel.Y,P.Y);MaxPixel.X=FMath::Max(MaxPixel.X,P.X);MaxPixel.Y=FMath::Max(MaxPixel.Y,P.Y);
            }
            const auto* Viewport=GetWorld()->GetGameViewport();if(!Viewport||!Viewport->Viewport)return false;
            const FIntPoint Extent=Viewport->Viewport->GetSizeXY();
            return MinPixel.X>=0.&&MinPixel.Y>=0.&&MaxPixel.X<Extent.X&&MaxPixel.Y<Extent.Y&&MaxPixel.X-MinPixel.X>=20.&&MaxPixel.Y-MinPixel.Y>=20.;
        };
        const auto CheckVisible=[&](FVector2D& Pixel){
            FVector2D MotionRoot=FVector2D::ZeroVector,MotionUpper=FVector2D::ZeroVector;double MotionSeparation=-1.,MotionDistance=-1.;
            const auto Reject=[&](const TCHAR* Reason){
                if(GroundMotion){
                    const auto* Camera=PC->PlayerCameraManager.Get();
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MOTION_FRAMING_REJECT target=%s stage=%d attempt=%d reason=%s root_px=%.3f,%.3f upper_px=%.3f,%.3f separation_px=%.3f eye_distance_cm=%.3f actual_fov=%.3f crouched=%d"),T.Label,MacroStage,SeatAttempt,Reason,MotionRoot.X,MotionRoot.Y,MotionUpper.X,MotionUpper.Y,MotionSeparation,MotionDistance,Camera?Camera->GetFOVAngle():0.,int32(ExplorerCrouch::Lowered(Walker)));
                }return false;
            };
            auto* VP=GetWorld()->GetGameViewport();
            const bool ExpectedDebug=(GroundTransmission&&TransmissionPrepared&&TransmissionArm>0)||FernMotionBufferPrepared;
            const FName ExpectedSelector=FernMotionBufferPrepared?FName(*FernMotionBuffer):FName(TransmissionBuffers[TransmissionArm]);
            if(!VP||!VP->Viewport||!VP->GetEngineShowFlags()||VP->GetEngineShowFlags()->VisualizeBuffer!=ExpectedDebug||
               (ExpectedDebug&&VP->GetCurrentBufferVisualizationMode()!=ExpectedSelector)||
               !PC->PlayerCameraManager||!PC->ProjectWorldLocationToScreen(AimWorld,Pixel,false))return Reject(TEXT("viewport_or_center_projection"));
            const FIntPoint Extent=VP->Viewport->GetSizeXY();
            if(GroundMotion&&Extent!=FIntPoint(2560,1600))return Reject(TEXT("viewport_not_2560_1600"));
            if(Pixel.X<Extent.X*.08||Pixel.Y<Extent.Y*.08||Pixel.X>Extent.X*.92||Pixel.Y>Extent.Y*.92)return Reject(TEXT("center_clipped"));
            FHitResult Occlusion;FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioAccentMacroSight),true,Walker);
            const FVector Eye=PC->PlayerCameraManager->GetCameraLocation();
            MotionDistance=FVector::Dist(Eye,RootWorld);
            if(!PC->FirstPersonWalk()||!TargetBounds.IsValid||MotionDistance>(GroundMotion?250.:330.))return Reject(TEXT("first_person_native_bounds_or_distance"));
            if(GroundMotion&&FMath::Abs(PC->PlayerCameraManager->GetFOVAngle()-65.f)>.05f)return Reject(TEXT("actual_walking_fov_not_65"));
            // Registered instance bounds, not an invented plant height. Project
            // root and all upper corners; physical visibility is NOT optical visibility.
            FVector2D RootPixel,UpperPixel;const FVector Upper(TargetBounds.GetCenter().X,TargetBounds.GetCenter().Y,TargetBounds.Max.Z);
            if(!PC->ProjectWorldLocationToScreen(RootWorld,RootPixel,false)||!PC->ProjectWorldLocationToScreen(Upper,UpperPixel,false))return Reject(TEXT("root_or_upper_projection"));
            MotionRoot=RootPixel;MotionUpper=UpperPixel;MotionSeparation=FVector2D::Distance(RootPixel,UpperPixel);
            if(MotionSeparation<(GroundMotion?(ExplorerCrouch::Lowered(Walker)?64.:36.):3.))return Reject(TEXT("projected_root_upper_below_minimum"));
            for(const auto& P:{RootPixel,UpperPixel})if(P.X<Extent.X*.08||P.Y<Extent.Y*.08||P.X>Extent.X*.92||P.Y>Extent.Y*.92)return Reject(TEXT("root_or_upper_clipped"));
            for(const auto& Point:{RootWorld+FVector(0,0,2.),AimWorld,Upper})if(GetWorld()->LineTraceSingleByChannel(Occlusion,Eye,Point,ECC_Visibility,Params))return Reject(TEXT("actual_physical_ray_blocked"));
            if(!Site->StudioMacroClearView(Eye,Upper,T.Id))return Reject(TEXT("actual_nonblocking_near_bounds_blocked"));
            if(GroundTransmission||FernMotion){
                FVector2D MinPixel,MaxPixel;
                if(!TransmissionBox(MinPixel,MaxPixel)){
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_TRANSMISSION_BOX_REJECT target=%s stage=%d attempt=%d projected_box=%.3f,%.3f,%.3f,%.3f"),
                        T.Label,MacroStage,SeatAttempt,MinPixel.X,MinPixel.Y,MaxPixel.X,MaxPixel.Y);
                    return Reject(TEXT("all_eight_native_bounds_not_fully_visible"));
                }
            }
            return true;
        };
        const auto Capture=[&](const TCHAR* Phase,int32 Sample,FVector2D Pixel){
            const auto* Camera=PC->PlayerCameraManager.Get();if(!Camera)return false;
            const double Time=GetWorld()->GetTimeSeconds();const auto ActualWind=Site->WindAt(Time);
            const double Gust=Site->GustAt(AimWorld,Time);
            const FVector Eye=Camera->GetCameraLocation();const FRotator Rotation=Camera->GetCameraRotation();
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MACRO_SHOT target=%s phase=%s seq=%d id=%016llx role=%d frame=%llu time=%.6f wind_mps=%.6f,%.6f gust=%.6f eye_cm=%.4f,%.4f,%.4f rotation=%.5f,%.5f,%.5f fov=%.4f root_pixel=%.3f,%.3f grounded=%d crouch=%d optical_motion=0"),
                T.Label,Phase,Sample,T.Id,T.Role,static_cast<unsigned long long>(GFrameCounter),Time,ActualWind.X,ActualWind.Y,Gust,
                Eye.X,Eye.Y,Eye.Z,Rotation.Pitch,Rotation.Yaw,Rotation.Roll,Camera->GetFOVAngle(),Pixel.X,Pixel.Y,int32(Grounded()),int32(ExplorerCrouch::Lowered(Walker)));
            FVector2D RootPixel,UpperPixel;const FVector Upper(TargetBounds.GetCenter().X,TargetBounds.GetCenter().Y,TargetBounds.Max.Z);
            if(!PC->ProjectWorldLocationToScreen(RootWorld,RootPixel,false)||!PC->ProjectWorldLocationToScreen(Upper,UpperPixel,false))return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MACRO_FRAMING target=%s phase=%s seq=%d first_person=%d near_nonblocking_corridor=1 root_pixel=%.3f,%.3f upper_pixel=%.3f,%.3f height_cm=%.4f eye_distance_cm=%.4f optical_visibility=0"),T.Label,Phase,Sample,int32(PC->FirstPersonWalk()),RootPixel.X,RootPixel.Y,UpperPixel.X,UpperPixel.Y,TargetBounds.GetSize().Z,FVector::Dist(Eye,RootWorld));
            const FString Filename=GroundTransmission?FString::Printf(TEXT("StudioGroundTransmission%s%s%d.png"),T.Label,Phase,Sample):FString::Printf(TEXT("StudioGroundMacro%s%s%d.png"),T.Label,Phase,Sample);
            if(GroundTransmission){
                FVector2D MinPixel,MaxPixel;if(!TransmissionBox(MinPixel,MaxPixel))return false;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_TRANSMISSION_PIXELS target=%s buffer=%s id=%016llx projected_box=%.3f,%.3f,%.3f,%.3f root=%.3f,%.3f upper=%.3f,%.3f optical_identity=0"),
                    T.Label,Phase,T.Id,MinPixel.X,MinPixel.Y,MaxPixel.X,MaxPixel.Y,RootPixel.X,RootPixel.Y,UpperPixel.X,UpperPixel.Y);
            }
            const FString ShotPath=FPaths::ProjectSavedDir()/TEXT("Screenshots")/Filename;
            if(GroundTransmission){
                if(!TransmissionPendingShot.IsEmpty()||FPaths::FileExists(ShotPath)||FScreenshotRequest::IsScreenshotRequested())return false;
                TransmissionPendingShot=ShotPath;TransmissionRequestFrame=GFrameCounter;TransmissionPendingBytes=-1;
            }
            FScreenshotRequest::RequestScreenshot(ShotPath,!GroundTransmission&&!FernBufferRequested,false);return !GroundTransmission||FScreenshotRequest::IsScreenshotRequested();
        };
        switch(MacroStage)
        {
        case 0:
        {
            ReleaseMacroTextures();
            if(Walker->bIsCrouched||Walker->GetCharacterMovement()->bWantsToCrouch)return MacroFail(TEXT("macro start requires ordinary standing player"));
            if(!PC->FirstPersonWalk())PC->ToggleView();
            if(!PC->FirstPersonWalk()){ReviewAt=Now+.25;return true;}
            if(GroundMotion&&!MotionOriginalFov.IsSet()){
                if(!Session->Preferences.IsValid())return MacroFail(TEXT("actual local walking preference owner missing"));
                MotionOriginalFov=Session->Preferences->Options.FieldOfView;
                Session->Preferences->Options.FieldOfView=65; // existing minimum ordinary Wayfinder walking option
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MOTION_FOV target=%s original=%d requested=65 persistent_write=0"),T.Label,MotionOriginalFov.GetValue());
            }
            bool Found=false;FVector Seat;
            // Actual first fern failed the full AABB projection despite a valid
            // 183cm eye/root and 325px root/upper span. Start farther back only
            // for that exact broad native specimen; retain all close projection,
            // dry corridor, visibility and maximum eye distance requirements.
            const bool BroadFern=(GroundTransmission||FernMotion)&&T.Role==4;
            const TArray<double> Radii=BroadFern?TArray<double>{1.80,1.95,1.65,2.10}:GroundMotion?TArray<double>{1.30,1.45,1.15,1.0}:TArray<double>{1.55,1.8,2.1,2.4};
            for(double Radius:Radii)for(int32 I=0;I<16&&!Found;++I){
                const double A=2.*PI*(I+4+SeatAttempt*5)/16.;const FVector2D Candidate=T.M+FVector2D(FMath::Cos(A),FMath::Sin(A))*Radius;
                if(!Site->StudioCoverageSeat(Candidate,Walker,Seat))continue;
                const FVector Local=Frame.InverseTransformPosition(Seat)*.01;const double Distance=FVector2D::Distance(T.M,FVector2D(Local.X,Local.Y));
                if((BroadFern?(Distance<1.55||Distance>2.15):GroundMotion?(Distance<.9||Distance>1.5):(Distance<1.5||Distance>2.5))||RejectedSeats.ContainsByPredicate([&](const FVector2D& Old){return FVector2D::Distance(Old,FVector2D(Local.X,Local.Y))<.55;}))continue;
                FCollisionQueryParams Sight(SCENE_QUERY_STAT(StudioAccentSeatSight),true,Walker);FHitResult Hit;
                if(GetWorld()->LineTraceSingleByChannel(Hit,Seat+FVector(0,0,45.),RootWorld+FVector(0,0,8.),ECC_Visibility,Sight))continue;
                MacroSeatM=FVector2D(Local.X,Local.Y);Found=true;
            }
            if(!Found)return MacroFail(TEXT("no actual dry unblocked 1.5-2.5m macro seat"));
            const double Yaw=(RootWorld-Seat).Rotation().Yaw;
            if(!Walker->TeleportTo(Seat,FRotator(0,Yaw,0),false,false))return MacroFail(TEXT("macro diagnostic relocation refused"));
            PC->SetControlRotation(FRotator(-20.,Yaw,0));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MACRO_SEAT_CANDIDATE target=%s attempt=%d seat_m=%.5f,%.5f"),T.Label,SeatAttempt,MacroSeatM.X,MacroSeatM.Y);
            MacroResidentFrame=GFrameCounter;AimAttempts=0;Advance(1,1.,150.);return true;
        }
        case 1:
        {
            int32 Near=0,Canopy=0;if(!Grounded()||GFrameCounter<MacroResidentFrame+180||!Site->StudioCoverageResident(MacroSeatM,Near,Canopy))return true;
            // Reseating after full actual resident art must not silently move the
            // viewpoint: reject if existing ground collision now disallows seat.
            FVector Seat;if(!Site->StudioCoverageSeat(MacroSeatM,Walker,Seat))return MacroFail(TEXT("resident macro seat refused"));
            const FVector Local=Frame.InverseTransformPosition(Seat)*.01;
            if(FVector2D::Distance(MacroSeatM,FVector2D(Local.X,Local.Y))>.15||
               !SelectedNative(false))return MacroFail(TEXT("native target stable ID/source/seat not proven"));
            if(!Site->StudioGroundTextureReadback(FString(TEXT("Macro"))+T.Label,false)||!TextureReady(false))return true;
            if(!PC->PlayerCameraManager)return MacroFail(TEXT("macro ordinary camera missing"));
            PC->SetControlRotation((TargetBounds.GetCenter()-PC->PlayerCameraManager->GetCameraLocation()).Rotation());Advance(2,.5,20.);return true;
        }
        case 2:
        {
            if(!Grounded())return MacroFail(TEXT("macro standing floor lost"));
            FVector2D Pixel;
            if(!CheckVisible(Pixel)){
                if(++AimAttempts>4){RejectedSeats.Add(MacroSeatM);if(++SeatAttempt>=3)return MacroFail(TEXT("actual first-person target framing blocked after bounded alternate dry seats"));Advance(0,.3,150.);return true;}
                PC->SetControlRotation((AimWorld-PC->PlayerCameraManager->GetCameraLocation()).Rotation());ReviewAt=Now+.35;return true;
            }
            if(!TextureReady(false)||!CaptureReady.Poll(FString(T.Label)+TEXT("Stand")))return true;
            // Motion route first proves its *actual crouched* projection.
            // No committed seat, texture or selected source log until then.
            if(GroundMotion){Tap(EKeys::C);Advance(12,.75,20.);return true;}
            if(!TextureReady(true)||!SelectedNative(true))return MacroFail(TEXT("final exact target source/texture witness missing"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MACRO_SEAT target=%s id=%016llx root_xy_m=%.5f,%.5f seat_xy_m=%.5f,%.5f diagnostic_relocation=1"),T.Label,T.Id,T.M.X,T.M.Y,MacroSeatM.X,MacroSeatM.Y);
            if(!Capture(TEXT("Stand"),0,Pixel))return MacroFail(TEXT("macro normal screenshot refused"));
            Advance(3,.7,15.);return true;
        }
        case 3:
            if(!Grounded())return MacroFail(TEXT("macro crouch requires ordinary supported floor"));
            Tap(EKeys::C);Advance(4,.75,20.);return true;
        case 4:
        {
            if(!Grounded()||!ExplorerCrouch::Lowered(Walker))return true;
            if(!PC->PlayerCameraManager)return MacroFail(TEXT("macro crouch camera missing"));
            PC->SetControlRotation((AimWorld-PC->PlayerCameraManager->GetCameraLocation()).Rotation());
            MacroWindSample=0;AimAttempts=0;
            Advance(5,.65,25.);return true;
        }
        case 5:
        {
            if(!Grounded()||!ExplorerCrouch::Lowered(Walker)||!PC->PlayerCameraManager)return MacroFail(TEXT("macro wind supported view lost"));
            FVector2D Pixel;
            if(!CheckVisible(Pixel)){
                if(MacroWindSample||++AimAttempts>4)return MacroFail(TEXT("actual root projection no longer visible"));
                PC->SetControlRotation((AimWorld-PC->PlayerCameraManager->GetCameraLocation()).Rotation());ReviewAt=Now+.35;return true;
            }
            if(!TextureReady(false)||!CaptureReady.Poll(FString(T.Label)+FString::FromInt(MacroWindSample)))return true;
            const auto* Camera=PC->PlayerCameraManager.Get();
            if(MacroWindSample==0){MacroPawn=Walker->GetActorLocation();MacroEye=Camera->GetCameraLocation();MacroRotation=Camera->GetCameraRotation();WindFov=Camera->GetFOVAngle();}
            else if(FVector::Dist(MacroPawn,Walker->GetActorLocation())>2.||FVector::Dist(MacroEye,Camera->GetCameraLocation())>2.||
                FMath::RadiansToDegrees(MacroRotation.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion()))>.2||FMath::Abs(WindFov-Camera->GetFOVAngle())>.02)
                return MacroFail(TEXT("macro real wind camera moved between frames"));
            if(!Capture(TEXT("Wind"),MacroWindSample,Pixel))return MacroFail(TEXT("macro wind frame refused"));
            if(++MacroWindSample<4){ReviewAt=Now+.8;return true;}
            Advance(6,.7,20.);return true;
        }
        case 12:
        {
            if(!GroundMotion||!PC->PlayerCameraManager)return MacroFail(TEXT("private crouch projection probe missing"));
            if(!Grounded()||!ExplorerCrouch::Lowered(Walker))return true;
            PC->SetControlRotation((AimWorld-PC->PlayerCameraManager->GetCameraLocation()).Rotation());
            AimAttempts=0;Advance(13,.75,20.);return true;
        }
        case 13:
        {
            if(!GroundMotion||!Grounded()||!ExplorerCrouch::Lowered(Walker))return MacroFail(TEXT("actual crouched preflight lost support"));
            FVector2D Pixel;
            if(!CheckVisible(Pixel)){
                if(++AimAttempts<4){PC->SetControlRotation((AimWorld-PC->PlayerCameraManager->GetCameraLocation()).Rotation());ReviewAt=Now+.35;return true;}
                RejectedSeats.Add(MacroSeatM);
                if(++SeatAttempt>=5)return MacroFail(TEXT("no actual dry crouched root-upper projection at full minimum after distinct seat attempts"));
                Tap(EKeys::C);Advance(14,.75,20.);return true;
            }
            if(!TextureReady(false)||!CaptureReady.Poll(FString(T.Label)+TEXT("CrouchedProjection")))return true;
            if(!TextureReady(true)||!SelectedNative(true))return MacroFail(TEXT("exact admitted crouched target source/texture witness missing"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MACRO_SEAT target=%s id=%016llx root_xy_m=%.5f,%.5f seat_xy_m=%.5f,%.5f diagnostic_relocation=1"),T.Label,T.Id,T.M.X,T.M.Y,MacroSeatM.X,MacroSeatM.Y);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MOTION_CROUCH_ADMITTED target=%s attempt=%d actual_fov=%.4f before_wind=1"),T.Label,SeatAttempt,PC->PlayerCameraManager->GetFOVAngle());
            MotionArm=0;MotionLight.Reset();MotionOriginalWind=Site->WindVelocity;Advance(10,.65,15.);return true;
        }
        case 14:
            if(!Grounded()||Walker->bIsCrouched||Walker->GetCharacterMovement()->bWantsToCrouch)return true;
            Advance(0,.3,150.);return true;
        case 15:
        {
            if(!GroundMotion||!Grounded()||Walker->bIsCrouched)return MacroFail(TEXT("actual standing context lost"));
            FVector2D Pixel;if(!CheckVisible(Pixel))return MacroFail(TEXT("actual standing context target projection lost"));
            if(!TextureReady(false)||!CaptureReady.Poll(FString(T.Label)+TEXT("StandContext")))return true;
            if(!GroundTransmission&&!FernMotion&&!Capture(TEXT("Stand"),0,Pixel))return MacroFail(TEXT("actual standing context screenshot failed"));
            RestoreMotionFov();ReleaseMacroTextures();++TargetIndex;SeatAttempt=0;RejectedSeats.Reset();TargetBounds=FBox(ForceInit);Advance(0,.4,150.);return true;
        }
        case 10:
        {
            if(!GroundMotion||!MotionOriginalWind.IsSet()||!Grounded()||!ExplorerCrouch::Lowered(Walker)||!Site->HasAuthority()||GetWorld()->GetNetMode()!=NM_Standalone)return MacroFail(TEXT("actual isolated motion authority lost"));
            const FVector2D Wind=(MotionArm%2)?FVector2D(6.,2.):FVector2D::ZeroVector;
            Site->ApplyLocalWindEdit([&]{Site->WindVelocity=Wind;});
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MOTION_ARM target=%s phase=%s requested=%.6f,%.6f actual_base=%.6f,%.6f original=%.6f,%.6f"),T.Label,MotionNames[MotionArm],Wind.X,Wind.Y,Site->WindVelocity.X,Site->WindVelocity.Y,MotionOriginalWind.GetValue().X,MotionOriginalWind.GetValue().Y);
            MacroWindSample=0;Advance(11,2.0,35.);return true;
        }
        case 11:
        {
            if(!GroundMotion||!Grounded()||!ExplorerCrouch::Lowered(Walker)||!PC->PlayerCameraManager)return MacroFail(TEXT("matched supported camera lost"));
            // FScreenshotRequest queues extraction in viewport Draw, not here. Keep
            // the exact buffer and pose through confirmed completion, especially
            // WorldNormal (the last channel previously restored Lit in this tick).
            if(!FernMotionPendingShot.IsEmpty()){
                FVector2D PendingPixel;const auto* PendingCamera=PC->PlayerCameraManager.Get();
                const FVector2D ExpectedWind=(MotionArm%2)?FVector2D(6.,2.):FVector2D::ZeroVector;
                if(!FernMotion||!PendingCamera||!CheckVisible(PendingPixel)||FVector2D::Distance(Site->WindAt(GetWorld()->GetTimeSeconds()),ExpectedWind)>.03||
                    FVector::Dist(MacroPawn,Walker->GetActorLocation())>.25||FVector::Dist(MacroEye,PendingCamera->GetCameraLocation())>.25||
                    FMath::RadiansToDegrees(MacroRotation.Quaternion().AngularDistance(PendingCamera->GetCameraRotation().Quaternion()))>.025||FMath::Abs(WindFov-PendingCamera->GetFOVAngle())>.01)
                    return MacroFail(TEXT("fern motion screenshot owner changed before completion"));
                const int64 ActualBytes=IFileManager::Get().FileSize(*FernMotionPendingShot);
                if(FScreenshotRequest::IsScreenshotRequested()||GFrameCounter<=FernMotionRequestFrame||(FernBufferRequested&&GFrameCounter-FernMotionRequestFrame<4)||ActualBytes<=0||ActualBytes!=FernMotionPendingBytes){FernMotionPendingBytes=ActualBytes;ReviewAt=Now+.2;return true;}
                auto* FernRootCollection=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));
                auto* FernRootLive=FernRootCollection?GetWorld()->GetParameterCollectionInstance(FernRootCollection):nullptr;
                FLinearColor FernRootWind;
                if(!FernRootLive||!FernRootLive->GetVectorParameterValue(FName(TEXT("WindVelocity")),FernRootWind)||
                    FVector2D::Distance(FVector2D(FernRootWind.R,FernRootWind.G),ExpectedWind)>.03)
                    return MacroFail(TEXT("fern actual shared MPC changed before screenshot completion"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_ROOT_MPC_COMPLETE target=%s id=%016llx request_frame=%llu complete_frame=%llu mpc_mps=%.6f,%.6f owner_mps=%.6f,%.6f"),
                    T.Label,T.Id,static_cast<unsigned long long>(FernMotionRequestFrame),static_cast<unsigned long long>(GFrameCounter),FernRootWind.R,FernRootWind.G,ExpectedWind.X,ExpectedWind.Y);
                UE_LOG(LogTemp,Display,TEXT("STUDIO_FERN_TRANSMISSION_MOTION_COMPLETE target=%s id=%016llx phase=%s seq=%d request_frame=%llu complete_frame=%llu bytes=%lld actual_view=1"),
                    T.Label,T.Id,MotionNames[MotionArm],MacroWindSample,static_cast<unsigned long long>(FernMotionRequestFrame),static_cast<unsigned long long>(GFrameCounter),ActualBytes);
                if(FernBufferRequested){auto* VP=GetWorld()->GetGameViewport();
                    if(!VP||!VP->GetEngineShowFlags()->VisualizeBuffer||VP->GetCurrentBufferVisualizationMode()!=FName(*FernMotionBuffer))return MacroFail(TEXT("fern buffer completion selector changed"));
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_FERN_MOTION_BUFFER_COMPLETE target=%s id=%016llx phase=%s seq=%d request_frame=%llu complete_frame=%llu bytes=%lld visual=1 selector=%s"),
                        T.Label,T.Id,MotionNames[MotionArm],MacroWindSample,static_cast<unsigned long long>(FernMotionRequestFrame),static_cast<unsigned long long>(GFrameCounter),ActualBytes,*VP->GetCurrentBufferVisualizationMode().ToString());}
                FernMotionPendingShot.Reset();FernMotionRequestFrame=0;FernMotionPendingBytes=-1;
                if(++MacroWindSample<3){ReviewAt=Now+.8;return true;}
                if(++MotionArm<4){Advance(10,.5,15.);return true;}
                RestoreFernMotionBuffer();RestoreMotionWind();Advance(6,.7,20.);return true;
            }
            if(FernBufferRequested&&!FernMotionBufferPrepared){
                auto* VP=GetWorld()->GetGameViewport();auto* Target=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
                if(!VP||!Target||!FernMotion)return MacroFail(TEXT("fern motion buffer owner unavailable"));
                Target->Set(*FernMotionBuffer,ECVF_SetByCode);VP->SetViewMode(VMI_VisualizeBuffer);FernMotionBufferPrepared=true;ReviewAt=Now+.65;return true;
            }
            if(!TransmissionPendingShot.IsEmpty()){
                auto* VP=GetWorld()->GetGameViewport();FVector2D PendingPixel;
                if(!GroundTransmission||!TransmissionPrepared||!VP||!CheckVisible(PendingPixel))return MacroFail(TEXT("pending ground transmission view changed"));
                const int64 ActualBytes=IFileManager::Get().FileSize(*TransmissionPendingShot);
                if(FScreenshotRequest::IsScreenshotRequested()||GFrameCounter<=TransmissionRequestFrame||GFrameCounter-TransmissionRequestFrame<4||ActualBytes<=0||ActualBytes!=TransmissionPendingBytes){
                    TransmissionPendingBytes=ActualBytes;ReviewAt=Now+.2;return true;
                }
                const bool ActualVisual=VP->GetEngineShowFlags()->VisualizeBuffer;
                const FString ActualSelector=ActualVisual?VP->GetCurrentBufferVisualizationMode().ToString():TEXT("Lit");
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_TRANSMISSION_CAPTURE_COMPLETE target=%s buffer=%s id=%016llx request_frame=%llu complete_frame=%llu actual_view=1 bytes=%lld visual=%d selector=%s"),
                    T.Label,TransmissionBuffers[TransmissionArm],T.Id,static_cast<unsigned long long>(TransmissionRequestFrame),static_cast<unsigned long long>(GFrameCounter),ActualBytes,int32(ActualVisual),*ActualSelector);
                TransmissionPendingShot.Reset();TransmissionRequestFrame=0;TransmissionPendingBytes=-1;
                ++MacroWindSample;++TransmissionArm;TransmissionPrepared=false;
                if(TransmissionArm<TransmissionBuffers.Num()){ReviewAt=Now+.65;return true;}
                RestoreTransmissionView();RestoreMotionWind();Advance(6,.85,20.);return true;
            }
            if(GroundTransmission&&!TransmissionPrepared){
                auto* VP=GetWorld()->GetGameViewport();auto* Target=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
                if(!VP||!Target||TransmissionArm<0||TransmissionArm>=TransmissionBuffers.Num())return MacroFail(TEXT("ground transmission buffer owner missing"));
                if(TransmissionArm==0)VP->SetViewMode(VMI_Lit);
                else{Target->Set(TransmissionBuffers[TransmissionArm],ECVF_SetByCode);VP->SetViewMode(VMI_VisualizeBuffer);}
                TransmissionPrepared=true;ReviewAt=Now+.65;return true;
            }
            FVector2D Pixel;if(!CheckVisible(Pixel))return MacroFail(TEXT("close actual projected target root/upper no longer resolved"));
            const TCHAR* CurrentCapture=GroundTransmission?TransmissionBuffers[TransmissionArm]:MotionNames[MotionArm];
            if(!TextureReady(false)||!CaptureReady.Poll(FString(T.Label)+CurrentCapture+FString::FromInt(MacroWindSample)))return true;
            const auto* Camera=PC->PlayerCameraManager.Get();const auto Wind=Site->WindAt(GetWorld()->GetTimeSeconds());
            const FVector2D Expected=(MotionArm%2)?FVector2D(6.,2.):FVector2D::ZeroVector;
            if(FVector2D::Distance(Wind,Expected)>.03)return MacroFail(TEXT("actual owner calm/breeze did not match commanded weather"));
            TArray<double> CurrentLight;if(!Site->StudioMacroLighting(CurrentLight)||CurrentLight.Num()!=11)return MacroFail(TEXT("actual light owner evidence unavailable"));
            const auto& Lens=Camera->GetCameraCacheView().PostProcessSettings;
            CurrentLight.Add(Lens.AutoExposureBias);CurrentLight.Add(Lens.bOverride_AutoExposureBias?1.:0.);
            if(MotionArm==0&&MacroWindSample==0){
                MacroPawn=Walker->GetActorLocation();MacroEye=Camera->GetCameraLocation();MacroRotation=Camera->GetCameraRotation();WindFov=Camera->GetFOVAngle();MotionLight=CurrentLight;
            }else{
                if(FVector::Dist(MacroPawn,Walker->GetActorLocation())>.25||FVector::Dist(MacroEye,Camera->GetCameraLocation())>.25||
                   FMath::RadiansToDegrees(MacroRotation.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion()))>.025||FMath::Abs(WindFov-Camera->GetFOVAngle())>.01)
                    return MacroFail(TEXT("matched camera drifted"));
                const double Tolerances[]={.02,.02,.02,.002,.1,.002,.00001,.1,.0001,.0001,.0001,.001,0.};
                for(int32 I=0;I<CurrentLight.Num();++I){
                    const double Limit=(I==3||I==5)?Tolerances[I]*FMath::Max(1.,FMath::Abs(MotionLight[I])):Tolerances[I];
                    if(FMath::Abs(CurrentLight[I]-MotionLight[I])>Limit)return MacroFail(TEXT("actual sun/sky/fog/rain/lens state changed"));
                }
            }
            FString Fields;for(double V:CurrentLight){if(!Fields.IsEmpty())Fields+=TEXT(",");Fields+=FString::Printf(TEXT("%.8f"),V);}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MOTION_LIGHT target=%s phase=%s seq=%d actual=%s"),T.Label,MotionNames[MotionArm],MacroWindSample,*Fields);
            if(GroundTransmission){
                if(!SelectedNative(true)||!Capture(CurrentCapture,0,Pixel))return MacroFail(TEXT("exact ground transmission native material / screenshot refused"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_TRANSMISSION_VIEW target=%s buffer=%s id=%016llx actual_view=1 calm=1"),T.Label,CurrentCapture,T.Id);
                ReviewAt=Now+.2;return true; // pending request retains the actual view until completion
            }
            if(FernMotion){
                const FString PendingPath=FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("StudioGroundMacro%s%s%d.png"),T.Label,MotionNames[MotionArm],MacroWindSample);
                FVector2D FernMinPixel,FernMaxPixel;if(!TransmissionBox(FernMinPixel,FernMaxPixel))return MacroFail(TEXT("exact fern motion native bounds refused"));
                if(FPaths::FileExists(PendingPath)||!SelectedNative(true)||!Capture(MotionNames[MotionArm],MacroWindSample,Pixel)||!FScreenshotRequest::IsScreenshotRequested())return MacroFail(TEXT("exact fern motion native capture refused"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_FERN_TRANSMISSION_MOTION_BOX target=%s id=%016llx phase=%s seq=%d projected_box=%.3f,%.3f,%.3f,%.3f optical_identity=0"),T.Label,T.Id,MotionNames[MotionArm],MacroWindSample,FernMinPixel.X,FernMinPixel.Y,FernMaxPixel.X,FernMaxPixel.Y);
                FernMotionPendingShot=PendingPath;FernMotionRequestFrame=GFrameCounter;FernMotionPendingBytes=-1;ReviewAt=Now+.2;return true;
            }
            if(!Capture(MotionNames[MotionArm],MacroWindSample,Pixel))return MacroFail(TEXT("matched high-resolution frame refused"));
            if(++MacroWindSample<3){ReviewAt=Now+.8;return true;}
            if(++MotionArm<4){Advance(10,.5,15.);return true;}
            RestoreMotionWind();Advance(6,.7,20.);return true;
        }
        case 6:
        {
            if(ExplorerCrouch::Lowered(Walker)){Tap(EKeys::C);Advance(8,.8,20.);return true;}
            return MacroFail(TEXT("macro close stance disappeared before standing"));
        }
        case 8:
        {
            if(!Grounded()||Walker->bIsCrouched||Walker->GetCharacterMovement()->bWantsToCrouch)return true;
            if(GroundMotion){if(!PC->PlayerCameraManager)return MacroFail(TEXT("actual standing context camera missing"));PC->SetControlRotation((AimWorld-PC->PlayerCameraManager->GetCameraLocation()).Rotation());Advance(15,.75,20.);return true;}
            if(T.Role==20){ReleaseMacroTextures();UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MACRO_FOOT target=%s id=%016llx eligible=0 static_branch=1 contact_claim=0"),T.Label,T.Id);++TargetIndex;SeatAttempt=0;RejectedSeats.Reset();TargetBounds=FBox(ForceInit);Advance(0,.4,150.);return true;}
            WalkOrigin=Walker->GetActorLocation();
            const FVector Direction=(RootWorld-WalkOrigin).GetSafeNormal2D();
            const double Speed=Walker->GetCharacterMovement()->GetMaxSpeed(),Distance=FVector::Dist2D(RootWorld,WalkOrigin);
            double Required=0.;int32 Samples=0;
            const double Hold=Speed>0.?FMath::Clamp((Distance+35.)/Speed,.4,2.):0.;
            if(Direction.IsNearlyZero()||Hold<=0.||!DryCorridor(WalkOrigin,Direction,Hold,Required,Samples)){
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MACRO_FOOT target=%s id=%016llx eligible=0 dry_corridor=0 contact_claim=0"),T.Label,T.Id);
                ReleaseMacroTextures();++TargetIndex;SeatAttempt=0;RejectedSeats.Reset();TargetBounds=FBox(ForceInit);Advance(0,.4,150.);return true;}
            PC->SetControlRotation(Direction.Rotation());MinWalkDistance=Distance;HoldUntil=Now+Hold;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MACRO_FOOT_BEGIN target=%s id=%016llx eligible=1 dry_corridor=1 required_cm=%.3f samples=%d ordinary_input=1"),T.Label,T.Id,Required,Samples);
            GameKey(EKeys::W,true);Advance(7,0.,10.);return true;
        }
        case 7:
            MinWalkDistance=FMath::Min(MinWalkDistance,FVector::Dist2D(RootWorld,Walker->GetActorLocation()));
            if(Now<HoldUntil)return true;
            GameKey(EKeys::W,false);Advance(9,.8,15.);return true;
        case 9:
        {
            if(!Grounded())return MacroFail(TEXT("ordinary macro walk lost ground"));
            const double Moved=FVector::Dist2D(WalkOrigin,Walker->GetActorLocation());
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_MACRO_FOOT target=%s id=%016llx eligible=1 moved_cm=%.4f nearest_pawn_cm=%.4f grounded=1 contact_claim=0"),T.Label,T.Id,Moved,MinWalkDistance);
            // GroundLife's independent exact stable native proxy readback, not
            // pawn distance or a synthetic effect, is authoritative for contact.
            ReleaseMacroTextures();++TargetIndex;SeatAttempt=0;RejectedSeats.Reset();TargetBounds=FBox(ForceInit);Advance(0,.5,150.);return true;
        }
        default:return MacroFail(TEXT("unexpected macro state"));
        }
    
        });
    }
    const auto LogLow=[&](const TCHAR* Scene,double Distance){
        const APlayerCameraManager* Camera=PC->PlayerCameraManager.Get();if(!Camera)return false;
        const FVector Eye=Camera->GetCameraLocation();const auto Rotation=Camera->GetCameraRotation();
        const FVector Player=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation());
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_LOW scene=%s actual_cm=%.3f crouched=%d grounded=%d actual_xy_m=%.3f,%.3f camera_world_cm=%.3f,%.3f,%.3f yaw=%.3f pitch=%.3f"),
            Scene,Distance,int32(ExplorerCrouch::Lowered(Walker)),int32(Grounded()),Player.X*.01,Player.Y*.01,Eye.X,Eye.Y,Eye.Z,Rotation.Yaw,Rotation.Pitch);
        return true;
    };
    const auto ChooseLow=[&](const TCHAR* Scene,const FVector& Start,double Yaw,bool Audit){
        if(Audit&&!Site->StudioHydraulicContactSettled())return false;
        bool Found=false;double Best=-1.,ChosenRequired=0.;int32 ChosenSamples=0;
        AIsland::FStudioHydraulicOpportunity ChosenOpportunity;
        for(bool Right:{true,false}){
            const FVector Side=FRotator(0,Yaw+(Right?90.:-90.),0).Vector();
            double Required=0.;int32 Samples=0;if(!DryCorridor(Start,Side,1.,Required,Samples))continue;
            AIsland::FStudioHydraulicOpportunity Opportunity;
            if(Audit&&!Site->StudioHydraulicContactOpportunity(Start,Side,Required,Opportunity))continue;
            const double Score=Audit?2.*Opportunity.DryLeaves+3.*Opportunity.DryTwigs+Opportunity.Roots:0.;
            if(!Found||Score>Best){Found=true;Best=Score;ChosenRequired=Required;ChosenSamples=Samples;ChosenOpportunity=Opportunity;SideKey=Right?EKeys::D:EKeys::A;}
            if(!Audit)break;
        }
        if(!Found)return false;
        if(FCString::Strcmp(Scene,TEXT("PondOutlet"))!=0){UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_CORRIDOR scene=%s kind=low required_cm=%.2f samples=%d dry_capsule=1"),Scene,ChosenRequired,ChosenSamples);}
        else {UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_OUTLET_CORRIDOR required_cm=%.3f physical_samples=%d dry_capsule=1"),ChosenRequired,ChosenSamples);}
        if(Audit)UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_CONTACT_BEGIN scene=%s leaves=%d twigs=%d roots=%d dry_leaves=%d dry_twigs=%d weather_wet=%.6f rain=%.6f actual_opportunity=1"),
            Scene,ChosenOpportunity.Leaves,ChosenOpportunity.Twigs,ChosenOpportunity.Roots,ChosenOpportunity.DryLeaves,ChosenOpportunity.DryTwigs,ChosenOpportunity.Wet,ChosenOpportunity.Rain);
        return true;
    };
    const auto HydraulicView=[&](const TCHAR* Scene){
        if(!PC->PlayerCameraManager)return false;
        const FVector Player=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation());
        const FVector Camera=PC->PlayerCameraManager->GetCameraLocation();
        const FRotator Facing=PC->PlayerCameraManager->GetCameraRotation();
        const bool MatchedBank=FCString::Strcmp(Scene,TEXT("Bank"))==0&&FVector2D::DistSquared(FVector2D(Player.X*.01,Player.Y*.01),FVector2D(32.,24.))<.01;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_VIEW scene=%s requested_xy_m=%.3f,%.3f actual_xy_m=%.3f,%.3f camera_world_cm=%.3f,%.3f,%.3f yaw=%.3f pitch=%.3f fov=%.3f matched_bank_position=%d"),
            Scene,Anchor.LocalM.X,Anchor.LocalM.Y,Player.X*.01,Player.Y*.01,Camera.X,Camera.Y,Camera.Z,Facing.Yaw,Facing.Pitch,PC->PlayerCameraManager->GetFOVAngle(),int32(MatchedBank));
        return true;
    };
    if(Region>=int32(UE_ARRAY_COUNT(Names))){
        return StudioCoverageDispatch([&]() -> bool { // Hydraulic
        // The six original scope gates complete first. This additional shore
        // is independent evidence, not a replacement for geographic review.
        const auto LogHydraulicSeatRequest=[&](){
            const FVector ActualLocal=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_REQUEST scene=%s nominal_m=%.3f,%.3f actual_seat_m=%.3f,%.3f"),SceneName,Anchor.LocalM.X,Anchor.LocalM.Y,ActualLocal.X,ActualLocal.Y);
        };
        const auto HydraulicResidentSeat=[&](double Pitch){
            const FVector ActualLocal=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;
            int32 Near=0,Canopy=0;
            if(FVector2D::DistSquared(FVector2D(ActualLocal.X,ActualLocal.Y),Anchor.LocalM)>3.3*3.3)return -1;
            if(!Site->StudioCoverageResident(FVector2D(ActualLocal.X,ActualLocal.Y),Near,Canopy))return 0;
            if(!ResidentReseated){
                FVector Seat;if(!Site->StudioCoverageSeat(Anchor.LocalM,Walker,Seat)||!Walker->TeleportTo(Seat,FRotator(0,Anchor.LookYaw,0),false,false))return -1;
                PC->SetControlRotation(FRotator(Pitch,Anchor.LookYaw,0));ResidentReseated=true;
                return 0; // Actual final seat may cross a tile boundary: recheck full radius.
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_SEAT_RESIDENCY scene=%s nominal_m=%.3f,%.3f actual_seat_m=%.3f,%.3f near=%d canopy=%d required_near_radius=4 required_canopy_radius=8"),SceneName,Anchor.LocalM.X,Anchor.LocalM.Y,ActualLocal.X,ActualLocal.Y,Near,Canopy);
            return 1;
        };
        const auto HydraulicSeatStillNearby=[&](){
            const FVector ActualLocal=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;
            return FVector2D::DistSquared(FVector2D(ActualLocal.X,ActualLocal.Y),Anchor.LocalM)<=3.3*3.3;
        };
        const auto ShoreShot=[](const TCHAR* Name){
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,true,false);
        };
        switch(ReviewIndex){
        case 0:{
            ResidentReseated=false;
            if(!Site->StudioHydraulicShoreProbe(Anchor))return Fail(TEXT("actual dry shore anchor absent"));
            FVector Seat;if(!Site->StudioCoverageSeat(Anchor.LocalM,Walker,Seat)||!Walker->TeleportTo(Seat,FRotator(0,Anchor.LookYaw,0),false,false))return Fail(TEXT("actual shore seat refused"));
            PC->SetControlRotation(FRotator(0,Anchor.LookYaw,0));LogHydraulicSeatRequest();Next(1.);return true;}
        case 1:{
            const int32 Seated=HydraulicResidentSeat(-4.);
            if(Seated<0)return Fail(TEXT("actual shore collision after stream"));
            if(Seated==0)return true;
            ResidentFrame=GFrameCounter;Next(2.);return true;}
        case 2:
            if(!Grounded()||GFrameCounter<ResidentFrame+180||!Site->StudioGroundTextureReadback(TEXT("HydraulicShore"),false)||!IsCaptureReady(TEXT("Wide")))return true;
            if(!HydraulicSeatStillNearby()||!Site->StudioHydraulicWaterWitness(Anchor,TEXT("Shore"))||!HydraulicView(TEXT("Shore")))return Fail(TEXT("actual shore section/contact witness"));
            ShoreShot(TEXT("StudioHydraulicShoreWide.png"));Next(.7);return true;
        case 3:{
            LocalWalkStart=Walker->GetActorLocation();bool Found=false;double Required=0.;int32 Samples=0;
            for(double Offset:{90.,-90.,135.,-135.,180.}){
                const FRotator Heading(0,Anchor.LookYaw+Offset,0);
                if(!DryCorridor(LocalWalkStart,Heading.Vector(),1.3,Required,Samples))continue;
                PC->SetControlRotation(Heading);Found=true;break;
            }
            if(!Found)return Fail(TEXT("actual complete dry shore walking corridor absent"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_SHORE_CORRIDOR required_cm=%.3f physical_samples=%d"),Required,Samples);
            GameKey(EKeys::W,true);Next(1.3);return true;}
        case 4:{
            GameKey(EKeys::W,false);
            if(!IsCaptureReady(TEXT("Walked")))return true;
            const double Actual=FVector::Dist2D(LocalWalkStart,Walker->GetActorLocation());
            if(Actual<100.||!Grounded())return Fail(TEXT("actual shore walk obstructed or wet"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_SHORE_PASS actual_walk_cm=%.3f dry=1 actual_input=1"),Actual);
            ShoreShot(TEXT("StudioHydraulicShoreWalked.png"));Next(.7);return true;}
        case 5:
            if(HydraulicClose){Next(.1);return true;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6"));
            FPlatformMisc::RequestExit(false);return false;
        case 6:{
            ResidentReseated=false;PondCrouchRequested=false;PondGateLogAt=0.;PondActualCrouchAt=0.;
            if(!Site->StudioHydraulicOutletProbe(Outlet))return Fail(TEXT("actual connected pond outlet dry anchor absent"));
            Anchor=Outlet.View;FVector Seat;
            if(!Site->StudioCoverageSeat(Anchor.LocalM,Walker,Seat)||!Walker->TeleportTo(Seat,FRotator(0,Anchor.LookYaw,0),false,false))return Fail(TEXT("actual outlet seat refused"));
            PC->SetControlRotation(FRotator(-35,Anchor.LookYaw,0));LogHydraulicSeatRequest();Next(1.);return true;}
        case 7:{
            const int32 Seated=HydraulicResidentSeat(-35.);
            if(Seated<0)return Fail(TEXT("actual outlet post-residency seating"));
            if(Seated==0)return true;
            // TeleportTo may leave the previous movement mode/floor cached.
            // The ordinary crouch owner rejects input before real floor support.
            ResidentFrame=GFrameCounter;Next(2.);return true;}
        case 8:{
            const auto* Move=Walker->GetCharacterMovement();
            const auto Contact=Site->SampleEnvironment(Walker->GetActorLocation());
            const bool Dry=Contact.bValid&&!Contact.Water.Valid;
            const bool Walking=Move&&Move->IsMovingOnGround();
            const bool Walkable=Move&&Move->CurrentFloor.IsWalkableFloor();
            const bool Frames=GFrameCounter>=ResidentFrame+180;
            const bool Crouched=Walker->bIsCrouched;
            const bool Wants=Move&&Move->bWantsToCrouch;
            const bool FloorReady=Dry&&Walking&&Walkable&&Frames;
            if(!Crouched||!Wants)PondActualCrouchAt=0.;
            else if(PondActualCrouchAt<=0.)PondActualCrouchAt=Now;
            const bool StanceSettled=PondActualCrouchAt>0.&&Now>=PondActualCrouchAt+.35;
            const bool TextureChecked=FloorReady&&PondCrouchRequested&&Crouched&&Wants&&StanceSettled;
            const bool TextureReady=TextureChecked&&Site->StudioGroundTextureReadback(TEXT("HydraulicPondOutlet"),false);
            const bool CaptureReadyNow=TextureReady&&IsCaptureReady(TEXT("Low"));
            if(Now>=PondGateLogAt||CaptureReadyNow){
                PondGateLogAt=Now+5.;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_POND_GATE frame=%llu floor_valid=%d water=%d moving_ground=%d walkable_floor=%d resident_frames=%llu crouch_requested=%d crouched=%d wants=%d stance_settled=%d texture_checked=%d texture_ready=%d capture_ready=%d"),
                    static_cast<unsigned long long>(GFrameCounter),int32(Contact.bValid),int32(Contact.Water.Valid),int32(Walking),int32(Walkable),static_cast<unsigned long long>(GFrameCounter-ResidentFrame),int32(PondCrouchRequested),int32(Crouched),int32(Wants),int32(StanceSettled),int32(TextureChecked),int32(TextureReady),int32(CaptureReadyNow));
            }
            if(!PondCrouchRequested){
                if(!FloorReady)return true;
                if(Crouched||Wants)return Fail(TEXT("actual outlet standing precondition absent"));
                // Exactly one normal bound-key action after actual dry support;
                // never force capsule size, movement mode or stance intent.
                Tap(EKeys::C);PondCrouchRequested=true;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_POND_CROUCH input=1 dry=1 grounded=1 walkable_floor=1 frame=%llu"),static_cast<unsigned long long>(GFrameCounter));
                return true;
            }
            if(!CaptureReadyNow)return true;
            if(!HydraulicSeatStillNearby()||!Site->StudioHydraulicOutletContact(Outlet)||!LogLow(TEXT("PondOutletBefore"),0.))return Fail(TEXT("actual connected pond outlet contact"));
            ShoreShot(TEXT("StudioHydraulicPondOutletLow.png"));Next(.7);return true;}
        case 9:
            if(!Site->StudioHydraulicContactSettled())return true;
            GroundWalkStart=Walker->GetActorLocation();
            if(!ChooseLow(TEXT("PondOutlet"),GroundWalkStart,Anchor.LookYaw,true))return Fail(TEXT("actual outlet low dry corridor absent"));
            GameKey(SideKey,true);Next(1.);return true;
        case 10:{
            GameKey(SideKey,false);if(!IsCaptureReady(TEXT("Shifted")))return true;const double Moved=FVector::Dist2D(GroundWalkStart,Walker->GetActorLocation());
            if(Moved<25.||!Grounded()||!ExplorerCrouch::Lowered(Walker)||!LogLow(TEXT("PondOutlet"),Moved))return Fail(TEXT("actual outlet low lateral motion"));
            ShoreShot(TEXT("StudioHydraulicPondOutletShifted.png"));Next(1.);return true;}
        case 11:
            if(!Site->StudioHydraulicContactSettled())return true;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_CONTACT_END scene=PondOutlet settled=1"));
            Tap(EKeys::C);Next(.7);return true;
        case 12:
            if(ShrubPopulationWitness){
                // The original eight region route has already been performed.
                // This additional actual suitable habitat is not substituted
                // for the ordinary Bank, Offtrail or hydraulic scenes.
                FVector HabitatSeat;
                if(!Site->StudioShrubPopulationHabitat(ShrubPopAnchor,HabitatSeat,Walker)||
                    !Walker->TeleportTo(HabitatSeat,FRotator::ZeroRotator,false,false))return Fail(TEXT("known shrub habitat physical seat unavailable"));
                Walker->GetCharacterMovement()->StopMovementImmediately();ShrubPopTriedSeats.Reset();ShrubPopId=0;Next(1.);return true;
            }
            if(WildwoodStudio::HanamiPreview02GroupedScope()){
                const auto* Movement=Walker->GetCharacterMovement();
                if(!Movement||ExplorerCrouch::Lowered(Walker)||Movement->bWantsToCrouch||!Grounded()||PC->GetViewTarget()!=Walker)return true;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6"));
                if(!WildwoodStudio::HanamiPreview02AdvanceGrouped(WildwoodStudio::HanamiPreview02::GroupPhase::Geography,GFrameCounter))return Fail(TEXT("grouped eight-region handoff refused"));
                ReviewAt=Now+.2;StageDeadline=0.;return true;
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6"));
            FPlatformMisc::RequestExit(false);return false;
        case 13:{
            if(!ShrubPopulationWitness)return Fail(TEXT("unexpected shrub habitat diagnostic"));
            const FVector Local=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;int32 Near=0,Far=0;
            if(!Grounded()||!Site->StudioCoverageResident(FVector2D(Local.X,Local.Y),Near,Far))return true;
            if(!Site->StudioShrubPopulationTarget(ShrubPopAnchor,Walker,ShrubPopTargetSeat,ShrubPopRoot,ShrubPopId,TArrayView<const FVector>(ShrubPopTriedSeats)))return Fail(TEXT("actual suitable shrub habitat has no admitted A placement and physical observer seat"));
            if(!Walker->TeleportTo(ShrubPopTargetSeat,FRotator(0,(ShrubPopRoot-ShrubPopTargetSeat).Rotation().Yaw,0),false,false))return Fail(TEXT("actual populated shrub observer seat refused"));
            Walker->GetCharacterMovement()->StopMovementImmediately();ShrubPopTriedSeats.Add(ShrubPopTargetSeat);
            if(!Session->Preferences.IsValid())return Fail(TEXT("actual shrub observer FOV owner unavailable"));
            ShrubPopReturnFov=Session->Preferences->Options.FieldOfView;Session->Preferences->Options.FieldOfView=65;
            ShrubPopTextures.Reset();
            for(const TCHAR* TextureName:{TEXT("T_ARM"),TEXT("T_Alpha"),TEXT("T_Diffuse"),TEXT("T_NormalGL")}){
                const FString TexturePath=FString::Printf(TEXT("/Game/Foundry/StudioBankBotanyCC0/shrub_03/Textures/%s.%s"),TextureName,TextureName);
                auto* Texture=FindObject<UTexture2D>(nullptr,*TexturePath);if(!Texture||Texture->GetImportedSize()!=FIntPoint(2048,2048))return Fail(TEXT("actual populated shrub exact texture unavailable"));
                Texture->SetForceMipLevelsToBeResident(60.f);ShrubPopTextures.Add(Texture);
            }
            if(!PC->FirstPersonWalk())PC->ToggleView();
            ShrubPopAimSet=false;ShrubPopCrouchAt=0.;ShrubPopCrouchInputAt=0.;Next(1.);return true;}
        case 14:{
            const auto* Camera=PC->PlayerCameraManager.Get();const auto* Move=Walker->GetCharacterMovement();const auto* Source=Shrub::Source(0);
            const FVector Local=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;int32 Near=0,Far=0;
            FVector ReadRoot;
            if(!Grounded()||!Move||!Move->CurrentFloor.IsWalkableFloor()||!Site->StudioCoverageResident(FVector2D(Local.X,Local.Y),Near,Far))return true;
            if(!Source||!Camera||!Site->StudioShrubPopulationReadTarget(ShrubPopId,ReadRoot)||FVector::Dist(ReadRoot,ShrubPopRoot)>.01||
                FVector::Dist2D(ShrubPopRoot,Walker->GetActorLocation())<80.||FVector::Dist2D(ShrubPopRoot,Walker->GetActorLocation())>150.)return Fail(TEXT("actual selected populated shrub root/observer changed"));
            if(!Walker->bIsCrouched||!Move->IsCrouching()||!Move->bWantsToCrouch){
                if(!Move->bWantsToCrouch&&(ShrubPopCrouchInputAt<=0.||Now>ShrubPopCrouchInputAt+2.)){Tap(EKeys::C);ShrubPopCrouchInputAt=Now;}ShrubPopCrouchAt=0.;ReviewAt=Now+.4;return true;}
            if(ShrubPopCrouchAt<=0.){ShrubPopCrouchAt=Now;return true;}
            if(Now<ShrubPopCrouchAt+.35||!PC->FirstPersonWalk()||FMath::Abs(Camera->GetFOVAngle()-65.)>.05)return true;
            if(!ShrubPopAimSet){PC->SetControlRotation((ShrubPopRoot+FVector(0,0,Source->HeightCm*.45)-Camera->GetCameraLocation()).Rotation());ShrubPopAimSet=true;ReviewAt=Now+.7;return true;}
            FVector2D RootPx,Low,High[2];const auto* VP=GetWorld()->GetGameViewport();
            if(!VP||!VP->Viewport||VP->Viewport->GetSizeXY()!=FIntPoint(1280,720))return Fail(TEXT("actual population close viewport mismatch"));
            const auto InFrame=[&](const FVector& Point,FVector2D& Px){return PC->ProjectWorldLocationToScreen(Point,Px,false)&&Px.X>=48.&&Px.X<=1232.&&Px.Y>=40.&&Px.Y<=680.;};
            const auto Visible=[&](const FVector& Src,FVector2D& Px){const FVector W=ShrubPopRoot+Src-Source->ActualRoot;FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioPopShrubSight),true,Walker);
                return InFrame(W,Px)&&(!GetWorld()->LineTraceSingleByChannel(Hit,Camera->GetCameraLocation(),W,ECC_Visibility,Params)||FVector::Dist(Hit.ImpactPoint,W)<=1.)&&Site->StudioMacroClearView(Camera->GetCameraLocation(),W,ShrubPopId);};
            if(!InFrame(ShrubPopRoot,RootPx)||!Visible(Source->LowerStem,Low)||!Visible(Source->Upper[0],High[0])||!Visible(Source->Upper[1],High[1])||
                FVector2D::Distance(Low,High[0])<32.||FVector2D::Distance(Low,High[1])<32.||FVector2D::Distance(High[0],High[1])<10.){
                UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_FRAMING_REJECT id=%016llx tried=%d"),static_cast<unsigned long long>(ShrubPopId),ShrubPopTriedSeats.Num());
                if(ShrubPopTriedSeats.Num()>=16||!Site->StudioShrubPopulationTarget(ShrubPopAnchor,Walker,ShrubPopTargetSeat,ShrubPopRoot,ShrubPopId,TArrayView<const FVector>(ShrubPopTriedSeats))||
                    !Walker->TeleportTo(ShrubPopTargetSeat,FRotator(0,(ShrubPopRoot-ShrubPopTargetSeat).Rotation().Yaw,0),false,false))return Fail(TEXT("actual populated shrub close root/upper source projection occluded at all bounded physical seats"));
                Walker->GetCharacterMovement()->StopMovementImmediately();ShrubPopTriedSeats.Add(ShrubPopTargetSeat);ShrubPopAimSet=false;ShrubPopCrouchAt=0.;ShrubPopCrouchInputAt=0.;ReviewAt=Now+.7;return true;
            }
            for(const auto& WeakTexture:ShrubPopTextures){const auto* T=WeakTexture.Get();if(!T||!T->GetResource()||T->IsDefaultTexture()||T->GetNumMips()<=0||T->GetNumResidentMips()!=T->GetNumMips())return true;}
            if(ShrubPopTextures.Num()!=4||!CaptureReady.Poll(TEXT("ShrubPopulationHabitatClose")))return true;
            const FString Path=FPaths::ProjectSavedDir()/TEXT("Screenshots/StudioShrubPopulationHabitatClose.png");
            if(FPaths::FileExists(Path))return Fail(TEXT("fresh populated shrub screenshot required"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_HABITAT_CAPTURE id=%016llx root_px=%.4f,%.4f stem_px=%.4f,%.4f upper0_px=%.4f,%.4f upper1_px=%.4f,%.4f fov=65 frame=%llu actual_registered=1 ground=1 textures_full=4 optical_motion=0"),
                static_cast<unsigned long long>(ShrubPopId),RootPx.X,RootPx.Y,Low.X,Low.Y,High[0].X,High[0].Y,High[1].X,High[1].Y,static_cast<unsigned long long>(GFrameCounter));
            ShrubPopEye=Camera->GetCameraLocation();ShrubPopAim=Camera->GetCameraRotation();ShrubPopPawn=Walker->GetActorLocation();
            ShrubPopRequestFrame=GFrameCounter;ShrubPopShotBytes=-1;FScreenshotRequest::RequestScreenshot(Path,false,false);if(!FScreenshotRequest::IsScreenshotRequested())return Fail(TEXT("actual populated shrub screenshot request failed"));
            Next(.5);return true;}
        case 15:{
            const FString Path=FPaths::ProjectSavedDir()/TEXT("Screenshots/StudioShrubPopulationHabitatClose.png");const int64 Bytes=IFileManager::Get().FileSize(*Path);FVector RootNow;
            const auto* Camera=PC->PlayerCameraManager.Get();if(!Grounded()||!Walker->bIsCrouched||!Walker->GetCharacterMovement()->IsCrouching()||!PC->FirstPersonWalk()||!Camera||FMath::Abs(Camera->GetFOVAngle()-65.)>.05||
                FVector::Dist(ShrubPopEye,Camera->GetCameraLocation())>.25||FVector::Dist(ShrubPopPawn,Walker->GetActorLocation())>.25||FMath::RadiansToDegrees(ShrubPopAim.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion()))>.025||
                !Site->StudioShrubPopulationReadTarget(ShrubPopId,RootNow)||FVector::Dist(RootNow,ShrubPopRoot)>.01)return Fail(TEXT("actual populated shrub capture owner changed"));
            if(Bytes<=8192||Bytes!=ShrubPopShotBytes||GFrameCounter<=ShrubPopRequestFrame){ShrubPopShotBytes=Bytes;ReviewAt=Now+.2;return true;}
            if(!Session->Preferences.IsValid())return Fail(TEXT("actual populated shrub FOV restore owner unavailable"));
            Session->Preferences->Options.FieldOfView=ShrubPopReturnFov;for(auto& W:ShrubPopTextures)if(auto* T=W.Get())T->SetForceMipLevelsToBeResident(0.f);ShrubPopTextures.Reset();
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_HABITAT_PASS id=%016llx request_frame=%llu complete_frame=%llu bytes=%lld actual_capture=1 native_root=1 optical_motion=0 release=0"),
                static_cast<unsigned long long>(ShrubPopId),static_cast<unsigned long long>(ShrubPopRequestFrame),static_cast<unsigned long long>(GFrameCounter),Bytes);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6"));FPlatformMisc::RequestExit(false);return false;}
        default:return Fail(TEXT("unexpected hydraulic shore state"));
        }
    
        });
    }
    const auto CameraPose=[&](){return PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation():Walker->GetActorLocation();};
    const auto GetCVar=[](const TCHAR* Name){const auto* V=IConsoleManager::Get().FindConsoleVariable(Name);return V?V->GetInt():-999;};
    const auto ReadLighting=[&](){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_LIGHT scene=%s rt=%d rt_enable=%d lumen_hw=%d gi_method=%d vsm=%d volumetric=%d adaptation=%d"),
            Names[Region],GetCVar(TEXT("r.RayTracing")),GetCVar(TEXT("r.RayTracing.Enable")),GetCVar(TEXT("r.Lumen.HardwareRayTracing")),
            GetCVar(TEXT("r.DynamicGlobalIlluminationMethod")),GetCVar(TEXT("r.Shadow.Virtual.Enable")),GetCVar(TEXT("r.VolumetricFog")),GetCVar(TEXT("r.EyeAdaptationQuality")));
    };
    return StudioCoverageDispatch([&]() -> bool { // General
    switch(ReviewIndex)
    {
    case 0:
    {
        WideDiagnosticsDone=false;ResidentReseated=false;MatchedNeighborStage=0;MatchedLowHalf=0.;
        if(Region==5)Anchor=FirstAnchor;
        else if(!Site->StudioCoverageProbe(Region,TArrayView<const FVector2D>(Chosen),Anchor))return Fail(TEXT("actual habitat anchor absent"));
        if(Region==0)FirstAnchor=Anchor;
        if(FParse::Param(Args,TEXT("StudioRockShelfSiteWitness")))
            UE_LOG(LogTemp,Display,TEXT("STUDIO_ROCK_SHELF_ROUTE_NOMINAL scene=%s xy_m=%.3f,%.3f"),Names[Region],Anchor.LocalM.X,Anchor.LocalM.Y);
        FVector Seat;if(!Site->StudioCoverageSeat(Anchor.LocalM,Walker,Seat))return Fail(TEXT("actual terrain seat not found"));
        // Actual diagnostic reposition only, preserving world generation and
        // never pretending to have walked between distant sites.
        if(!Walker->TeleportTo(Seat,FRotator(0,Anchor.LookYaw,0),false,false))return Fail(TEXT("diagnostic seat refused"));
        PC->SetControlRotation(FRotator(0,Anchor.LookYaw,0));
        const FVector ActualLocal=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_REQUEST scene=%s nominal_m=%.3f,%.3f actual_seat_m=%.3f,%.3f"),Names[Region],Anchor.LocalM.X,Anchor.LocalM.Y,ActualLocal.X,ActualLocal.Y);
        if(Region<5)Chosen.Add(Anchor.LocalM);Next(1.);break;
    }
    case 1:
    {
        const FVector ActualLocal=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;
        int32 Near=0,Canopy=0;
        // Full 4/8-radius gate around actual player/camera seat, not the
        // nearby nominal probe which may cross a signed tile boundary.
        if(FVector2D::DistSquared(FVector2D(ActualLocal.X,ActualLocal.Y),Anchor.LocalM)>FMath::Square(Region==3&&FParse::Param(Args,TEXT("StudioRockShelfSiteWitness"))?.10:3.3))return Fail(TEXT("actual seat left requested terrain neighborhood"));
        if(!Site->StudioCoverageResident(FVector2D(ActualLocal.X,ActualLocal.Y),Near,Canopy))return true;
        if(!ResidentReseated){
            FVector Seat;if(!Site->StudioCoverageSeat(Anchor.LocalM,Walker,Seat))return Fail(TEXT("actual collision after resident art"));
            if(!Walker->TeleportTo(Seat,FRotator(0,Anchor.LookYaw,0),false,false))return Fail(TEXT("resident seat refused"));
            PC->SetControlRotation(FRotator(-4,Anchor.LookYaw,0));ResidentReseated=true;
            return true; // Re-check full actual final seat residency before screenshot.
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_SEAT_RESIDENCY scene=%s nominal_m=%.3f,%.3f actual_seat_m=%.3f,%.3f near=%d canopy=%d required_near_radius=4 required_canopy_radius=8"),Names[Region],Anchor.LocalM.X,Anchor.LocalM.Y,ActualLocal.X,ActualLocal.Y,Near,Canopy);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_ANCHOR scene=%s xy_m=%.3f,%.3f height_m=%.3f slope=%.4f wet_distance_m=%.2f canopy=%.3f fern=%.3f rock=%.3f moisture=%.3f exposure=%.3f near_tiles=%d canopy_tiles=%d diagnostic=1"),
            Names[Region],Anchor.LocalM.X,Anchor.LocalM.Y,Anchor.HeightM,Anchor.Slope,Anchor.WetDistanceM,Anchor.Canopy,Anchor.Fern,Anchor.Rock,Anchor.Moisture,Anchor.Exposure,Near,Canopy);
        ResidentFrame=GFrameCounter;Next(2.);break;
    }
    case 2:
        if(!Grounded()||GFrameCounter<ResidentFrame+180)return true;
        {const FVector ActualLocal=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())*.01;
         if(FVector2D::DistSquared(FVector2D(ActualLocal.X,ActualLocal.Y),Anchor.LocalM)>FMath::Square(Region==3&&FParse::Param(Args,TEXT("StudioRockShelfSiteWitness"))?.10:3.3))return Fail(TEXT("settled seat left requested terrain neighborhood"));}
        if(!WideDiagnosticsDone){const FString Stage=FString(TEXT("Coverage"))+Names[Region];
        const bool GroundTexturesReady=Site->StudioGroundTextureReadback(Stage,false);
        if(!GroundTexturesReady&&HabitatOptics){
            static double NextHabitatWaitLog=0.;
            if(Now>=NextHabitatWaitLog){NextHabitatWaitLog=Now+10.;Site->StudioGroundTextureReadback(Stage,true);}
        }
        if(!GroundTexturesReady||!IsCaptureReady(TEXT("Wide")))return true;
        if(!Site->StudioCoverageArtWitness(Anchor,Names[Region]))return Fail(TEXT("actual resident terrain/asset seat witness missing"));
        if(Hydraulic&&!HydraulicView(Names[Region]))return Fail(TEXT("actual hydraulic camera readback"));
        if(!Site->StudioGroundTextureReadback(Stage,true)&&FParse::Param(Args,TEXT("StudioWaterLocalAirWitness")))return Fail(TEXT("actual shared near-surface owner wind witness"));
        WildwoodStudio::ForestArt::LogNativeResidency(*Site,Stage);WildwoodStudio::ReadStudioWoodRepresentation(*Site,Stage);
        if((Region==0||Region==3)&&!WildwoodStudio::MeasureStudioSkyVisibility(*Site,*Walker,Names[Region]))return Fail(TEXT("actual sky depth calibration/hemisphere"));
        if((Region==0||Region==3)&&FParse::Param(Args,TEXT("StudioGroundSkyReceiver"))){auto* Terrain=Site->FindComponentByClass<UGenesisTerrain>();if(!Terrain||!WildwoodStudio::MeasureStudioGroundSkyReceiver(*Site,*Walker,*Terrain,Names[Region]))return Fail(TEXT("actual physical ground-normal sky receiver"));}
        WideDiagnosticsDone=true;return true;}
        if(!IsCaptureReady(TEXT("WidePostDiagnostic")))return true;
        ReadLighting();
        if(GustSeries&&Region==1){
            ReviewIndex=250;ReviewAt=0.;StageDeadline=Now+90.;return true;
        }
        if(Temporal1600){
            auto* MotionVP=GetWorld()->GetGameViewport();
            if(Region!=0||!MotionVP||!MotionVP->Viewport||MotionVP->Viewport->GetSizeXY()!=FIntPoint(2560,1600)||!PC->PlayerCameraManager)return Fail(TEXT("actual temporal viewport admission"));
            const auto& MotionLens=PC->PlayerCameraManager->GetCameraCacheView().PostProcessSettings;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_CAMERA_CACHE phase=Pan frame=%llu blur=%.6f max=%.6f override=%d"),GFrameCounter,MotionLens.MotionBlurAmount,MotionLens.MotionBlurMax,int32(MotionLens.bOverride_MotionBlurAmount));
            MotionSeat=Walker->GetActorLocation();MotionWindow.Begin(TEXT("Pan"),Now);
            ReviewIndex=100;ReviewAt=0.;StageDeadline=Now+20.;return true;
        }
        if(SlopeSequenceRequested&&Region==3)return StartSlopeSequence(TEXT("Wide"),3);
        Shot(TEXT("Wide"));
        // Explicit rich raw fixture only: the actual existing wide Bank/Raised
        // camera, no new anchor, to separate exposed rock from authored soil.
        if(TerrainRoleScope&&TerrainRawScope&&(Region==0||Region==1||Region==2)&&FParse::Param(Args,TEXT("StudioHanamiPreview02RichMapComposite"))){
            TInlineComponentArray<UGenesisTerrain*> Roles(Site);UMaterialInstanceDynamic* MID=nullptr;
            for(auto* Terrain:Roles){if(!IsValid(Terrain)||Terrain->GetOwner()!=Site||!Terrain->IsRegistered()||Terrain->GetNumSections()!=1)continue;auto* M=Cast<UMaterialInstanceDynamic>(Terrain->GetMaterial(0));if(!StudioCoverageSubstrateMaterialMatches(M,false))continue;if(MID)return Fail(TEXT("ambiguous wide substrate material"));MID=M;}
            auto* Camera=PC->PlayerCameraManager.Get();float Mode=-1.f;
            const auto Env=Site->SampleEnvironment(Walker->GetActorLocation());const bool DrySeat=Grounded()&&Env.bValid&&!Env.Water.Valid;
            const bool ModeRead=MID&&MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioWeightDebug")),Mode);
            if(!MID||!Camera||!DrySeat||!ModeRead||Mode!=0.f){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_SUBSTRATE_WIDE_REFUSED mid=%d camera=%d dry_seat=%d env_valid=%d water=%d mode_read=%d mode=%.6f"),int32(MID!=nullptr),int32(Camera!=nullptr),int32(DrySeat),int32(Env.bValid),int32(Env.Water.Valid),int32(ModeRead),Mode);return Fail(TEXT("wide substrate actual dry pose/material refused"));}
            TerrainRoleMID=MID;TerrainRawEye=Camera->GetCameraLocation();TerrainRawAim=Camera->GetCameraRotation();TerrainRawFov=Camera->GetFOVAngle();TerrainRoleSetFrame=GFrameCounter;TerrainRoleRequestFrame=0;ReviewIndex=275;ReviewAt=Now+.25;StageDeadline=Now+45.;return true;
        }
        if(TerrainRawScope&&Region==4){
            if(TerrainRawDone||!PC->PlayerCameraManager||!Grounded())return Fail(TEXT("terrain raw Offtrail camera refused"));
            if(!StudioCoverageBeginTerrainRaw(*PC->PlayerCameraManager.Get(),TerrainRawEye,TerrainRawAim,TerrainRawFov,TerrainRawRequestFrame))return Fail(TEXT("terrain raw queue busy"));
            ReviewIndex=270;ReviewAt=Now;StageDeadline=Now+45.;return true;
        }
        if(DirectKeyStudy&&Region==0){ReviewIndex=210;ReviewAt=Now+.7;StageDeadline=Now+25.;return true;}
        Next(.7);break;
    case 270:
    {
        if(!TerrainRawScope||Region!=4||TerrainRawDone||!PC->PlayerCameraManager||!Grounded()){Radiance::HanamiTerrainRaw::Cancel();return Fail(TEXT("terrain raw scope/seat lost"));}
        const TCHAR* RawError=nullptr;
        const auto RawState=StudioCoveragePollTerrainRaw(*PC->PlayerCameraManager.Get(),TerrainRawEye,TerrainRawAim,TerrainRawFov,TerrainRawRequestFrame,TerrainRawDone,RawError);
        if(RawState==EStudioCoverageRawState::Pending)return true;
        if(RawState==EStudioCoverageRawState::Failed)return Fail(RawError);
        if(TerrainRoleScope){TInlineComponentArray<UGenesisTerrain*> Roles(Site);UMaterialInstanceDynamic* RoleMID=nullptr;
            for(auto* Terrain:Roles){if(!IsValid(Terrain)||Terrain->GetOwner()!=Site||!Terrain->IsRegistered()||Terrain->GetNumSections()!=1)continue;auto* M=Cast<UMaterialInstanceDynamic>(Terrain->GetMaterial(0));if(!StudioCoverageSubstrateMaterialMatches(M,false))continue;if(RoleMID)return Fail(TEXT("ambiguous role witness material"));RoleMID=M;}
            float Mode=-1.f;if(!RoleMID||!RoleMID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioWeightDebug")),Mode)||Mode!=0.f)return Fail(TEXT("role witness exact prior scalar refused"));
            TerrainRoleMID=RoleMID;RoleMID->SetScalarParameterValue(TEXT("StudioWeightDebug"),5.f);TerrainRoleSetFrame=GFrameCounter;TerrainRoleRequestFrame=0;ReviewIndex=271;ReviewAt=Now+.25;StageDeadline=Now+45.;return true;
        }
        Wall.Reset();Game.Reset();Gpu.Reset();PriorFrame=0;PriorWall=0.;Drop=0;
        GeoFrameWitness.Reset(180); // preserve the true earlier Wide request provenance; sampling starts afresh
        ReviewIndex=3;ReviewAt=Now+.7;StageDeadline=Now+40.;return true;
    }
    case 271:
    {
        auto* RoleMID=TerrainRoleMID.Get();auto* Camera=PC->PlayerCameraManager.Get();float Mode=-1.f;
        if(!TerrainRoleScope||!TerrainRawDone||Region!=4||!RoleMID||!Camera||!Grounded()||!RoleMID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioWeightDebug")),Mode)||Mode!=5.f||FVector::Dist(Camera->GetCameraLocation(),TerrainRawEye)>.25||FMath::RadiansToDegrees(TerrainRawAim.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion()))>.1||FMath::Abs(Camera->GetFOVAngle()-TerrainRawFov)>.03)return Fail(TEXT("role witness actual pose/scalar refused"));
        if(!TerrainRoleRequestFrame){if(GFrameCounter<TerrainRoleSetFrame+4)return true;TerrainRoleRequestFrame=GFrameCounter;if(!Radiance::HanamiTerrainRaw::Request({0x48545202u,TerrainRawEye,TerrainRawAim.Vector(),TerrainRawFov}))return Fail(TEXT("role witness queue busy"));return true;}
        Radiance::HanamiTerrainRaw::FResult Readback;if(!Radiance::HanamiTerrainRaw::Poll(0x48545202u,Readback))return true;
        if(Readback.Frame<TerrainRoleRequestFrame||Readback.Size!=FIntPoint(1280,720)||Readback.Planes.Num()!=5||FVector::Dist(Readback.Eye,TerrainRawEye)>.25||FVector::DotProduct(Readback.Direction,TerrainRawAim.Vector())<.999998||FMath::Abs(Readback.Fov-TerrainRawFov)>.1)return Fail(TEXT("role witness actual main family refused"));
        const auto& C=Readback.Planes[2];const auto& Depth=Readback.Planes[4];if(C.Name!=FName(TEXT("GBufferC"))||C.Format!=int32(PF_B8G8R8A8)||!C.SRGB||C.Bytes.Num()!=1280*720*4||Depth.Name!=FName(TEXT("DeviceDepthR32"))||Depth.Format!=int32(PF_R32_FLOAT)||Depth.Bytes.Num()!=1280*720*4)return Fail(TEXT("role witness actual packed format refused"));
        for(int32 K=0;K<Depth.Bytes.Num();K+=sizeof(float)){float Z=0;FMemory::Memcpy(&Z,Depth.Bytes.GetData()+K,sizeof(float));if(!FMath::IsFinite(Z)||Z<0.f||Z>1.f)return Fail(TEXT("role witness physical depth refused"));}
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("Screenshots"),CPath=Folder/TEXT("OfftrailRoleC.bin"),DPath=Folder/TEXT("OfftrailRoleDepthR32.bin");
        if(FPaths::FileExists(CPath)||FPaths::FileExists(DPath)||!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(C.Bytes.GetData(),C.Bytes.Num()),*CPath)||!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Depth.Bytes.GetData(),Depth.Bytes.Num()),*DPath))return Fail(TEXT("role witness fresh raster write refused"));
        RoleMID->SetScalarParameterValue(TEXT("StudioWeightDebug"),0.f);if(!RoleMID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioWeightDebug")),Mode)||Mode!=0.f)return Fail(TEXT("role witness restore refused"));TerrainRoleMID.Reset();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TERRAIN_ROLE_COMPLETE scene=Offtrail set_frame=%llu request_frame=%llu render_frame=%llu completion_frame=%llu c_format=2 srgb=1 depth_format=13 width=1280 height=720 r_moss_litter=1 g_rock=1 b_remaining=1 debug_mode=5 restored=1 depth_z=%.12g,%.12g,%.12g,%.12g visual_claim=0 release=0"),TerrainRoleSetFrame,TerrainRoleRequestFrame,Readback.Frame,GFrameCounter,Readback.Z.X,Readback.Z.Y,Readback.Z.Z,Readback.Z.W);
        FString FinishArm;
        if(FParse::Value(Args,TEXT("StudioHanamiPreview02RockMossFinish="),FinishArm)){
            float Active=-1.f;
            if(!StudioCoverageSubstrateMaterialMatches(RoleMID,true)||
               (FinishArm!=TEXT("reference")&&FinishArm!=TEXT("candidate"))||!RoleMID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioRockMossFinishActive")),Active)||Active!=(FinishArm==TEXT("candidate")?1.f:0.f))return Fail(TEXT("moss optical witness actual independent material arm refused"));
            TerrainRoleMID=RoleMID;RoleMID->SetScalarParameterValue(TEXT("StudioWeightDebug"),6.f);TerrainRoleSetFrame=GFrameCounter;TerrainRoleRequestFrame=0;ReviewIndex=272;ReviewAt=Now+.25;StageDeadline=Now+45.;return true;
        }
        Wall.Reset();Game.Reset();Gpu.Reset();PriorFrame=0;PriorWall=0.;Drop=0;GeoFrameWitness.Reset(180);ReviewIndex=3;ReviewAt=Now+.7;StageDeadline=Now+40.;return true;
    }
    case 272:
    {
        auto* RoleMID=TerrainRoleMID.Get();auto* Camera=PC->PlayerCameraManager.Get();float Mode=-1.f,Active=-1.f;FString FinishArm;
        if(!RoleMID||!FParse::Value(Args,TEXT("StudioHanamiPreview02RockMossFinish="),FinishArm)||(FinishArm!=TEXT("reference")&&FinishArm!=TEXT("candidate"))||!RoleMID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioRockMossFinishActive")),Active)||Active!=(FinishArm==TEXT("candidate")?1.f:0.f))return Fail(TEXT("moss optical witness active arm drift"));
        if(!TerrainRoleScope||!TerrainRawDone||Region!=4||!RoleMID||!Camera||!Grounded()||!RoleMID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioWeightDebug")),Mode)||Mode!=6.f||FVector::Dist(Camera->GetCameraLocation(),TerrainRawEye)>.25||FMath::RadiansToDegrees(TerrainRawAim.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion()))>.1||FMath::Abs(Camera->GetFOVAngle()-TerrainRawFov)>.03)return Fail(TEXT("moss finish witness actual pose/scalar refused"));
        if(!TerrainRoleRequestFrame){if(GFrameCounter<TerrainRoleSetFrame+4)return true;TerrainRoleRequestFrame=GFrameCounter;if(!Radiance::HanamiTerrainRaw::Request({0x48545203u,TerrainRawEye,TerrainRawAim.Vector(),TerrainRawFov}))return Fail(TEXT("moss finish witness queue busy"));return true;}
        Radiance::HanamiTerrainRaw::FResult Readback;if(!Radiance::HanamiTerrainRaw::Poll(0x48545203u,Readback))return true;
        if(Readback.Frame<TerrainRoleRequestFrame||Readback.Size!=FIntPoint(1280,720)||Readback.Planes.Num()!=5||FVector::Dist(Readback.Eye,TerrainRawEye)>.25||FVector::DotProduct(Readback.Direction,TerrainRawAim.Vector())<.999998||FMath::Abs(Readback.Fov-TerrainRawFov)>.1)return Fail(TEXT("moss finish witness actual main family refused"));
        const auto& C=Readback.Planes[2];const auto& Depth=Readback.Planes[4];if(C.Name!=FName(TEXT("GBufferC"))||C.Format!=int32(PF_B8G8R8A8)||!C.SRGB||C.Bytes.Num()!=1280*720*4||Depth.Name!=FName(TEXT("DeviceDepthR32"))||Depth.Format!=int32(PF_R32_FLOAT)||Depth.Bytes.Num()!=1280*720*4)return Fail(TEXT("moss finish witness actual packed format refused"));
        for(int32 K=0;K<Depth.Bytes.Num();K+=sizeof(float)){float Z=0;FMemory::Memcpy(&Z,Depth.Bytes.GetData()+K,sizeof(float));if(!FMath::IsFinite(Z)||Z<0.f||Z>1.f)return Fail(TEXT("moss finish witness physical depth refused"));}
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("Screenshots"),CPath=Folder/TEXT("OfftrailMossFinishC.bin"),DPath=Folder/TEXT("OfftrailMossFinishDepthR32.bin");
        if(FPaths::FileExists(CPath)||FPaths::FileExists(DPath)||!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(C.Bytes.GetData(),C.Bytes.Num()),*CPath)||!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Depth.Bytes.GetData(),Depth.Bytes.Num()),*DPath))return Fail(TEXT("moss finish witness fresh raster write refused"));
        RoleMID->SetScalarParameterValue(TEXT("StudioWeightDebug"),0.f);if(!RoleMID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioWeightDebug")),Mode)||Mode!=0.f)return Fail(TEXT("moss finish witness restore refused"));TerrainRoleMID.Reset();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TERRAIN_MOSS_FINISH_COMPLETE scene=Offtrail set_frame=%llu request_frame=%llu render_frame=%llu completion_frame=%llu c_format=2 srgb=1 depth_format=13 width=1280 height=720 r_rock=1 g_rock_times_finish=1 b_finish=1 debug_mode=6 restored=1 depth_z=%.12g,%.12g,%.12g,%.12g visual_claim=0 release=0"),TerrainRoleSetFrame,TerrainRoleRequestFrame,Readback.Frame,GFrameCounter,Readback.Z.X,Readback.Z.Y,Readback.Z.Z,Readback.Z.W);
        Wall.Reset();Game.Reset();Gpu.Reset();PriorFrame=0;PriorWall=0.;Drop=0;GeoFrameWitness.Reset(180);ReviewIndex=3;ReviewAt=Now+.7;StageDeadline=Now+40.;return true;
    }
    case 273: // close same-ground true material raster, followed by independent debug
    case 274:
    {
        auto* MID=TerrainRoleMID.Get();auto* Camera=PC->PlayerCameraManager.Get();float Mode=-1.f,Active=-1.f;FString Arm;
        const bool Debug=ReviewIndex==274;const float Expected=Debug?6.f:0.f;const uint32 Token=Debug?0x48545205u:0x48545204u;
        const auto Env=Site->SampleEnvironment(Walker->GetActorLocation());
        if(!TerrainRoleScope||(Region!=0&&Region!=1&&Region!=4)||!MID||!Camera||!Grounded()||!ExplorerCrouch::Lowered(Walker)||!Env.bValid||Env.Water.Valid||!FParse::Value(Args,TEXT("StudioHanamiPreview02RockMossFinish="),Arm)||(Arm!=TEXT("reference")&&Arm!=TEXT("candidate"))||!MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioRockMossFinishActive")),Active)||Active!=(Arm==TEXT("candidate")?1.f:0.f)||!MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioWeightDebug")),Mode)||Mode!=Expected||FVector::Dist(Camera->GetCameraLocation(),TerrainRawEye)>.25||FMath::RadiansToDegrees(TerrainRawAim.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion()))>.1||FMath::Abs(Camera->GetFOVAngle()-TerrainRawFov)>.03)return Fail(TEXT("close moss actual pose/material/dry seat drift"));
        if(!TerrainRoleRequestFrame){if(GFrameCounter<TerrainRoleSetFrame+4)return true;TerrainRoleRequestFrame=GFrameCounter;if(!Radiance::HanamiTerrainRaw::Request({Token,TerrainRawEye,TerrainRawAim.Vector(),TerrainRawFov}))return Fail(TEXT("close moss queue busy"));return true;}
        Radiance::HanamiTerrainRaw::FResult Readback;if(!Radiance::HanamiTerrainRaw::Poll(Token,Readback))return true;
        if(Readback.Frame<TerrainRoleRequestFrame||Readback.Size!=FIntPoint(1280,720)||Readback.Planes.Num()!=5||!FMath::IsFinite(Readback.PreExposure)||Readback.PreExposure<=0.f||FVector::Dist(Readback.Eye,TerrainRawEye)>.25||FVector::DotProduct(Readback.Direction,TerrainRawAim.Vector())<.999998||FMath::Abs(Readback.Fov-TerrainRawFov)>.1)return Fail(TEXT("close moss actual main family refused"));
        const auto& C=Readback.Planes[2];const auto& Depth=Readback.Planes[4];if(C.Name!=FName(TEXT("GBufferC"))||C.Format!=int32(PF_B8G8R8A8)||!C.SRGB||C.Bytes.Num()!=1280*720*4||Depth.Name!=FName(TEXT("DeviceDepthR32"))||Depth.Format!=int32(PF_R32_FLOAT)||Depth.Bytes.Num()!=1280*720*4)return Fail(TEXT("close moss actual packed format refused"));
        for(int32 K=0;K<Depth.Bytes.Num();K+=sizeof(float)){float Z=0;FMemory::Memcpy(&Z,Depth.Bytes.GetData()+K,sizeof(float));if(!FMath::IsFinite(Z)||Z<0.f||Z>1.f)return Fail(TEXT("close moss actual depth refused"));}
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("Screenshots"),Stem=FString::Printf(TEXT("MossClose%s%s"),Names[Region],Debug?TEXT("Role"):TEXT("Raw")),CPath=Folder/(Stem+TEXT("C.bin")),DPath=Folder/(Stem+TEXT("DepthR32.bin"));
        if(FPaths::FileExists(CPath)||FPaths::FileExists(DPath)||!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(C.Bytes.GetData(),C.Bytes.Num()),*CPath)||!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Depth.Bytes.GetData(),Depth.Bytes.Num()),*DPath))return Fail(TEXT("close moss fresh raster write refused"));
        if(Debug){MID->SetScalarParameterValue(TEXT("StudioWeightDebug"),0.f);if(!MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioWeightDebug")),Mode)||Mode!=0.f)return Fail(TEXT("close moss restore refused"));}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TERRAIN_MOSS_CLOSE scene=%s arm=%s debug_mode=%d actual_scalar=%.0f dry=1 crouched=1 set_frame=%llu request_frame=%llu render_frame=%llu completion_frame=%llu c_format=2 srgb=1 depth_format=13 width=1280 height=720 restored=%d depth_z=%.12g,%.12g,%.12g,%.12g eye=%.6f,%.6f,%.6f aim=%.9f,%.9f,%.9f fov=%.6f visual_claim=0 release=0"),Names[Region],*Arm,int32(Expected),Active,TerrainRoleSetFrame,TerrainRoleRequestFrame,Readback.Frame,GFrameCounter,int32(Debug),Readback.Z.X,Readback.Z.Y,Readback.Z.Z,Readback.Z.W,Readback.Eye.X,Readback.Eye.Y,Readback.Eye.Z,Readback.Direction.X,Readback.Direction.Y,Readback.Direction.Z,Readback.Fov);
        if(!Debug){MID->SetScalarParameterValue(TEXT("StudioWeightDebug"),6.f);TerrainRoleSetFrame=GFrameCounter;TerrainRoleRequestFrame=0;ReviewIndex=274;ReviewAt=Now+.25;StageDeadline=Now+45.;return true;}
        TerrainRoleMID.Reset();ReviewIndex=5;ReviewAt=Now+.7;StageDeadline=Now+40.;return true;
    }
    case 275: // real rendered wide basecolor and depth, followed by two proven role modes
    case 276:
    case 277:
    {
        auto* MID=TerrainRoleMID.Get();auto* Camera=PC->PlayerCameraManager.Get();float Mode=-1.f;
        const int32 Expected=ReviewIndex-275;const uint32 Token=0x48545206u+uint32(Expected);
        const bool Transmission=Expected==0&&Region==0&&WildwoodStudio::HanamiPreview02ArtOverhaul();
        if(!TerrainRawScope||!TerrainRoleScope||(Region!=0&&Region!=1&&Region!=2)||!MID||!Camera||!Grounded()||!MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioWeightDebug")),Mode)||Mode!=float(Expected)||FVector::Dist(Camera->GetCameraLocation(),TerrainRawEye)>.25||FMath::RadiansToDegrees(TerrainRawAim.Quaternion().AngularDistance(Camera->GetCameraRotation().Quaternion()))>.1||FMath::Abs(Camera->GetFOVAngle()-TerrainRawFov)>.03)return Fail(TEXT("wide substrate actual pose/scalar drift"));
        if(!TerrainRoleRequestFrame){if(GFrameCounter<TerrainRoleSetFrame+4)return true;TerrainRoleRequestFrame=GFrameCounter;if(!Radiance::HanamiTerrainRaw::Request({Token,TerrainRawEye,TerrainRawAim.Vector(),TerrainRawFov,Transmission}))return Fail(TEXT("wide substrate queue busy"));return true;}
        Radiance::HanamiTerrainRaw::FResult Readback;if(!Radiance::HanamiTerrainRaw::Poll(Token,Readback))return true;
        if(Readback.Frame<TerrainRoleRequestFrame||Readback.Size!=FIntPoint(1280,720)||Readback.Planes.Num()!=(Transmission?6:5)||!FMath::IsFinite(Readback.PreExposure)||Readback.PreExposure<=0.f||FVector::Dist(Readback.Eye,TerrainRawEye)>.25||FVector::DotProduct(Readback.Direction,TerrainRawAim.Vector())<.999998||FMath::Abs(Readback.Fov-TerrainRawFov)>.1)return Fail(TEXT("wide substrate actual main family refused"));
        const auto& C=Readback.Planes[2];const auto& Depth=Readback.Planes[4];if(C.Name!=FName(TEXT("GBufferC"))||C.Format!=int32(PF_B8G8R8A8)||!C.SRGB||C.Bytes.Num()!=1280*720*4||Depth.Name!=FName(TEXT("DeviceDepthR32"))||Depth.Format!=int32(PF_R32_FLOAT)||Depth.Bytes.Num()!=1280*720*4)return Fail(TEXT("wide substrate actual format refused"));
        for(int32 K=0;K<Depth.Bytes.Num();K+=sizeof(float)){float Z=0;FMemory::Memcpy(&Z,Depth.Bytes.GetData()+K,sizeof(float));if(!FMath::IsFinite(Z)||Z<0.f||Z>1.f)return Fail(TEXT("wide substrate actual depth refused"));}
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("Screenshots"),Stem=FString::Printf(TEXT("SubstrateWide%sMode%d"),Names[Region],Expected);
        const auto Save=[&](const auto& P,const TCHAR* Suffix){const FString Path=Folder/(Stem+Suffix+TEXT(".bin"));return !FPaths::FileExists(Path)&&FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(P.Bytes.GetData(),P.Bytes.Num()),*Path);};
        if(!Save(C,TEXT("C"))||!Save(Depth,TEXT("DepthR32")))return Fail(TEXT("wide substrate fresh raster refused"));
        if(Expected==0){
            // GBufferB already belongs to the real readback; save it rather
            // than introducing a new view or changing lighting/materials.
            // UE 5.9 deferred shader encodes metallic, specular, roughness
            // and packed shading-model/output mask in this linear plane.
            const auto& A=Readback.Planes[0];const auto& B=Readback.Planes[1];const auto& Scene=Readback.Planes[3];
            if(A.Name!=FName(TEXT("GBufferA"))||A.Format!=int32(PF_A2B10G10R10)||A.Bytes.Num()!=1280*720*4||
               B.Name!=FName(TEXT("GBufferB"))||B.Format!=int32(PF_B8G8R8A8)||B.SRGB||B.Bytes.Num()!=1280*720*4||
               Scene.Name!=FName(TEXT("SceneColor"))||Scene.Format!=int32(PF_FloatRGBA)||Scene.Bytes.Num()!=1280*720*8||
               !Save(A,TEXT("A"))||!Save(B,TEXT("B"))||!Save(Scene,TEXT("SceneColor")))return Fail(TEXT("wide substrate native geometry/material/lighting refused"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SUBSTRATE_WIDE_MATERIAL scene=%s frame=%llu format=2 srgb=0 width=1280 height=720 packed_native=1 metallic_specular_roughness_shading_model=1 decoded=0 no_light_change=1 release=0"),Names[Region],Readback.Frame);
            if(Transmission){
                const auto& D=Readback.Planes[5];
                // UE5.9 native legacy desktop deferred layout only. Do not
                // decode other formats, mobile packing, or non-foliage models.
                if(D.Name!=FName(TEXT("GBufferD"))||D.Format!=int32(PF_B8G8R8A8)||D.SRGB||D.Bytes.Num()!=1280*720*4||!Save(D,TEXT("D")))return Fail(TEXT("forest foliage native CustomData format refused"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FOLIAGE_TRANSMISSION_PLANE scene=Forest frame=%llu format=2 srgb=0 width=1280 height=720 packed_native=1 custom_data=1 same_primary_family=1 decoded=0 material_response_pending=1 release=0"),Readback.Frame);
            }
        }
        for(int32 Row=0;Row<4;++Row)for(int32 Col=0;Col<4;++Col)if(!FMath::IsFinite(Readback.ClipToWorld.M[Row][Col]))return Fail(TEXT("wide substrate projection nonfinite"));
        if(Readback.ViewOrigin.ContainsNaN()||!FMath::IsFinite(Readback.Jitter.X)||!FMath::IsFinite(Readback.Jitter.Y))return Fail(TEXT("wide substrate origin or jitter nonfinite"));
        for(int32 Row=0;Row<4;++Row)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SUBSTRATE_WIDE_PROJECTION_ROW scene=%s mode=%d frame=%llu row=%d m=%.17g,%.17g,%.17g,%.17g"),Names[Region],Expected,Readback.Frame,Row,Readback.ClipToWorld.M[Row][0],Readback.ClipToWorld.M[Row][1],Readback.ClipToWorld.M[Row][2],Readback.ClipToWorld.M[Row][3]);
        if(Expected==2){MID->SetScalarParameterValue(TEXT("StudioWeightDebug"),0.f);if(!MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioWeightDebug")),Mode)||Mode!=0.f)return Fail(TEXT("wide substrate scalar restore refused"));}
        // Current graph mode1=(soil,moss litter,leaf), mode2=(needle,rock,green moss);
        // mode3/4 are unreachable behind historical >1.5 catch-all. Never claim them.
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SUBSTRATE_WIDE scene=%s mode=%d request_frame=%llu render_frame=%llu completion_frame=%llu c_format=2 srgb=1 depth_format=13 width=1280 height=720 pre=%.9g depth_z=%.12g,%.12g,%.12g,%.12g eye=%.6f,%.6f,%.6f aim=%.9f,%.9f,%.9f fov=%.6f restored=%d mode1_soil_litter_leaf=1 mode2_needle_rock_moss=1 visual_claim=0 release=0"),Names[Region],Expected,TerrainRoleRequestFrame,Readback.Frame,GFrameCounter,Readback.PreExposure,Readback.Z.X,Readback.Z.Y,Readback.Z.Z,Readback.Z.W,Readback.Eye.X,Readback.Eye.Y,Readback.Eye.Z,Readback.Direction.X,Readback.Direction.Y,Readback.Direction.Z,Readback.Fov,int32(Expected==2));
        if(Expected<2){MID->SetScalarParameterValue(TEXT("StudioWeightDebug"),float(Expected+1));TerrainRoleSetFrame=GFrameCounter;TerrainRoleRequestFrame=0;++ReviewIndex;ReviewAt=Now+.25;StageDeadline=Now+45.;return true;}
        TerrainRoleMID.Reset();Wall.Reset();Game.Reset();Gpu.Reset();PriorFrame=0;PriorWall=0.;Drop=0;GeoFrameWitness.Reset(180);ReviewIndex=3;ReviewAt=Now+.7;StageDeadline=Now+40.;return true;
    }
    case 260:
    {
        auto* View=PC->PlayerCameraManager.Get();auto* MID=FindSequenceMaterial();
        auto* VP=GetWorld()->GetGameViewport();const auto* Flags=VP?VP->GetEngineShowFlags():nullptr;
        if(!SlopeSequenceRequested||Region!=3||!View||!Grounded()||!MID||MID!=SequenceMaterial.Get()||
            !Flags||!Flags->VisualizeBuffer||VP->GetCurrentBufferVisualizationMode()!=FName(TEXT("BaseColor"))||
            FVector::Dist(SequenceEye,View->GetCameraLocation())>2.||FVector::Dist(SequencePawn,Walker->GetActorLocation())>2.||
            !SequenceAim.Equals(View->GetCameraRotation(),.05)||!FMath::IsNearlyEqual(SequenceFov,View->GetFOVAngle(),.01f))
            return Fail(TEXT("actual slope sequence camera/owner/viewport drift"));
        if(SequenceModeIndex>=SlopeModes.Num()){
            if(!SequencePending.IsEmpty())return Fail(TEXT("slope sequence pending image at end"));
            MID->SetScalarParameterValue(TEXT("StudioSlopeDiagnosticMode"),0.f);
            if(!ReadSequenceScalar(MID,0))return Fail(TEXT("actual slope sequence baseline restore failed"));
            ++SequencePoses;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SLOPE_SEQUENCE_POSE_END pose=%s count=%d completed_total=%d mid=%u restored=0 fixed_camera=1"),*SequencePose,SlopeModes.Num(),SequenceCompleted,MID->GetUniqueID());
            if(SequencePoses==3){
                if(SequenceCompleted!=3*SlopeModes.Num())return Fail(TEXT("actual slope sequence incomplete"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_SLOPE_SEQUENCE_COMPLETE poses=3 modes=%d completed=%d baseline_restored=1 diagnostic_only=1 visual_review_required=1"),SlopeModes.Num(),SequenceCompleted);
                FPlatformMisc::RequestExit(false);return false;
            }
            ReviewIndex=SequenceReturn;ReviewAt=Now+.7;StageDeadline=Now+150.;return true;
        }
        const int32 Mode=SlopeModes[SequenceModeIndex];
        const FString Suffix=FString::Printf(TEXT("Sequence%sMode%02d"),*SequencePose,Mode);
        if(!SequenceWritten){
            MID->SetScalarParameterValue(TEXT("StudioSlopeDiagnosticMode"),float(Mode));
            if(!ReadSequenceScalar(MID,Mode))return Fail(TEXT("actual slope sequence scalar set refused"));
            SequenceWriteFrame=GFrameCounter;SequenceWritten=true;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SLOPE_SEQUENCE_WRITE pose=%s mode=%d index=%d actual_scalar=%d mid=%u frame=%llu material=%s"),*SequencePose,Mode,SequenceModeIndex,Mode,MID->GetUniqueID(),SequenceWriteFrame,*MID->GetMaterial()->GetPathName());
            return true;
        }
        if(!ReadSequenceScalar(MID,Mode))return Fail(TEXT("actual slope sequence scalar changed unexpectedly"));
        if(!SequencePending.IsEmpty()){
            const int64 ActualBytes=IFileManager::Get().FileSize(*SequencePending);
            if(ActualBytes<=8192||ActualBytes!=SequenceBytes){SequenceBytes=ActualBytes;return true;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SLOPE_SEQUENCE_FRAME_COMPLETE pose=%s mode=%d index=%d request_frame=%llu complete_frame=%llu mid=%u bytes=%lld"),*SequencePose,Mode,SequenceModeIndex,SequenceRequestFrame,uint64(GFrameCounter),MID->GetUniqueID(),ActualBytes);
            ++SequenceCompleted;++SequenceModeIndex;SequencePending.Empty();SequenceWritten=false;SequenceBytes=-1;return true;
        }
        if(GFrameCounter<SequenceWriteFrame+8||!CaptureReady.Poll(FString(TEXT("Slope"))+Suffix))return true;
        if(!Site->StudioGroundTextureReadback(TEXT("CoverageSlope"),false))return true;
        if(!Site->StudioGroundTextureReadback(FString(TEXT("CoverageSlope"))+Suffix,true))return Fail(TEXT("actual slope sequence texture readback refused"));
        SequencePending=FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("StudioCoverageSlope"))+Suffix+TEXT("-Readback-BaseColor.png"));
        if(FPaths::FileExists(SequencePending))return Fail(TEXT("actual slope sequence stale image"));
        SequenceRequestFrame=GFrameCounter;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SLOPE_SEQUENCE_FRAME_REQUEST pose=%s mode=%d index=%d actual_scalar=%d write_frame=%llu request_frame=%llu mid=%u fixed_camera=1"),*SequencePose,Mode,SequenceModeIndex,Mode,SequenceWriteFrame,SequenceRequestFrame,MID->GetUniqueID());
        Shot(*Suffix);
        if(!FScreenshotRequest::IsScreenshotRequested())return Fail(TEXT("actual slope sequence screenshot not requested"));
        return true;
    }
    case 250:
    {
        // Actual stationary Bank camera, fixed world stations, no following
        // controller and no weather or material modifications during series.
        static double Start=-1.,NextShot=0.,RequestedAt=0.;
        static bool GustViewRequested=false;
        static bool StreamlineStationReady=false,MaskRequested=false,MaskReady=false,EndMaskRequested=false,TelemetryEnded=false;
        static double MaskWarmUntil=0.;
        static WildwoodStudio::GustStreamline::QuietLeadIn Quiet;
        static int32 Shots=0,Completed=0;
        static FString Pending;
        static int64 PendingBytes=-1,SurfaceMaskBytes=-1;
        static uint64 SurfaceRequestFrame=0;
        const auto GustSurfaceViewMatches=[&](){
            auto* VP=GetWorld()->GetGameViewport();const auto* Flags=VP?VP->GetEngineShowFlags():nullptr;
            if(!Flags)return false;
            if(GustSurfaceBuffer==TEXT("Lit"))return !Flags->VisualizeBuffer;
            return Flags->VisualizeBuffer&&VP->GetCurrentBufferVisualizationMode()==FName(*GustSurfaceBuffer);
        };
        static FVector Eye,Pawn;static FRotator Aim;static float Fov=0.;
        const auto* State=GetWorld()->GetGameState();
        const double Clock=State?State->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
        APlayerCameraManager* View=PC->PlayerCameraManager.Get();
        if(!View||!Grounded())return Fail(TEXT("gust series actual stationary camera or pawn absent"));
        if(WaveCPUStudy&&!WildwoodStudio::GustFrontWitness::CPUStudyScope(GetWorld(),Site->HasAuthority()))return Fail(TEXT("actual CPU wave comparison scope refused"));
        if(WaveGPUStudy&&!WildwoodStudio::GustFrontWitness::GPUStudyScope(GetWorld(),Site->HasAuthority()))return Fail(TEXT("actual GPU wave comparison scope refused"));
        if(Start<0.){
            // The third-person camera's moving cape covered station 2 in
            // actual 8399 frames. Use the ordinary first-person input,
            // not hidden player geometry or a camera following the gust.
            if(!GustViewRequested){
                if(!PC->FirstPersonWalk())Tap(EKeys::V);
                PC->SetControlRotation(FRotator(-4.,-105.,0.));GustViewRequested=true;ReviewAt=Now+1.;return true;
            }
            if(!PC->FirstPersonWalk())return Fail(TEXT("actual first-person gust viewpoint unavailable"));
            if(!StreamlineStationReady&&!IsCaptureReady(TEXT("GustSeries")))return true;
            const bool Streamline=WildwoodStudio::GustStreamline::Requested();
            if(!StreamlineStationReady){
            Eye=View->GetCameraLocation();Aim=View->GetCameraRotation();Pawn=Walker->GetActorLocation();Fov=View->GetFOVAngle();
            if(!WildwoodStudio::GustStreamline::MeanMatches(Site->WindAt(Clock)))return Fail(TEXT("gust streamline actual owner direction mismatch"));
            if(Streamline){
                // Preselect from actual native terrain/contact and the existing
                // stationary camera ONLY, before any gust observation or mask.
                // No wind-dependent search, no smaller patch, no new camera.
                namespace Corridor=WildwoodStudio::GustCorridor;
                FString ExpectedText;int32 ExpectedIndex=-1;
                if(FParse::Value(Args,TEXT("StudioGustCorridorCandidate="),ExpectedText)&&
                    (!LexTryParseString(ExpectedIndex,*ExpectedText)||ExpectedIndex<0||ExpectedIndex>=int32(Corridor::CandidateCount)||ExpectedText!=FString::FromInt(ExpectedIndex)))
                    return Fail(TEXT("invalid paired gust corridor index"));
                const auto* VP=GetWorld()->GetGameViewport();
                if(!VP||!VP->Viewport)return Fail(TEXT("gust corridor actual viewport absent"));
                const FIntPoint Size=VP->Viewport->GetSizeXY();
                const auto CameraFits=[&](Corridor::Point P){
                    for(unsigned I=0;I<3;++I){
                        const auto S=Corridor::Station(P,I);
                        FVector2D Min(1.e9,1.e9),Max(-1.e9,-1.e9);
                        for(double DX:{-1.5,1.5})for(double DY:{-1.5,1.5}){
                            const FVector XY((S.X+DX)*100.,(S.Y+DY)*100.,0.);
                            const auto Contact=Site->WaterAt(XY,Clock);if(!Contact.Valid)return false;
                            const FVector Q(XY.X,XY.Y,Contact.SurfaceZ);FHitResult Hit;
                            FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioGustCorridorVisibility),true);Params.AddIgnoredActor(Walker);
                            if(GetWorld()->LineTraceSingleByChannel(Hit,Eye,Q,ECC_Visibility,Params)&&FVector::Dist(Hit.ImpactPoint,Q)>5.)return false;
                            FVector2D Pixel;if(!PC->ProjectWorldLocationToScreen(Q,Pixel,false))return false;
                            Min.X=FMath::Min(Min.X,Pixel.X);Min.Y=FMath::Min(Min.Y,Pixel.Y);
                            Max.X=FMath::Max(Max.X,Pixel.X);Max.Y=FMath::Max(Max.Y,Pixel.Y);
                        }
                        if(Min.X<2.||Min.Y<2.||Max.X>Size.X-2.||Max.Y>Size.Y-2.||(Max.X-Min.X)*(Max.Y-Min.Y)<24.)return false;
                    }
                    return true;
                };
                bool Selected=false;
                for(unsigned CandidateIndex=0;CandidateIndex<Corridor::CandidateCount;++CandidateIndex){
                    const auto P=Corridor::Start(CandidateIndex);
                    const auto Fit=Corridor::Check(P,[&](Corridor::Point Q){
                        const auto Water=Site->WaterAt(FVector(Q.X*100.,Q.Y*100.,0.),Clock);
                        return Water.Valid&&Water.IsCreek&&!Water.HasSwell?double(Water.MeanDepth):std::numeric_limits<double>::quiet_NaN();
                    });
                    const bool Visible=Fit.Wet&&CameraFits(P);
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_CORRIDOR_CANDIDATE index=%u start_m=%.3f,%.3f wet=%d visible=%d probes=%u min_depth_cm=%.6f rejected_m=%.6f,%.6f reason=%s"),
                        CandidateIndex,P.X,P.Y,int32(Fit.Wet),int32(Visible),Fit.Probes,std::isfinite(Fit.MinDepthCm)?Fit.MinDepthCm:0.,Fit.Rejected.X,Fit.Rejected.Y,
                        !Fit.Wet?TEXT("physical_water_probe"):!Visible?TEXT("fixed_camera"):TEXT("admissible"));
                    if(!Visible)continue;
                    if(ExpectedIndex>=0&&CandidateIndex!=unsigned(ExpectedIndex)){
                        UE_LOG(LogTemp,Warning,TEXT("STUDIO_GUST_CORRIDOR_HOLD reason=paired_candidate_mismatch actual=%u expected=%d"),CandidateIndex,ExpectedIndex);
                        FPlatformMisc::RequestExit(false);return false;
                    }
                    if(!WildwoodStudio::GustStreamline::SelectCorridor(CandidateIndex))return Fail(TEXT("gust corridor immutable selection refused"));
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_CORRIDOR_SELECTED index=%u start_m=%.3f,%.3f probes=%u min_depth_cm=%.6f patch_m=3.000 strip_m=3.000 sample_m=.250 direction=3,1 spacing_m=8.000 actual_owner=1 fixed_camera=1"),
                        CandidateIndex,P.X,P.Y,Fit.Probes,Fit.MinDepthCm);
                    Selected=true;break;
                }
                if(!Selected){UE_LOG(LogTemp,Warning,TEXT("STUDIO_GUST_CORRIDOR_HOLD reason=no_physical_visible_corridor candidates=%u"),Corridor::CandidateCount);FPlatformMisc::RequestExit(false);return false;}
            }
            for(int32 I=0;I<3;++I){
                const FVector2D Station=WildwoodStudio::GustStreamline::Station(I);
                // Four physical water patch corners, projected onto actual
                // camera. Never infer pixel ownership from texture slots.
                FVector2D Min(1.e9,1.e9),Max(-1.e9,-1.e9);
                for(double DX:{-1.5,1.5})for(double DY:{-1.5,1.5}){
                    const FVector XY((Station.X+DX)*100.,(Station.Y+DY)*100.,0.);
                    const auto Contact=Site->WaterAt(XY,Clock);if(!Contact.Valid)return Fail(TEXT("gust station patch not entirely wet"));
                    const FVector P(XY.X,XY.Y,Contact.SurfaceZ);
                    FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioGustVisibility),true);Params.AddIgnoredActor(Walker);
                    FHitResult Hit;
                    if(GetWorld()->LineTraceSingleByChannel(Hit,Eye,P,ECC_Visibility,Params)&&FVector::Dist(Hit.ImpactPoint,P)>5.)
                        return Fail(TEXT("actual gust station patch occluded"));
                    FVector2D Screen;
                    if(!PC->ProjectWorldLocationToScreen(P,Screen,false))return Fail(TEXT("gust station projection absent"));
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_PATCH_CORNER station=%d dx_m=%.3f dy_m=%.3f screen=%.3f,%.3f"),I,DX,DY,Screen.X,Screen.Y);
                    Min.X=FMath::Min(Min.X,Screen.X);Min.Y=FMath::Min(Min.Y,Screen.Y);
                    Max.X=FMath::Max(Max.X,Screen.X);Max.Y=FMath::Max(Max.Y,Screen.Y);
                }
                const auto* VP=GetWorld()->GetGameViewport();if(!VP||!VP->Viewport)return Fail(TEXT("gust station viewport absent"));
                const FIntPoint Size=VP->Viewport->GetSizeXY();
                if(Min.X<2.||Min.Y<2.||Max.X>Size.X-2.||Max.Y>Size.Y-2.||(Max.X-Min.X)*(Max.Y-Min.Y)<24.)
                    return Fail(TEXT("actual gust station patch outside viewport or too small"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_PATCH station=%d xy_m=%.3f,%.3f roi_bounds=%.3f,%.3f,%.3f,%.3f viewport=%d,%d projected_only=1"),I,Station.X,Station.Y,Min.X,Min.Y,Max.X,Max.Y,Size.X,Size.Y);
            }
            StreamlineStationReady=true;
            }
            if(Streamline){
                if(FVector::Dist(Eye,View->GetCameraLocation())>1.||FVector::Dist(Pawn,Walker->GetActorLocation())>1.||
                   !Aim.Equals(View->GetCameraRotation(),.02)||!FMath::IsNearlyEqual(Fov,View->GetFOVAngle(),.01f))return Fail(TEXT("gust preflight camera moved"));
                auto* VP=GetWorld()->GetGameViewport();auto* Target=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
                if(!VP||!Target||!VP->GetEngineShowFlags())return Fail(TEXT("gust water mask viewport absent"));
                const FString MaskPath=FPaths::ProjectSavedDir()/TEXT("Screenshots/StudioGustWaterMaskStart.png");
                if(!MaskReady){
                    if(MaskWarmUntil==0.){Target->Set(TEXT("ShadingModel"),ECVF_SetByCode);VP->SetViewMode(VMI_VisualizeBuffer);MaskWarmUntil=Clock+.6;return true;}
                    if(Clock<MaskWarmUntil)return true;
                    if(!VP->GetEngineShowFlags()->VisualizeBuffer||VP->GetCurrentBufferVisualizationMode()!=FName(TEXT("ShadingModel")))return Fail(TEXT("actual water ShadingModel selector absent"));
                    if(!MaskRequested){if(FPaths::FileExists(MaskPath))return Fail(TEXT("gust water mask exists"));FScreenshotRequest::RequestScreenshot(MaskPath,false,false);MaskRequested=true;return true;}
                    if(!FPaths::FileExists(MaskPath))return true;
                    if(GustSurfaceRequested){
                        const int64 Bytes=IFileManager::Get().FileSize(*MaskPath);
                        if(Bytes<=8192||Bytes!=SurfaceMaskBytes||FScreenshotRequest::IsScreenshotRequested()){SurfaceMaskBytes=Bytes;return true;}
                        SurfaceMaskBytes=-1;
                    }
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_WATER_MASK stage=Start selector=ShadingModel actual_view=1 clock=%.6f frame=%llu"),Clock,uint64(GFrameCounter));
                    if(GustSurfaceRequested&&GustSurfaceBuffer!=TEXT("Lit")){
                        Target->Set(*GustSurfaceBuffer,ECVF_SetByCode);VP->SetViewMode(VMI_VisualizeBuffer);
                    }else VP->SetViewMode(VMI_Lit);
                    MaskReady=true;ReviewAt=Now+.6;return true;
                }
                if(GustSurfaceRequested?!GustSurfaceViewMatches():VP->GetEngineShowFlags()->VisualizeBuffer)
                    return Fail(TEXT("gust observation view selector mismatch"));
                // Both windy arms use the same actual 60 s minimum
                // theoretical fetch/state spin-up. No solver reset or re-seed.
                // Existing quiet gate then witnesses actual samples.
                if(WaveCPUStudy&&Clock<60.)return true;
                if(WaveGPUStudy&&Clock<60.)return true;
                bool AllQuiet=true;double Values[3]={0.,0.,0.};
                for(int32 I=0;I<3;++I){const FVector2D Station=WildwoodStudio::GustStreamline::Station(I);const auto Water=Site->WaterAt(FVector(Station.X*100.,Station.Y*100.,0.),Clock);
                    if(!Water.Valid)return Fail(TEXT("gust quiet actual wet station lost"));
                    Values[I]=Site->GustAt(FVector(Station.X*100.,Station.Y*100.,Water.SurfaceZ+50.),Clock);
                    AllQuiet=AllQuiet&&FMath::IsFinite(Values[I])&&Values[I]<=.15;}
                const double PriorQuietSample=Quiet.Previous;
                const bool FirstQuiet=Quiet.Observe(Clock,AllQuiet);
                if(Quiet.Previous!=PriorQuietSample&&Quiet.Previous>=0.)
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_QUIET_SAMPLE clock=%.6f consecutive=%d gust=%.6f,%.6f,%.6f"),Clock,Quiet.Count,Values[0],Values[1],Values[2]);
                if(FirstQuiet){
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_QUIET_FIRST start=%.6f clock=%.6f samples=%d gust=%.6f,%.6f,%.6f route_streamline=1"),Quiet.First,Clock,Quiet.Count,Values[0],Values[1],Values[2]);
                }else{
                    if(Quiet.Expired(Clock)){UE_LOG(LogTemp,Warning,TEXT("STUDIO_GUST_QUIET_HOLD clock=%.6f no_simultaneous_quiet=1"),Clock);FPlatformMisc::RequestExit(false);return false;}
                    return true;
                }
            }
            if(WildwoodStudio::GustFrontWitness::Requested()&&(!Streamline||!WildwoodStudio::GustFrontWitness::Arm(GetWorld(),Site->HasAuthority(),Clock)))
                return Fail(TEXT("controlled gust owner pulse arm rejected"));
            if(!Site->StudioGroundTextureReadback(TEXT("WaterGustSeriesBegin"),true))return Fail(TEXT("actual gust telemetry begin rejected"));
            Start=Clock;NextShot=Clock;
            if(GustSurfaceRequested)UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_SURFACE_BUFFER_BEGIN selector=%s epoch=%.6f actual_view=1 distinct_process=1"),*GustSurfaceBuffer,Clock);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_SERIES_BEGIN clock=%.6f eye=%.3f,%.3f,%.3f aim=%.5f,%.5f,%.5f fov=%.5f fixed_camera=1 first_person=1"),Clock,Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,Fov);
        }
        if(!PC->FirstPersonWalk()||FVector::Dist(Eye,View->GetCameraLocation())>1.||FVector::Dist(Pawn,Walker->GetActorLocation())>1.||
            !Aim.Equals(View->GetCameraRotation(),.02)||!FMath::IsNearlyEqual(Fov,View->GetFOVAngle(),.01f))return Fail(TEXT("gust fixed camera or pawn moved"));
        if(GustSurfaceRequested&&!TelemetryEnded&&!GustSurfaceViewMatches())return Fail(TEXT("gust requested observation view drifted before commit"));
        if(!Pending.IsEmpty()&&FPaths::FileExists(Pending)){
            if(GustSurfaceRequested){
                const int64 Bytes=IFileManager::Get().FileSize(*Pending);
                if(Bytes<=8192||Bytes!=PendingBytes||FScreenshotRequest::IsScreenshotRequested()){PendingBytes=Bytes;return true;}
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_SURFACE_BUFFER_COMPLETE index=%d selector=%s request_frame=%llu complete_frame=%llu bytes=%lld actual_view=1 screenshot_pending=0"),
                    Completed,*GustSurfaceBuffer,SurfaceRequestFrame,uint64(GFrameCounter),Bytes);
                PendingBytes=-1;
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_FRAME_COMPLETE index=%d clock=%.6f frame=%llu request_clock=%.6f"),Completed,Clock,uint64(GFrameCounter),RequestedAt);
            ++Completed;Pending.Empty();
        }
        if(Clock>=Start+24.){
            if(!Pending.IsEmpty())return true;
            if(!TelemetryEnded){
                if(!Site->StudioGroundTextureReadback(TEXT("WaterGustSeriesEnd"),true))return Fail(TEXT("actual gust telemetry end rejected"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_SERIES_END clock=%.6f captures=%d completed=%d fixed_camera=1 visual_lead_qualified=0"),Clock,Shots,Completed);
                if(WaveCPUStudy){if(Shots||Completed)return Fail(TEXT("CPU wave series captured unexpected frame"));UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_CPU_STUDY_END clock=%.6f captures=0 actual_owner=1 no_series_capture=1"),Clock);}
                if(GustSurfaceRequested)UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_SURFACE_BUFFER_END selector=%s completed=%d actual_view=1"),*GustSurfaceBuffer,Completed);
                TelemetryEnded=true;
                if(!WildwoodStudio::GustStreamline::Requested()){FPlatformMisc::RequestExit(false);return false;}
                auto* VP=GetWorld()->GetGameViewport();auto* Target=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
                if(!VP||!Target)return Fail(TEXT("end gust water mask viewport absent"));
                Target->Set(TEXT("ShadingModel"),ECVF_SetByCode);VP->SetViewMode(VMI_VisualizeBuffer);MaskWarmUntil=Clock+.6;return true;
            }
            auto* VP=GetWorld()->GetGameViewport();if(!VP||!VP->GetEngineShowFlags())return Fail(TEXT("end gust water mask viewport absent"));
            if(Clock<MaskWarmUntil)return true;
            if(!VP->GetEngineShowFlags()->VisualizeBuffer||VP->GetCurrentBufferVisualizationMode()!=FName(TEXT("ShadingModel")))return Fail(TEXT("end water ShadingModel selector absent"));
            const FString MaskPath=FPaths::ProjectSavedDir()/TEXT("Screenshots/StudioGustWaterMaskEnd.png");
            if(!EndMaskRequested){if(FPaths::FileExists(MaskPath))return Fail(TEXT("end gust water mask exists"));FScreenshotRequest::RequestScreenshot(MaskPath,false,false);EndMaskRequested=true;return true;}
            if(!FPaths::FileExists(MaskPath))return true;
            if(GustSurfaceRequested){
                const int64 Bytes=IFileManager::Get().FileSize(*MaskPath);
                if(Bytes<=8192||Bytes!=SurfaceMaskBytes||FScreenshotRequest::IsScreenshotRequested()){SurfaceMaskBytes=Bytes;return true;}
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_WATER_MASK stage=End selector=ShadingModel actual_view=1 clock=%.6f frame=%llu"),Clock,uint64(GFrameCounter));
            VP->SetViewMode(VMI_Lit);FPlatformMisc::RequestExit(false);return false;
        }
        // CPU-only arm measures the physical owner on real ticks without
        // synchronous PNG requests in the 24 s station series. Start/end
        // masks remain outside the sampled interval. No optical claim.
        if(WaveCPUStudy)return true;
        if(Clock>=NextShot&&Pending.IsEmpty()&&Shots<120){
            Pending=FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("StudioGustSeries%03d.png"),Shots);
            if(FPaths::FileExists(Pending))return Fail(TEXT("gust screenshot path already exists"));
            if(GustSurfaceRequested&&FScreenshotRequest::IsScreenshotRequested())return Fail(TEXT("gust unexpected outstanding screenshot"));
            RequestedAt=Clock;UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_FRAME_REQUEST index=%d clock=%.6f frame=%llu"),Shots,Clock,uint64(GFrameCounter));
            if(GustSurfaceRequested){
                SurfaceRequestFrame=GFrameCounter;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_SURFACE_BUFFER_REQUEST index=%d selector=%s request_frame=%llu actual_view=1"),
                    Shots,*GustSurfaceBuffer,SurfaceRequestFrame);
            }
            FScreenshotRequest::RequestScreenshot(Pending,false,false);
            if(GustSurfaceRequested&&!FScreenshotRequest::IsScreenshotRequested())return Fail(TEXT("gust actual buffer screenshot not requested"));
            ++Shots;NextShot=Clock+.25;
        }
        return true;
    }
    case 210:
    {
        // Real existing atmosphere key, no invented light direction or second
        // camera. Aim below the actual solar disk through the existing canopy.
        UDirectionalLightComponent* KeyLight=nullptr;
        for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It){
            auto* Light=It->FindComponentByClass<UDirectionalLightComponent>();
            if(!Light||!Light->IsRegistered()||!Light->IsUsedAsAtmosphereSunLight()||Light->GetAtmosphereSunLightIndex()!=0)continue;
            if(KeyLight)return Fail(TEXT("ambiguous actual atmosphere key for shaft view"));KeyLight=Light;
        }
        if(!KeyLight||!Grounded()||!KeyLight->bCastVolumetricShadow)return Fail(TEXT("actual shadowed key or grounded shaft view unavailable"));
        const FRotator Solar=(-KeyLight->GetForwardVector()).Rotation();DirectShaftAim=FRotator(Solar.Pitch*.5,Solar.Yaw,0.);
        PC->SetControlRotation(DirectShaftAim);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_DIRECT_SHAFT_AIM key=%s sun=%.6f,%.6f target=%.6f,%.6f"),*KeyLight->GetPathName(),Solar.Pitch,Solar.Yaw,DirectShaftAim.Pitch,DirectShaftAim.Yaw);
        ReviewIndex=211;ReviewAt=Now+.8;return true;
    }
    case 211:
        if(!PC->PlayerCameraManager||!Grounded())return Fail(TEXT("actual shaft camera lost"));
        if(!PC->PlayerCameraManager->GetCameraRotation().Equals(DirectShaftAim,.3)||!IsCaptureReady(TEXT("Shaft")))return true;
        Shot(TEXT("Shaft"));ReviewIndex=212;ReviewAt=Now+.5;return true;
    case 212:
        PC->SetControlRotation(FRotator(-4,Anchor.LookYaw,0));ReviewIndex=3;ReviewAt=Now+.8;StageDeadline=Now+150.;return true;
    case 100:
    {
        if(!Temporal1600||!PC->PlayerCameraManager||!Grounded()||FScreenshotRequest::IsScreenshotRequested())return Fail(TEXT("actual pan interval unavailable"));
        const double Elapsed=Now-MotionWindow.Started,T=GetWorld()->GetTimeSeconds();const auto ActualWind=Site->WindAt(T);
        const double ActualYaw=FMath::FindDeltaAngleDegrees(Anchor.LookYaw,PC->PlayerCameraManager->GetCameraRotation().Yaw);
        if(!MotionWindow.Observe(Now,Site->GustAt(Walker->GetActorLocation(),T),ActualWind.Size(),ActualYaw,ActualWind.X,ActualWind.Y))return Fail(TEXT("actual pan raster/timing refused"));
        if(Elapsed<6.){PC->SetControlRotation(FRotator(-4,Anchor.LookYaw+32.*FMath::Sin(Elapsed*2.*PI/6.),0));return true;}
        if(MotionWindow.MaxYaw<20.||FVector::Dist2D(MotionSeat,Walker->GetActorLocation())>20.||!MotionWindow.End(Now,90,FVector::Dist2D(MotionSeat,Walker->GetActorLocation())))return Fail(TEXT("actual pan evidence insufficient"));
        PC->SetControlRotation(FRotator(0,Anchor.LookYaw,0));Next(.8);break;
    }
    case 101:
    {
        if(!Temporal1600||!Grounded())return Fail(TEXT("actual walking interval unavailable"));
        bool SafeHeading=false;MotionSeat=Walker->GetActorLocation();
        for(double Offset:{0.,22.5,-22.5,45.,-45.,67.5,-67.5,90.,-90.,112.5,-112.5,135.,-135.,157.5,-157.5,180.}){
            const FRotator Direction(0,Anchor.LookYaw+Offset,0);double Required=0.;int32 Samples=0;
            if(!DryCorridor(MotionSeat,Direction.Vector(),1.6,Required,Samples))continue;
            PC->SetControlRotation(Direction);SafeHeading=true;break;
        }
        if(!SafeHeading)return Fail(TEXT("actual temporal dry walk corridor refused"));
        MotionWindow.Begin(TEXT("Walk"),Now);GameKey(EKeys::W,true);Next(0.,20.);break;
    }
    case 102:
    {
        if(!Temporal1600||!PC->PlayerCameraManager||!Grounded()||FScreenshotRequest::IsScreenshotRequested()){
            GameKey(EKeys::W,false);return Fail(TEXT("actual walk interval interrupted"));}
        const double T=GetWorld()->GetTimeSeconds();const auto ActualWind=Site->WindAt(T);
        const double ActualYaw=FMath::FindDeltaAngleDegrees(Anchor.LookYaw,PC->PlayerCameraManager->GetCameraRotation().Yaw);
        if(!MotionWindow.Observe(Now,Site->GustAt(Walker->GetActorLocation(),T),ActualWind.Size(),ActualYaw,ActualWind.X,ActualWind.Y)){GameKey(EKeys::W,false);return Fail(TEXT("actual walk raster/timing refused"));}
        if(Now-MotionWindow.Started<1.6)return true;
        GameKey(EKeys::W,false);const double Distance=FVector::Dist2D(MotionSeat,Walker->GetActorLocation());
        if(Distance<100.||!MotionWindow.End(Now,20,Distance))return Fail(TEXT("actual walk evidence insufficient"));
        PC->SetControlRotation(FRotator(-4,Anchor.LookYaw,0));Next(1.);break;
    }
    case 106:
        if(!Temporal1600)return Fail(TEXT("unexpected temporal capture transition"));
        Tap(EKeys::C);PC->SetControlRotation(FRotator(-58,Anchor.LookYaw,0));Next(1.);break;
    case 103:case 104:case 105:case 107:case 108:case 109:
    {
        if(!Temporal1600||!PC->PlayerCameraManager||!Grounded())return Fail(TEXT("actual temporal capture unavailable"));
        const bool CloseGround=ReviewIndex>=107;const int32 Index=ReviewIndex-(CloseGround?107:103);
        const TCHAR* CaptureNames[]={TEXT("TemporalCanopyA"),TEXT("TemporalCanopyB"),TEXT("TemporalCanopyC"),TEXT("TemporalGroundA"),TEXT("TemporalGroundB"),TEXT("TemporalGroundC")};
        const TCHAR* CaptureName=CaptureNames[Index+(CloseGround?3:0)];
        if(CloseGround&&!ExplorerCrouch::Lowered(Walker))return true;
        if(!IsCaptureReady(CaptureName))return true;
        const FVector View=PC->PlayerCameraManager->GetCameraLocation();const FRotator Rotation=PC->PlayerCameraManager->GetCameraRotation();
        if(Index==0){WindCamera=View;WindRotation=Rotation;}
        const double Drift=FVector::Dist(WindCamera,View),Angle=FMath::RadiansToDegrees(Rotation.Quaternion().AngularDistance(WindRotation.Quaternion()));
        if(Drift>2.||Angle>.1)return Fail(TEXT("actual temporal fixed camera drift"));
        const double T=GetWorld()->GetTimeSeconds();const auto ActualWind=Site->WindAt(T);const float Gust=Site->GustAt(Walker->GetActorLocation(),T);
        const auto& MotionLens=PC->PlayerCameraManager->GetCameraCacheView().PostProcessSettings;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_CAMERA_CACHE phase=%s frame=%llu blur=%.6f max=%.6f override=%d"),CaptureName,GFrameCounter,MotionLens.MotionBlurAmount,MotionLens.MotionBlurMax,int32(MotionLens.bOverride_MotionBlurAmount));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_CAPTURE role=%s frame=%llu sample=%d time=%.6f wind_mps=%.6f,%.6f gust=%.6f camera_drift_cm=%.6f angle_deg=%.6f screenshot=1"),
            CloseGround?TEXT("Ground"):TEXT("Canopy"),GFrameCounter,Index,T,ActualWind.X,ActualWind.Y,Gust,Drift,Angle);
        Shot(CaptureName);
        Next(.6);
        break;
    }
    case 110:
        if(!Temporal1600)return Fail(TEXT("unexpected temporal terminal"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_1600 COMPLETE performance_windows=2 fixed_pose_frames=6 native_output=2560,1600 visual_review_required=1"));
        FPlatformMisc::RequestExit(false);return false;
    case 3:
    {
        if(!StudioCoverageSampleFrame(Names[Region],Now,GeoFrameWitnessScope,Wall,Gpu,Game,PriorFrame,PriorWall,Drop,GeoFrameWitness,GeoWideRequestFrame,GeoWideRequestWall))return true;
        Tap(EKeys::C);PC->SetControlRotation(FRotator(-58,Anchor.LookYaw,0));Next(1.);break;
    }
    case 4:
    {
        if(!ExplorerCrouch::Lowered(Walker)||!IsCaptureReady(TEXT("Ground")))return true;
        if(!Site->SampleEnvironment(Walker->GetActorLocation()).bValid)return Fail(TEXT("close ground contact unavailable"));
        if(AstraShadowScope&&Region==4){const auto S=AstraShadow(0x53480402u,TEXT("OfftrailGround"));if(S==StudioShadowWitness::EState::Pending)return true;if(S!=StudioShadowWitness::EState::Complete)return Fail(TEXT("actual Astra Offtrail Ground witness"));}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_GROUND scene=%s crouch=1 camera_world_cm=%s"),Names[Region],*CameraPose().ToCompactString());
        if(MatchedMaterial)MatchedLowHalf=Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if(SlopeSequenceRequested&&Region==3)return StartSlopeSequence(TEXT("Ground"),5);
        Shot(TEXT("Ground"));
        FString CloseMossArm;
        if(TerrainRoleScope&&(Region==0||Region==1||Region==4)&&FParse::Value(Args,TEXT("StudioHanamiPreview02RockMossFinish="),CloseMossArm)){
            TInlineComponentArray<UGenesisTerrain*> Roles(Site);UMaterialInstanceDynamic* CloseMID=nullptr;
            for(auto* Terrain:Roles){if(!IsValid(Terrain)||Terrain->GetOwner()!=Site||!Terrain->IsRegistered()||Terrain->GetNumSections()!=1)continue;auto* M=Cast<UMaterialInstanceDynamic>(Terrain->GetMaterial(0));if(!StudioCoverageSubstrateMaterialMatches(M,true))continue;if(CloseMID)return Fail(TEXT("ambiguous close moss material"));CloseMID=M;}
            auto* Camera=PC->PlayerCameraManager.Get();float Mode=-1.f,Active=-1.f;const auto Env=Site->SampleEnvironment(Walker->GetActorLocation());
            if(!Camera||!CloseMID||!Grounded()||!ExplorerCrouch::Lowered(Walker)||!Env.bValid||Env.Water.Valid||(CloseMossArm!=TEXT("reference")&&CloseMossArm!=TEXT("candidate"))||!CloseMID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioWeightDebug")),Mode)||Mode!=0.f||!CloseMID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioRockMossFinishActive")),Active)||Active!=(CloseMossArm==TEXT("candidate")?1.f:0.f))return Fail(TEXT("actual close moss dry seat/material refused"));
            TerrainRoleMID=CloseMID;TerrainRawEye=Camera->GetCameraLocation();TerrainRawAim=Camera->GetCameraRotation();TerrainRawFov=Camera->GetFOVAngle();TerrainRoleSetFrame=GFrameCounter;TerrainRoleRequestFrame=0;ReviewIndex=273;ReviewAt=Now+.25;StageDeadline=Now+45.;return true;
        }
        if(HabitatOptics){ReviewIndex=262;ReviewAt=Now+.7;StageDeadline=Now+30.;return true;}
        if(Region==3&&FParse::Param(Args,TEXT("StudioTileableRockWitness"))){ReviewIndex=261;ReviewAt=Now+.7;StageDeadline=Now+30.;return true;}
        Next(.7);break;
    }
    case 262:
        if(!HabitatOptics||!HabitatPending.IsEmpty()||HabitatCompleted!=2*(Region+1)||!Grounded()||!ExplorerCrouch::Lowered(Walker))return Fail(TEXT("actual habitat optics completion refused"));
        if(Region==2){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_HABITAT_COMPLETE scenes=3 frames=%d dry_crouch=1 diagnostic_only=1 raster_occupancy_verified=0"),HabitatCompleted);
            FPlatformMisc::RequestExit(false);return false;
        }
        Tap(EKeys::C);++Region;ReviewIndex=0;ReviewAt=Now+1.;StageDeadline=Now+150.;return true;
    case 261:
        if(!FParse::Param(Args,TEXT("StudioTileableRockWitness"))||Region!=3||!Grounded()||!ExplorerCrouch::Lowered(Walker))return Fail(TEXT("actual tileable rock final close camera refused"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_TILEABLE_ROCK_WITNESS COMPLETE poses=2 wide=1 ground=1 actual_dry_crouch=1 diagnostic_only=1"));
        FPlatformMisc::RequestExit(false);return false;
    case 5:
    {
        if(HydraulicClose&&Region==1&&!Site->StudioHydraulicContactSettled())return true;
        GroundWalkStart=Walker->GetActorLocation();
        if(!ChooseLow(Names[Region],GroundWalkStart,Anchor.LookYaw,HydraulicClose&&Region==1))return Fail(TEXT("no dry low lateral step"));
        GameKey(SideKey,true);Next(1.);break;
    }
    case 6:
    {
        GameKey(SideKey,false);if(!IsCaptureReady(TEXT("GroundShifted")))return true;
        if(AstraShadowScope&&Region==4){const auto S=AstraShadow(0x53480403u,TEXT("OfftrailGroundShifted"));if(S==StudioShadowWitness::EState::Pending)return true;if(S!=StudioShadowWitness::EState::Complete)return Fail(TEXT("actual Astra Offtrail shifted witness"));}
        if(MatchedMaterial&&MatchedNeighborStage>0){
            auto* Move=Walker->GetCharacterMovement();const auto* Capsule=Walker->GetCapsuleComponent();
            const FVector Local=Site->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation());
            const bool ExactXY=FVector2D::DistSquared(FVector2D(Local.X,Local.Y),MatchedNeighborM*100.)<=4.;
            // StudioCoverageSeat uses the standing 44/100 clearance and a
            // 112cm floor offset. Never teleport an already lowered capsule
            // to that standing seat (the first native comparison failed here).
            if(MatchedNeighborStage==1){
                if(ExplorerCrouch::Lowered(Walker)||Move->IsCrouching()||!Grounded())return true;
                FVector Seat;if(!Site->StudioCoverageSeat(MatchedNeighborM,Walker,Seat))return Fail(TEXT("matched neighbor actual standing seat refused"));
                const FVector TargetLocal=Site->GetActorTransform().InverseTransformPosition(Seat);
                if(FVector2D::DistSquared(FVector2D(TargetLocal.X,TargetLocal.Y),MatchedNeighborM*100.)>4.)return Fail(TEXT("matched exact neighbor not available"));
                Move->StopMovementImmediately();
                if(!Walker->TeleportTo(Seat,FRotator(0,Anchor.LookYaw,0),false,false))return Fail(TEXT("matched neighbor standing relocation refused"));
                PC->SetControlRotation(FRotator(-58,Anchor.LookYaw,0));MatchedNeighborStage=2;ReviewAt=Now+.5;return true;
            }
            if(MatchedNeighborStage==2){
                if(!ExactXY)return Fail(TEXT("matched neighbor actual standing position changed"));
                if(!Grounded()||ExplorerCrouch::Lowered(Walker)||Move->IsCrouching())return true;
                // Supported game input, not forced capsule or presentation.
                Tap(EKeys::C);MatchedNeighborStage=3;ReviewAt=Now+.8;return true;
            }
            if(!ExactXY)return Fail(TEXT("matched neighbor actual low position changed"));
            if(!Grounded()||!ExplorerCrouch::Lowered(Walker)||!Move->IsCrouching()||FMath::Abs(Capsule->GetScaledCapsuleHalfHeight()-MatchedLowHalf)>.2)return true;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MATERIAL_NEIGHBOR scene=%s local_cm=%.4f,%.4f,%.4f diagnostic_reseat=1 crouch=1 grounded=1 half_cm=%.3f initial_half_cm=%.3f"),Names[Region],Local.X,Local.Y,Local.Z,Capsule->GetScaledCapsuleHalfHeight(),MatchedLowHalf);
            Shot(TEXT("GroundShifted"));Next(.7);break;
        }
        if(SlopeSequenceRequested&&Region==3&&Walker->GetVelocity().Size2D()>1.)return true;
        const double Moved=FVector::Dist2D(GroundWalkStart,Walker->GetActorLocation());
        if(Moved<25.||!Grounded()||!ExplorerCrouch::Lowered(Walker))return Fail(TEXT("actual low lateral motion"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_GROUND_MOVE scene=%s actual_cm=%.2f camera_world_cm=%s"),Names[Region],Moved,*CameraPose().ToCompactString());
        if(SlopeSequenceRequested&&Region==3){
            // Unlike the multi-process comparison, all modes share the same
            // actual post-walk dry crouched endpoint. Do not stand or teleport
            // to a synthetic 1.2m seat on this steep terrain.
            const FVector End=Walker->GetActorLocation();
            const double Half=Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
            if(Moved<120.||!Grounded()||!ExplorerCrouch::Lowered(Walker)||!Walker->GetCharacterMovement()->IsCrouching()||
                FMath::Abs(Half-MatchedLowHalf)>.2)return Fail(TEXT("actual slope sequence shifted dry crouch witness refused"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SLOPE_SEQUENCE_NEIGHBOR actual_cm=%.4f start_world_cm=%.4f,%.4f,%.4f end_world_cm=%.4f,%.4f,%.4f half_cm=%.3f initial_half_cm=%.3f grounded=1 dry=1 crouch=1 actual_input=1 synthetic_reseat=0"),
                Moved,GroundWalkStart.X,GroundWalkStart.Y,GroundWalkStart.Z,End.X,End.Y,End.Z,Half,MatchedLowHalf);
            return StartSlopeSequence(TEXT("GroundShifted"),7);
        }
        if(MatchedMaterial){
            // Preserve the real lateral walk receipt first. Reposition only
            // this isolated comparison camera to the exact same neighbor
            // in all arms, within the already admitted dry corridor.
            const FVector Side=FRotator(0,Anchor.LookYaw+(SideKey==EKeys::D?90.:-90.),0).Vector();
            const FVector LocalDir=Site->GetActorTransform().InverseTransformVectorNoScale(Side);
            const FVector StartLocal=Site->GetActorTransform().InverseTransformPosition(GroundWalkStart)*.01;
            MatchedNeighborM=FVector2D(StartLocal.X,StartLocal.Y)+FVector2D(LocalDir.X,LocalDir.Y)*1.2;
            // Stand via the normal input before the actual standing seat.
            Tap(EKeys::C);MatchedNeighborStage=1;ReviewAt=Now+.3;return true;
        }
        if(HydraulicClose&&Region==1&&!LogLow(TEXT("Bank"),Moved))return Fail(TEXT("actual matched Bank low camera"));
        Shot(TEXT("GroundShifted"));Next(.7);break;
    }
    case 7:
        if(HydraulicClose&&Region==1){if(!Site->StudioHydraulicContactSettled())return true;UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_CONTACT_END scene=Bank settled=1"));}
        Tap(EKeys::C);PC->SetControlRotation(FRotator(0,Anchor.LookYaw,0));
        Next(1.);break;
    case 8:
    {
        if(!Grounded()||ExplorerCrouch::Lowered(Walker))return true;
        LocalWalkStart=Walker->GetActorLocation();bool HeadingFound=false;
        const double Base=Anchor.LookYaw+(Region==1?90.:0.);
        for(double Offset:{0.,22.5,-22.5,45.,-45.,67.5,-67.5,90.,-90.,112.5,-112.5,135.,-135.,157.5,-157.5,180.}){
            const FRotator Direction(0,Base+Offset,0);double Required=0.;int32 Samples=0;
            if(!DryCorridor(LocalWalkStart,Direction.Vector(),1.6,Required,Samples))continue;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_CORRIDOR scene=%s kind=walk required_cm=%.2f samples=%d dry_capsule=1 yaw=%.3f"),Names[Region],Required,Samples,Direction.Yaw);
            PC->SetControlRotation(Direction);HeadingFound=true;break;
        }
        if(!HeadingFound)return Fail(TEXT("no dry local walking heading"));
        GameKey(EKeys::W,true);Next(1.6);break;
    }
    case 9:
    {
        GameKey(EKeys::W,false);if(!IsCaptureReady(TEXT("Walked")))return true;const double Distance=FVector::Dist2D(LocalWalkStart,Walker->GetActorLocation());
        if(Distance<100.||!Grounded()){
            const auto End=Site->SampleEnvironment(Walker->GetActorLocation());
            UE_LOG(LogTemp,Warning,TEXT("STUDIO_COVERAGE_WALK_FAILED scene=%s actual_cm=%.3f moving_ground=%d water=%d valid=%d end=%s"),Names[Region],Distance,int32(Walker->GetCharacterMovement()->IsMovingOnGround()),int32(End.Water.Valid),int32(End.bValid),*Walker->GetActorLocation().ToCompactString());
            return Fail(TEXT("local real walk obstructed or not grounded"));
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_WALK scene=%s actual_cm=%.2f"),Names[Region],Distance);
        if(AstraShadowScope&&Region==1){const auto S=AstraShadow(0x53480401u,TEXT("BankWalked"));if(S==StudioShadowWitness::EState::Pending)return true;if(S!=StudioShadowWitness::EState::Complete)return Fail(TEXT("actual Astra Bank walked witness"));}
        Shot(TEXT("Walked"));Next(.7);break;
    }
    case 10:
        if(Region!=0){++Region;ReviewIndex=0;ReviewAt=Now+.1;StageDeadline=0.;return true;}
        // Same actual stationary camera view for time-ordered wind evidence.
        // Frame differences alone do not prove branch-level wind correctness.
        PC->SetControlRotation(FRotator(-4,Anchor.LookYaw,0));Next(1.);break;
    case 11:case 12:case 13:
    {
        if(!PC->PlayerCameraManager)return Fail(TEXT("actual wind camera missing"));
        if(!IsCaptureReady(ReviewIndex==11?TEXT("WindA"):ReviewIndex==12?TEXT("WindB"):TEXT("WindC")))return true;
        const FVector View=PC->PlayerCameraManager->GetCameraLocation();const FRotator Rotation=PC->PlayerCameraManager->GetCameraRotation();
        if(ReviewIndex==11){WindCamera=View;WindRotation=Rotation;}
        const double Drift=FVector::Dist(WindCamera,View);if(Drift>8.||FMath::RadiansToDegrees(Rotation.Quaternion().AngularDistance(WindRotation.Quaternion()))>1.5)return Fail(TEXT("wind camera not stable"));
        const double T=GetWorld()->GetTimeSeconds();const auto W=Site->WindAt(T);const float G=Site->GustAt(Walker->GetActorLocation(),T);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_WIND scene=%s frame=%llu seq=%d time=%.4f wind_mps=%.4f,%.4f gust=%.4f camera_drift_cm=%.3f"),
            Names[Region],static_cast<unsigned long long>(GFrameCounter),ReviewIndex-11,T,W.X,W.Y,G,Drift);
        Shot(ReviewIndex==11?TEXT("WindA"):ReviewIndex==12?TEXT("WindB"):TEXT("WindC"));
        if(ReviewIndex==13){++Region;ReviewIndex=0;ReviewAt=Now+.2;StageDeadline=0.;return true;}
        Next(.75);break;
    }
    default:return Fail(TEXT("unexpected coverage state"));
    }
    return true;
    });
}
#elif WITH_EDITOR
bool AWayfinderHUD::StudioCoverageStep(float){return false;}
#endif
