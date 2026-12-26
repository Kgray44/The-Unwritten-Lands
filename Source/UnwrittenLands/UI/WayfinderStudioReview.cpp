#include "WayfinderHUD.h"
#if UE_BUILD_DEVELOPMENT
#include "WayfinderMenu.h"
#include "Containers/Ticker.h"
#include "../WildwoodStudio/StudioRoute.h"
#include "../WildwoodStudio/StudioCaptureReadiness.h"
#include "../WildwoodStudio/ForestArtNative.h"
#include "../Verdant/LanternPalette.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "UnrealClient.h"

// Native disposable profile route. Use actual menu key handling, gameplay
// movement and return/re-entry. No direct owner setters or fake captures.
void AWayfinderHUD::StartStudioReview()
{
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    if(!WildwoodStudio::ProjectEnabled(GetWorld())||!FApp::IsUnattended()||
       !FParse::Param(Args,TEXT("WildwoodStudioReview"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
       !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||
       !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-")))return;
    StudioReviewAt=FPlatformTime::Seconds()+3.;
    // The named local preview requires eight consecutive actual rendered frames.
    // Its review runs every frame; explicit StudioReviewAt deadlines still govern
    // input and menu actions. Older diagnostic review retains its 10Hz cadence.
    const float ReviewInterval=(WildwoodStudio::LocalPreviewCommandScope()||WildwoodStudio::HanamiPreview02Scope())?0.f:.1f;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this,&AWayfinderHUD::StudioReviewStep),ReviewInterval);
}
bool AWayfinderHUD::StudioReviewStep(float)
{
    static int32 Phase=0;static uint32 FirstDigest=0;static FGuid FirstWorldId;
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    if(!WildwoodStudio::ProjectEnabled(GetWorld())||!FApp::IsUnattended()||
       !FParse::Param(Args,TEXT("WildwoodStudioReview"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
       !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||
       !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-")))return false;
    const double Now=FPlatformTime::Seconds();
    const auto Fail=[&](const TCHAR* Why){UE_LOG(LogTemp,Error,TEXT("STUDIO_REVIEW FAIL phase=%d step=%d reason=%s"),Phase,StudioReviewIndex,Why);FPlatformMisc::RequestExitWithStatus(false,1);return false;};
    if(Now<StudioReviewAt||FScreenshotRequest::IsScreenshotRequested())return true;
    // BeginPlay builds the Studio terrain/asset gate synchronously. Once that
    // explicit world exists but refused admission there is no pawn to wait for.
    if(WildwoodStudio::Visiting(GetWorld())&&GetWorld()->HasBegunPlay()&&Session)
        if(const auto* Rejected=Session->Island();Rejected&&Rejected->StudioWorld&&!Rejected->Ready)
            return Fail(TEXT("actual Studio admission refused"));
    if(!Session||!Session->IsReady()||!Session->PC.IsValid())return Now<StudioReviewAt+180.?true:Fail(TEXT("actual player not admitted"));
    auto* PC=Session->PC.Get();auto* Walker=PC->GetCharacter();auto* Site=Session->Island();
    if(!Walker||!Site)return Fail(TEXT("world owner or player missing"));
    auto& Slate=FSlateApplication::Get();
    const auto Key=[&](FKey K){const FKeyEvent E(K,FModifierKeysState(),0,false,0,0);Slate.ProcessKeyDownEvent(E);Slate.ProcessKeyUpEvent(E);};
    const auto Go=[&](const TCHAR* Label){
        if(!Menu)return false;
        Slate.SetKeyboardFocus(Menu.ToSharedRef(),EFocusCause::SetDirectly);
        if(!Menu->HasKeyboardFocus())return false;
        const int32 Target=Menu->Rows.IndexOfByPredicate([&](const FFieldRow& R){return R.Label==Label&&!!R.Execute;});
        if(Target<0)return false;
        for(int32 I=0;Menu&&Menu->Focus!=Target&&I<Menu->Rows.Num();++I)Key(EKeys::Down);
        if(!Menu||Menu->Focus!=Target)return false;Key(EKeys::Enter);return true;
    };
    const auto GameKey=[&](FKey K,bool Down){PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(K),Down?IE_Pressed:IE_Released,Down?1.f:0.f));};
    const auto Tap=[&](FKey K){GameKey(K,true);GameKey(K,false);};
    const auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),true,false);};
    const auto NoSaves=[&](){TArray<FString> Files;IFileManager::Get().FindFiles(Files,*(FPaths::ProjectSavedDir()/TEXT("SaveGames/*.sav")),true,false);return Files.IsEmpty();};
    const bool Studio=WildwoodStudio::Visiting(GetWorld());
    if((Phase==0||Phase==2)&&!Studio)
    {
        switch(StudioReviewIndex){
        case 0:
            if(!Menu||!Session->FrontDoor)return Now<StudioReviewAt+60.?true:Fail(TEXT("real Windward front door"));
            if(!NoSaves()||Site->StudioWorld||!PC->LocalWalkState().bWaymarks)return Fail(TEXT("separate initial profile"));
            if(Phase==0)Shot(TEXT("StudioBeforeSelection"));
            if(!Go(TEXT("Explore Verdant Valleys")))return Fail(TEXT("valley menu"));
            break;
        case 1:if(!Go(WildwoodStudio::HanamiPreview02Scope()?TEXT("Hanami - Rosewater"):TEXT("Wildwood Studio")))return Fail(TEXT("studio destination row"));break;
        case 2:
            if(!Menu||Menu->Page!=EFieldPage::Confirm)return Fail(TEXT("no-save confirmation"));
            Shot(Phase==0?TEXT("StudioConfirm"):TEXT("StudioReturnConfirm"));
            break;
        case 3:
            ++Phase;
            if(!Go(WildwoodStudio::HanamiPreview02Scope()?TEXT("Enter Hanami"):TEXT("Enter Wildwood Studio")))return Fail(TEXT("real studio travel"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_REVIEW travel phase=%d"),Phase);return false;
        default:return Fail(TEXT("unexpected title step"));
        }
    }
    else if((Phase==1||Phase==3)&&Studio)
    {
        if(!Site->StudioWorld||PC->LocalWalkState().bWaymarks||!NoSaves())return Fail(TEXT("studio save authority leaked"));
        switch(StudioReviewIndex){
        case 0:
        {
            if(Menu||!Walker->GetCharacterMovement()->IsMovingOnGround())return Now<StudioReviewAt+40.?true:Fail(TEXT("actual dry ground arrival"));
            const double Amp=Verdant::Lantern::DynamicWindAmplitude(GetWorld());
            if(!Verdant::Lantern::HasDynamicWind(GetWorld()))return Fail(TEXT("actual wind subsystem not admitted"));
            if(!FMath::IsFinite(Amp)||Amp<0.)return Now<StudioReviewAt+40.?true:Fail(TEXT("native wind still unresolved after rendering"));
            const double Wind=Site->WindAt(GetWorld()->GetTimeSeconds()).Size();
            if(Wind>.05&&Amp<=0.)return Now<StudioReviewAt+40.?true:Fail(TEXT("nonzero live wind not resolved"));
            if(!StudioColdFrame){
                StudioColdFrame=GFrameCounter;
                Site->StudioGroundTextureReadback(Phase==1?TEXT("ArrivalCold"):TEXT("ReentryCold"),true);
                WildwoodStudio::ForestArt::LogNativeResidency(*Site,Phase==1?TEXT("ArrivalCold"):TEXT("ReentryCold"));
                Shot(Phase==1?TEXT("StudioArrivalCold"):TEXT("StudioReenteredCold"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_RENDER_COLD phase=%d frame=%llu"),Phase,static_cast<unsigned long long>(StudioColdFrame));
                return true;
            }
            int32 Near=0,Canopy=0;
            if(!Site->StudioArrivalResident(Near,Canopy))return Now<StudioReviewAt+180.?true:Fail(TEXT("actual surrounding forest residency did not settle"));
            if(!StudioResidentFrame){StudioResidentFrame=GFrameCounter;return true;}
            if(GFrameCounter<StudioResidentFrame+180)return Now<StudioReviewAt+180.?true:Fail(TEXT("actual rendered forest settle deadline"));
            if(FParse::Param(Args,TEXT("WildwoodStudioCurtainReview"))&&StudioCurtainActive)return Now<StudioReviewAt+180.?true:Fail(TEXT("actual player loading curtain did not release"));
            const FString GroundStage=Phase==1?TEXT("ArrivalSettled"):TEXT("ReentrySettled");
            if(!Site->StudioGroundTextureReadback(GroundStage,false))return Now<StudioReviewAt+180.?true:Fail(TEXT("actual ground textures remain unresolved"));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            static WildwoodStudio::FStudioCaptureReadiness LocalCapture;
            if(WildwoodStudio::LocalPreviewEnabled(GetWorld())&&!LocalCapture.Poll(GroundStage))return Now<StudioReviewAt+180.?true:Fail(TEXT("actual local preview shader/asset settle deadline"));
#endif
            Site->StudioGroundTextureReadback(GroundStage,true);
            const auto CVar=[](const TCHAR* Name){const auto* C=IConsoleManager::Get().FindConsoleVariable(Name);return C?C->GetFloat():-999.;};
            const double Yaw=PC->GetControlRotation().Yaw,Camera=PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraRotation().Yaw:Yaw;
            if(FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw,Site->StudioArrivalYaw()))>5.)return Fail(TEXT("actual scenic arrival facing mismatch"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_RENDER_SETTLED phase=%d cold_frame=%llu resident_frame=%llu frame=%llu near=%d canopy=%d requested_yaw=%.3f control_yaw=%.3f camera_yaw=%.3f nanite=%.3f foliage=%.3f screen_pct=%.3f pixels_edge=%.3f"),
                Phase,static_cast<unsigned long long>(StudioColdFrame),static_cast<unsigned long long>(StudioResidentFrame),static_cast<unsigned long long>(GFrameCounter),Near,Canopy,Site->StudioArrivalYaw(),Yaw,Camera,
                CVar(TEXT("r.Nanite")),CVar(TEXT("r.Nanite.Foliage")),CVar(TEXT("r.ScreenPercentage")),CVar(TEXT("r.Nanite.MaxPixelsPerEdge")));
            WildwoodStudio::ForestArt::LogNativeResidency(*Site,Phase==1?TEXT("ArrivalSettled"):TEXT("ReentrySettled"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_OWNER phase=%d actual_subsystem=1 amplitude=%.6f wind_mps=%.6f"),Phase,Amp,Wind);
            const auto R=Site->SampleEnvironment(Walker->GetActorLocation());double Floor=0.;
            if(!R.bValid||R.Water.Valid||!Site->FloorAt(Walker->GetActorLocation(),Floor))return Fail(TEXT("authoritative floor readback"));
            if(Phase==3){
                if(Site->Digest!=FirstDigest||Site->WorldId==FirstWorldId)return Fail(TEXT("deterministic terrain/new visit identity"));
                Shot(TEXT("StudioReentered"));UE_LOG(LogTemp,Display,TEXT("STUDIO_REVIEW reentry digest=%08x new_world=1 saves=0"),Site->Digest);
                break;
            }
            FirstDigest=Site->Digest;FirstWorldId=Site->WorldId;StudioWalkStart=Walker->GetActorLocation();
            Shot(TEXT("StudioArrival"));UE_LOG(LogTemp,Display,TEXT("STUDIO_REVIEW arrived digest=%08x floor=%.2f"),Site->Digest,Floor);break;
        }
        case 1:
            if(Phase==3){UE_LOG(LogTemp,Display,TEXT("STUDIO_REVIEW_LOCAL PASS menu_travel=1 real_walk=1 no_saves=1 return=1 reentry=1"));FPlatformMisc::RequestExit(false);return false;}
            GameKey(EKeys::W,true);StudioReviewAt=Now+3.;++StudioReviewIndex;return true;
        case 2:
        {
            GameKey(EKeys::W,false);const double ActualWalkDistance=FVector::Dist2D(StudioWalkStart,Walker->GetActorLocation());
            if(ActualWalkDistance<200.||!Walker->GetCharacterMovement()->IsMovingOnGround())return Fail(TEXT("real movement"));
            Shot(TEXT("StudioWalked"));UE_LOG(LogTemp,Display,TEXT("STUDIO_REVIEW walked_cm=%.1f"),ActualWalkDistance);break;
        }
        case 3:Tap(EKeys::K);break;
        case 4:if(!NoSaves())return Fail(TEXT("save attempted in isolated visit"));Tap(EKeys::F10);break;
        case 5:if(!Menu||!Go(TEXT("Return to Windward")))return Fail(TEXT("real studio return menu"));break;
        case 6:Shot(TEXT("StudioLeaveConfirm"));break;
        case 7:
            Phase=2;if(!Go(TEXT("Leave Wildwood Studio")))return Fail(TEXT("real return travel"));return false;
        default:return Fail(TEXT("unexpected studio step"));
        }
    }
    else return Fail(TEXT("unexpected map and phase"));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_REVIEW phase=%d step=%d ok=1"),Phase,StudioReviewIndex++);
    StudioReviewAt=Now+.9;return true;
}
#endif
