#include "KestrelPractice.h"
#if UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "../UI/WayfinderHUD.h"
#include "Containers/Ticker.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "InputKeyEventArgs.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UnrealClient.h"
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
    bool End(bool Pass,const TCHAR* Reason){if(Practice.IsValid())Practice->Stop();UE_LOG(LogTemp,Display,TEXT("KESTREL_NATIVE_PROBE %s %s max_lift=%.2f"),Pass?TEXT("PASS"):TEXT("FAIL"),Reason,MaxLift);FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);return false;}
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
    bool Tick(float){
        TArray<FString> Leases;IFileManager::Get().FindFiles(Leases,*(Root/TEXT("lease-*")),true,false);
        if(!Leases.IsEmpty()||IFileManager::Get().FileExists(*Signal)){UE_LOG(LogTemp,Display,TEXT("GENESIS_SMOKE YIELD player launch"));FPlatformMisc::RequestExitWithStatus(false,75);return false;}
        const double Now=FPlatformTime::Seconds();if(Now-Start>75.)return End(false,TEXT("timeout"));
        if(!PC.IsValid()||!HUD.IsValid())return End(false,TEXT("controller missing"));
        auto* C=PC->GetCharacter();if(!C||!C->GetWorld()||!C->GetCharacterMovement())return true;
        if(Stage==0){
            AIsland* Island=nullptr;for(TActorIterator<AIsland> It(C->GetWorld());It;++It)if(It->Ready){Island=*It;break;}if(!Island)return true;
            if(!C->GetCharacterMovement()->IsMovingOnGround()||Now-Start<2.)return true;
            const auto Sample=Island->SampleEnvironment(C->GetActorLocation());if(!Sample.bValid)return true;
            HUD->CloseFieldMenu();
            auto* K=C->FindComponentByClass<UKestrelPractice>();if(!K){K=NewObject<UKestrelPractice>(C,NAME_None,RF_Transient);C->AddInstanceComponent(K);K->RegisterComponent();}
            if(!K->Start(Island))return End(false,TEXT("equip"));Practice=K;
            if(PC->BoundKey(EKeys::F4)!=EKeys::F4||!PressThroughViewport(PC->BoundKey(EKeys::F4))||K->FieldReadout().Mode!=Kestrel::ReadoutMode::GroundArmed)return End(false,TEXT("default viewport ground arm"));
            FString Reason;
            if(!PC->BindLocalKey(EKeys::F4,EKeys::Q,Reason)||PC->BoundKey(EKeys::F4)!=EKeys::Q||!PressThroughViewport(PC->BoundKey(EKeys::F4))||K->FieldReadout().Mode!=Kestrel::ReadoutMode::Ground)return End(false,TEXT("remapped viewport cancel"));
            if(!PC->BindLocalKey(EKeys::F4,EKeys::F4,Reason)||PC->BoundKey(EKeys::F4)!=EKeys::F4||!PressThroughViewport(EKeys::LeftMouseButton)||K->FieldReadout().Mode!=Kestrel::ReadoutMode::GroundArmed)return End(false,TEXT("mouse ground arm"));
            if(LowJump){
                Launch=C->GetActorLocation();Stage=10;StepAt=Now;
                if(!PressThroughViewport(PC->BoundKey(EKeys::SpaceBar),false))return End(false,TEXT("ordinary jump input"));
                return true;
            }
            Launch=C->GetActorLocation()+FVector(0,0,4500);
            if(!C->SetActorLocation(Launch,false,nullptr,ETeleportType::TeleportPhysics))return End(false,TEXT("private airborne setup"));
            C->GetCharacterMovement()->SetMovementMode(MOVE_Falling);C->GetCharacterMovement()->Velocity=C->GetActorForwardVector().GetSafeNormal2D()*1300;
            Stage=1;StepAt=Now;return true;
        }
        if(!Practice.IsValid())return End(false,TEXT("practice destroyed"));
        MaxLift=FMath::Max(MaxLift,Practice->LastLiftNewtons());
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
            if(Practice->OpenFraction()==1.&&MaxLift>5.){
                const auto Readout=Practice->FieldReadout();if(Readout.Mode!=Kestrel::ReadoutMode::Flying||Readout.Percent!=100||Readout.AirspeedMs<=0||Readout.LiftN<=0)return End(false,TEXT("flight guide not reporting real loaded state"));
                UE_LOG(LogTemp,Display,TEXT("KESTREL_NATIVE_PROBE loaded open=%.3f lift=%.2f position_delta=%.2f"),Practice->OpenFraction(),MaxLift,FVector::Distance(Launch,C->GetActorLocation()));
                if(FVector::Distance(Launch,C->GetActorLocation())<100.)return End(false,TEXT("no actual movement"));
                const FString Shot=FPaths::ProjectSavedDir()/TEXT("KestrelNativeFlight.png");
                if(!IFileManager::Get().FileExists(*Shot)&&!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Shot,false,false,false);
                Stage=2;StepAt=Now;return true;
            }if(Now-StepAt>5.)return End(false,TEXT("wing never loaded or no physical lift"));
        } else if(Stage==2){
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
            if(Practice->OpenFraction()==0.&&Practice->VisualFraction()==0.){const auto R=Practice->FieldReadout();if((R.Mode!=Kestrel::ReadoutMode::Ready&&R.Mode!=Kestrel::ReadoutMode::Ground)||R.LiftN!=0)return End(false,TEXT("stale lift after fold"));Stage=4;StepAt=Now;}
            if(Stage==3&&Now-StepAt>4.)return End(false,TEXT("fold timeout"));
        } else if(Stage==4&&Now-StepAt>.45){
            if(MotionShots<8)return End(false,TEXT("native motion evidence insufficient"));
            for(int I=0;I<MotionShots;++I)if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("KestrelMotion-%03d.png"),I))))return End(false,TEXT("missing native motion frame"));
            return End(true,TEXT("viewport F4 and remap, mouse arm, auto deploy, mouse fold, actual lift and native motion frames"));
        }
        if(Stage<4||Now-StepAt<.25)SampleMotion(Now);
        return true;
    }
};
}
void StartKestrelPackageProbe(AHorizonController* PC,AWayfinderHUD* HUD)
{
    const TCHAR* Args=FCommandLine::Get();FString Mode;const bool LowJump=FParse::Value(Args,TEXT("GenesisKestrelProbe="),Mode)&&Mode==TEXT("LowJump");if(!LowJump&&!FParse::Param(Args,TEXT("GenesisKestrelProbe")))return;
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT")),Signal=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_SMOKE_SIGNAL"));FString UserDir;
    if(!PC||!HUD||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("GenesisPackageSmoke"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||
       !FParse::Value(Args,TEXT("UserDir="),UserDir)||!FPaths::GetCleanFilename(UserDir).StartsWith(TEXT("WayfinderTest-Kestrel-"))||Root.IsEmpty()||FPaths::IsRelative(Root)||FPaths::IsRelative(UserDir)||
       !FPaths::IsSamePath(FPaths::GetPath(UserDir),Root/TEXT("Tests"))||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),UserDir)||
       !Signal.EndsWith(TEXT(".yield"))||!FPaths::IsSamePath(FPaths::GetPath(Signal),Root/TEXT("Evidence"))){UE_LOG(LogTemp,Error,TEXT("KESTREL_NATIVE_PROBE refused unsafe profile"));return;}
    auto Probe=MakeShared<FPracticeFlightProbe>();Probe->PC=PC;Probe->HUD=HUD;Probe->Dir=UserDir;Probe->Root=Root;Probe->Signal=Signal;Probe->LowJump=LowJump;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Probe](float Dt){return Probe->Tick(Dt);}),.05f);
}
#endif
