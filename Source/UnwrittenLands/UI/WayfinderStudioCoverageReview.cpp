#include "WayfinderHUD.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WayfinderMenu.h"
#include "../WildwoodStudio/StudioRoute.h"
#include "../WildwoodStudio/ForestArtNative.h"
#include "../WildwoodStudio/StudioLumenGeometryWitness.h"
#include "../WildwoodStudio/StudioSkeletalRTGeometryWitness.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "../Character/ExplorerCrouch.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "UnrealClient.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "HAL/IConsoleManager.h"

// Geography diagnostics use explicit test-only relocations between regions;
// actual ordinary local walking, crouch, ground contact and rendered captures
// are independently witnessed. Never report a continuous walked route.
bool AWayfinderHUD::StudioCoverageStep(float)
{
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    if(!WildwoodStudio::Visiting(GetWorld())||!FApp::IsUnattended()||
       !FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
       !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||
       !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-")))return false;
    static int32 Region=0;static AIsland::FStudioCoveragePoint Anchor,FirstAnchor;
    static TArray<FVector2D> Chosen;static TArray<double> Wall,Gpu,Game;
    static uint64 PriorFrame=0,ResidentFrame=0;static double PriorWall=0.,StageDeadline=0.;
    static FVector LocalWalkStart=FVector::ZeroVector,GroundWalkStart=FVector::ZeroVector,WindCamera=FVector::ZeroVector;
    static FKey SideKey=EKeys::D;
    static FRotator WindRotation=FRotator::ZeroRotator;
    static int32 Drop=0;
    static WildwoodStudio::FStudioLumenGeometryWitness HitWitness;
    const TCHAR* Names[]={TEXT("Forest"),TEXT("Bank"),TEXT("Raised"),TEXT("Slope"),TEXT("Offtrail"),TEXT("ForestReturn")};
    const double Now=FPlatformTime::Seconds();
    const auto Fail=[&](const TCHAR* Why){
        UE_LOG(LogTemp,Error,TEXT("STUDIO_COVERAGE FAIL region=%d step=%d reason=%s"),Region,ReviewIndex,Why);
        FPlatformMisc::RequestExitWithStatus(false,1);return false;
    };
    if(Region>=int32(UE_ARRAY_COUNT(Names))){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6"));
        FPlatformMisc::RequestExit(false);return false;
    }
    if(GetWorld()->HasBegunPlay()&&Session)
        if(const auto* Refused=Session->Island();Refused&&Refused->StudioWorld&&!Refused->Ready)return Fail(TEXT("actual Studio admission refused"));
    if(!Session||!Session->IsReady()||!Session->PC.IsValid())return Now<ReviewAt+180.?true:Fail(TEXT("real player unavailable"));
    auto* PC=Session->PC.Get();auto* Walker=PC->GetCharacter();auto* Site=Session->Island();
    if(!Walker||!Site||!Site->StudioWorld||PC->LocalWalkState().bWaymarks||Menu)return Fail(TEXT("incorrect private studio owner"));
    if(Now<ReviewAt||FScreenshotRequest::IsScreenshotRequested())return true;
    if(StageDeadline>0.&&Now>StageDeadline)return Fail(TEXT("bounded scene admission/frame deadline"));
    const auto Next=[&](double Wait=.5,double Limit=150.){++ReviewIndex;ReviewAt=Now+Wait;StageDeadline=Now+Limit;};
    const auto GameKey=[&](FKey K,bool Down){PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(K),Down?IE_Pressed:IE_Released,Down?1.f:0.f));};
    const auto Tap=[&](FKey K){GameKey(K,true);GameKey(K,false);};
    const auto Shot=[&](const TCHAR* Suffix){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("StudioCoverage"))+Names[Region]+Suffix+TEXT(".png")),true,false);
    };
    const auto Grounded=[&](){const auto Read=Site->SampleEnvironment(Walker->GetActorLocation());return Walker->GetCharacterMovement()->IsMovingOnGround()&&Read.bValid&&!Read.Water.Valid;};
    const auto CameraPose=[&](){return PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation():Walker->GetActorLocation();};
    const auto GetCVar=[](const TCHAR* Name){const auto* V=IConsoleManager::Get().FindConsoleVariable(Name);return V?V->GetInt():-999;};
    const auto ReadLighting=[&](){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_LIGHT scene=%s rt=%d rt_enable=%d lumen_hw=%d gi_method=%d vsm=%d volumetric=%d adaptation=%d"),
            Names[Region],GetCVar(TEXT("r.RayTracing")),GetCVar(TEXT("r.RayTracing.Enable")),GetCVar(TEXT("r.Lumen.HardwareRayTracing")),
            GetCVar(TEXT("r.DynamicGlobalIlluminationMethod")),GetCVar(TEXT("r.Shadow.Virtual.Enable")),GetCVar(TEXT("r.VolumetricFog")),GetCVar(TEXT("r.EyeAdaptationQuality")));
    };
    switch(ReviewIndex)
    {
    case 0:
    {
        if(Region==5)Anchor=FirstAnchor;
        else if(!Site->StudioCoverageProbe(Region,TArrayView<const FVector2D>(Chosen),Anchor))return Fail(TEXT("actual habitat anchor absent"));
        if(Region==0)FirstAnchor=Anchor;
        FVector Seat;if(!Site->StudioCoverageSeat(Anchor.LocalM,Walker,Seat))return Fail(TEXT("actual terrain seat not found"));
        // Actual diagnostic reposition only, preserving world generation and
        // never pretending to have walked between distant sites.
        if(!Walker->TeleportTo(Seat,FRotator(0,Anchor.LookYaw,0),false,false))return Fail(TEXT("diagnostic seat refused"));
        PC->SetControlRotation(FRotator(0,Anchor.LookYaw,0));
        if(Region<5)Chosen.Add(Anchor.LocalM);Next(1.);break;
    }
    case 1:
    {
        int32 Near=0,Canopy=0;if(!Site->StudioCoverageResident(Anchor.LocalM,Near,Canopy))return true;
        FVector Seat;if(!Site->StudioCoverageSeat(Anchor.LocalM,Walker,Seat))return Fail(TEXT("actual collision after resident art"));
        if(!Walker->TeleportTo(Seat,FRotator(0,Anchor.LookYaw,0),false,false))return Fail(TEXT("resident seat refused"));
        PC->SetControlRotation(FRotator(-4,Anchor.LookYaw,0));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_ANCHOR scene=%s xy_m=%.3f,%.3f height_m=%.3f slope=%.4f wet_distance_m=%.2f canopy=%.3f fern=%.3f rock=%.3f moisture=%.3f exposure=%.3f near_tiles=%d canopy_tiles=%d diagnostic=1"),
            Names[Region],Anchor.LocalM.X,Anchor.LocalM.Y,Anchor.HeightM,Anchor.Slope,Anchor.WetDistanceM,Anchor.Canopy,Anchor.Fern,Anchor.Rock,Anchor.Moisture,Anchor.Exposure,Near,Canopy);
        ResidentFrame=GFrameCounter;Next(2.);break;
    }
    case 2:
        if(!Grounded()||GFrameCounter<ResidentFrame+180)return true;
        {const FString Stage=FString(TEXT("Coverage"))+Names[Region];
        if(!Site->StudioGroundTextureReadback(Stage,false))return true;
        const auto Hit=HitWitness.Tick(Names[Region],PC->PlayerCameraManager,FPaths::ProjectSavedDir());
        if(Hit==WildwoodStudio::FStudioLumenGeometryWitness::EResult::Waiting)return true;
        if(Hit==WildwoodStudio::FStudioLumenGeometryWitness::EResult::Failed)return Fail(TEXT("hardware geometry witness"));
#if RHI_RAYTRACING
        if(Hit==WildwoodStudio::FStudioLumenGeometryWitness::EResult::Complete)
        {
            TInlineComponentArray<UInstancedSkinnedMeshComponent*> TreeBatches(Site);
            UInstancedSkinnedMeshComponent* Closest=nullptr;double Distance=TNumericLimits<double>::Max();
            for(auto* Batch:TreeBatches)
            {
                if(!IsValid(Batch)||!Batch->IsRegistered()||!Batch->ComponentHasTag(TEXT("StudioNativeTree"))||
                    !GetPathNameSafe(Batch->GetSkinnedAsset()).EndsWith(TEXT("Tree_Norway_Spruce_01_C.Tree_Norway_Spruce_01_C")))continue;
                const double D=FVector::DistSquared(Batch->Bounds.Origin,CameraPose());
                if(D<Distance){Closest=Batch;Distance=D;}
            }
            if(Closest)WildwoodStudio::QueueSkeletalRTGeometryWitness(*Closest,Names[Region]);
            else UE_LOG(LogTemp,Display,TEXT("STUDIO_SKELETAL_RT scene=%s actual_component=0 observed=0 reason=representative_absent"),Names[Region]);
        }
#endif
        if(!Site->StudioCoverageArtWitness(Anchor,Names[Region]))return Fail(TEXT("actual resident terrain/asset seat witness missing"));
        Site->StudioGroundTextureReadback(Stage,true);
        WildwoodStudio::ForestArt::LogNativeResidency(*Site,Stage);}
        ReadLighting();Shot(TEXT("Wide"));Next(.7);break;
    case 3:
    {
        // Sample actual engine-frame cadence, not display refresh or timer
        // frequency. Skip nonconsecutive samples instead of inventing time.
        const uint64 Frame=GFrameCounter;
        if(Frame==PriorFrame)return true;
        if(PriorFrame&&Frame==PriorFrame+1&&Now>PriorWall){
            Wall.Add((Now-PriorWall)*1000.);
            Game.Add(FApp::GetDeltaTime()*1000.);
            const uint32 Cycle=GDynamicRHI?RHIGetGPUFrameCycles(0):0;
            if(Cycle)Gpu.Add(FPlatformTime::ToMilliseconds(Cycle));
        }else if(PriorFrame)++Drop;
        PriorFrame=Frame;PriorWall=Now;
        if(Wall.Num()<180)return true;
        Wall.Sort();Game.Sort();Gpu.Sort();double Sum=0.,Tail=0.;
        for(double M:Wall)Sum+=M;const int32 Count=Wall.Num(),TailCount=FMath::Max(1,FMath::CeilToInt(Count*.01));
        for(int32 I=Count-TailCount;I<Count;++I)Tail+=Wall[I];
        FTextureMemoryStats Mem;if(GDynamicRHI)RHIGetTextureMemoryStats(Mem);
        const auto Host=FPlatformMemory::GetStats();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_PERF scene=%s frames=%d skipped=%d wall_fps=%.3f one_percent_low_fps=%.3f p95_ms=%.3f p99_ms=%.3f engine_dt_p50_ms=%.3f gpu_cycle_ms_p50=%.3f gpu_samples=%d process_ram_bytes=%llu available_ram_bytes=%llu texture_stream_bytes=%llu texture_nonstream_bytes=%llu dedicated_bytes=%lld graphics_budget_bytes=%lld"),
            Names[Region],Count,Drop,1000.*Count/Sum,1000.*TailCount/Tail,Wall[Count*95/100],Wall[Count*99/100],Game[Game.Num()/2],Gpu.IsEmpty()?-1.:Gpu[Gpu.Num()/2],Gpu.Num(),
            static_cast<unsigned long long>(Host.UsedPhysical),static_cast<unsigned long long>(Host.AvailablePhysical),
            static_cast<unsigned long long>(Mem.StreamingMemorySize),static_cast<unsigned long long>(Mem.NonStreamingMemorySize),static_cast<long long>(Mem.DedicatedVideoMemory),static_cast<long long>(Mem.TotalGraphicsMemory));
        Wall.Reset();Game.Reset();Gpu.Reset();PriorFrame=0;PriorWall=0.;Drop=0;
        Tap(EKeys::C);PC->SetControlRotation(FRotator(-58,Anchor.LookYaw,0));Next(1.);break;
    }
    case 4:
        if(!ExplorerCrouch::Lowered(Walker))return true;
        if(!Site->SampleEnvironment(Walker->GetActorLocation()).bValid)return Fail(TEXT("close ground contact unavailable"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_GROUND scene=%s crouch=1 camera_world_cm=%s"),Names[Region],*CameraPose().ToCompactString());
        Shot(TEXT("Ground"));Next(.7);break;
    case 5:
    {
        GroundWalkStart=Walker->GetActorLocation();bool FoundSide=false;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioCoverageGroundWalk),true);Params.AddIgnoredActor(Walker);
        for(bool Right:{true,false}){
            const FVector Side=FRotator(0,Anchor.LookYaw+(Right?90.:-90.),0).Vector();
            const FVector To=GroundWalkStart+Side*100.;const auto Sample=Site->SampleEnvironment(To);FHitResult Hit;
            if(!Sample.bValid||Sample.Water.Valid||GetWorld()->LineTraceSingleByChannel(Hit,GroundWalkStart,To,ECC_Visibility,Params))continue;
            SideKey=Right?EKeys::D:EKeys::A;FoundSide=true;break;
        }
        if(!FoundSide)return Fail(TEXT("no dry low lateral step"));
        GameKey(SideKey,true);Next(1.);break;
    }
    case 6:
    {
        GameKey(SideKey,false);const double Moved=FVector::Dist2D(GroundWalkStart,Walker->GetActorLocation());
        if(Moved<25.||!Grounded()||!ExplorerCrouch::Lowered(Walker))return Fail(TEXT("actual low lateral motion"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_GROUND_MOVE scene=%s actual_cm=%.2f camera_world_cm=%s"),Names[Region],Moved,*CameraPose().ToCompactString());
        Shot(TEXT("GroundShifted"));Next(.7);break;
    }
    case 7:
        Tap(EKeys::C);PC->SetControlRotation(FRotator(0,Anchor.LookYaw,0));
        Next(1.);break;
    case 8:
    {
        if(!Grounded()||ExplorerCrouch::Lowered(Walker))return true;
        LocalWalkStart=Walker->GetActorLocation();bool HeadingFound=false;
        const double Base=Anchor.LookYaw+(Region==1?90.:0.);
        FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioCoverageWalk),true);Params.AddIgnoredActor(Walker);
        for(double Offset:{0.,45.,-45.,90.,-90.,135.,-135.,180.}){
            const FRotator Direction(0,Base+Offset,0);const FVector To=LocalWalkStart+Direction.Vector()*250.;
            const auto Beyond=Site->SampleEnvironment(To);FHitResult Hit;
            if(!Beyond.bValid||Beyond.Water.Valid||GetWorld()->LineTraceSingleByChannel(Hit,LocalWalkStart,To,ECC_Visibility,Params))continue;
            PC->SetControlRotation(Direction);HeadingFound=true;break;
        }
        if(!HeadingFound)return Fail(TEXT("no dry local walking heading"));
        GameKey(EKeys::W,true);Next(1.6);break;
    }
    case 9:
    {
        GameKey(EKeys::W,false);const double Distance=FVector::Dist2D(LocalWalkStart,Walker->GetActorLocation());
        if(Distance<100.||!Grounded())return Fail(TEXT("local real walk obstructed or not grounded"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_WALK scene=%s actual_cm=%.2f"),Names[Region],Distance);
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
}
#elif WITH_EDITOR
bool AWayfinderHUD::StudioCoverageStep(float){return false;}
#endif
