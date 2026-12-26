#include "QuartermasterPracticeBank.h"
#include "../Integration/FoundrySession.h"
#if UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "../UI/WayfinderHUD.h"
#include "Containers/Ticker.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UnrealClient.h"
namespace {
struct FBankPackageProbe
{
    TWeakObjectPtr<AHorizonController> PC;TWeakObjectPtr<AWayfinderHUD> HUD;TWeakObjectPtr<AQuartermasterPracticeBank> Bank;
    FString Root,Signal;double Start=FPlatformTime::Seconds(),StepAt=0;int Stage=0,Try=0;bool Resume=false,OlderVerified=false;
    const int64 ReceiptTick=FDateTime(2026,12,22,12,0,0).GetTicks();
    bool End(bool Pass,const TCHAR* Reason){if(Bank.IsValid())Bank->Destroy();UE_LOG(LogTemp,Display,TEXT("QUARTERMASTER_NATIVE_PROBE %s %s"),Pass?TEXT("PASS"):TEXT("FAIL"),Reason);
        if (FoundrySession::Running(TEXT("Quartermaster"))) FoundrySession::Finish(TEXT("Quartermaster"),Pass,Reason);
        else FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
        return false;}
    bool Tick(float){
        TArray<FString> Leases;IFileManager::Get().FindFiles(Leases,*(Root/TEXT("lease-*")),true,false);
        if(!Leases.IsEmpty()||IFileManager::Get().FileExists(*Signal)){UE_LOG(LogTemp,Display,TEXT("GENESIS_SMOKE YIELD player launch"));FPlatformMisc::RequestExitWithStatus(false,75);return false;}
        const double Now=FPlatformTime::Seconds();if(Now-Start>75.)return End(false,TEXT("timeout"));
        if(!PC.IsValid()||!HUD.IsValid())return End(false,TEXT("controller missing"));auto* C=PC->GetCharacter();if(!C||!C->GetCharacterMovement())return true;
        if(!Bank.IsValid()){
            AIsland* Island=nullptr;for(TActorIterator<AIsland> It(C->GetWorld());It;++It)if(It->Ready){Island=*It;break;}if(!Island||Now-Start<2||!C->GetCharacterMovement()->IsMovingOnGround())return true;
            HUD->CloseFieldMenu();if(Try>=8)return End(false,TEXT("no clear level dry placement"));
            C->SetActorRotation(FRotator(0,Try++*45.,0));
            if(Resume){
                uint64 InvalidRevision=999;
                if(AQuartermasterPracticeBank::PreviewPracticeReceipt(TEXT("../missing.delivery"),InvalidRevision)||InvalidRevision!=999)return End(false,TEXT("invalid receipt preview"));
                if(!HUD->ProbeResumeDeliveryReceipt(!OlderVerified))return true;
                Bank=AQuartermasterPracticeBank::Find(*C);
                if(!Bank.IsValid())return End(false,TEXT("selected receipt not restored"));
                if(!OlderVerified){
                    if(Bank->ProbeRevision()!=3||Bank->ProbeComplete()||!Bank->ProbeReceiptOrder(ReceiptTick,{3,5,5}))return End(false,TEXT("older selected custody differs"));
                    OlderVerified=true;Bank->Destroy();Bank.Reset();
                    UE_LOG(LogTemp,Display,TEXT("QUARTERMASTER_RECEIPT_SELECTION PASS Developer journal restored revision3, preserved all three immutable receipts"));
                    return true;
                }
            }else Bank=AQuartermasterPracticeBank::Create(*C,*Island,false);
            if(Bank.IsValid()){Stage=0;StepAt=Now;UE_LOG(LogTemp,Display,TEXT("QUARTERMASTER_NATIVE_PROBE fixture placed"));}return true;
        }
        using Quartermaster::DeliveryTarget;
        if(Resume){
            if(Stage==0){
                if(!Bank->ProbeComplete()||Bank->ProbeRevision()!=5)return End(false,TEXT("restarted custody differs"));
                Stage=1;StepAt=Now;UE_LOG(LogTemp,Display,TEXT("QUARTERMASTER_NATIVE_PROBE exact custody restored"));
            }
            if(Now-StepAt>6.)return End(false,TEXT("resumed focus blocked"));
            FVector Eyes;FRotator Aim;PC->GetPlayerViewPoint(Eyes,Aim);PC->SetControlRotation((Bank->ProbePoint(DeliveryTarget::Rail)-Eyes).Rotation());
            if(Now-StepAt>.35&&Bank->ProbeFocus()==DeliveryTarget::Rail&&Bank->ProbeGuideVisible()&&Bank->Interact(*C)){
                if(Bank->ProbeRevision()!=6||!Bank->ProbeResumedCoil())return End(false,TEXT("new command failed after restart"));
                return End(true,TEXT("restarted exact receipt; physical coil reclaimed with next command, completed fixture retained"));
            }
            return true;
        }
        constexpr DeliveryTarget Steps[]={DeliveryTarget::Crate,DeliveryTarget::Cradle,DeliveryTarget::WallBay,DeliveryTarget::Rail,DeliveryTarget::Drawer};
        if(Stage==int32(UE_ARRAY_COUNT(Steps))){
            if(!Bank->ProbeComplete()||Bank->ProbeRevision()!=5)return End(false,TEXT("custody mismatch"));
            if(Now-StepAt<.5)return true;
            if(!Bank->ProbeSavePracticeAt(ReceiptTick)||!Bank->ProbeSavePracticeAt(ReceiptTick-1000)||
               !Bank->ProbeReceiptOrder(ReceiptTick,{3,5,5}))return End(false,TEXT("same-tick or rollback receipt order failed"));
            UE_LOG(LogTemp,Display,TEXT("QUARTERMASTER_RECEIPT_ORDER PASS three immutable real receipts with revisions 3,5,5 ordered even at equal and backward UTC"));
            return End(true,TEXT("five focused physical actions; crate bench, rail, coil and drawer custody; immutable receipt saved"));
        }
        if(Stage>int32(UE_ARRAY_COUNT(Steps))||Now-StepAt>6.){
            UE_LOG(LogTemp,Error,TEXT("QUARTERMASTER_NATIVE_PROBE target=%d focus=%d stage=%d"),int32(Steps[FMath::Min(Stage,4)]),int32(Bank->ProbeFocus()),Stage);return End(false,TEXT("focus or placement blocked"));
        }
        FVector Eyes;FRotator Aim;PC->GetPlayerViewPoint(Eyes,Aim);const FVector P=Bank->ProbePoint(Steps[Stage]);PC->SetControlRotation((P-Eyes).Rotation());
        if(Stage==0&&Now-StepAt>.35&&Bank->ProbeFocus()==Steps[Stage]&&Bank->ProbeGuideVisible()){
            const FString GuideShot=FPaths::ProjectSavedDir()/TEXT("QuartermasterNativeGuide.png");
            if(!IFileManager::Get().FileExists(*GuideShot)){
                if(!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(GuideShot,false,false,false);
                return true;
            }
        }
        if(Now-StepAt>.35&&Bank->ProbeFocus()==Steps[Stage]&&Bank->ProbeGuideVisible()&&Bank->Interact(*C)&&Bank->ProbeRevision()==uint64(Stage+1)){
            ++Stage;StepAt=Now;if(Stage==3&&!Bank->ProbeSavePracticeAt(ReceiptTick))return End(false,TEXT("earlier immutable receipt not saved"));UE_LOG(LogTemp,Display,TEXT("QUARTERMASTER_NATIVE_PROBE step=%d"),Stage);
            if(Stage==int32(UE_ARRAY_COUNT(Steps))){const FString Shot=FPaths::ProjectSavedDir()/TEXT("QuartermasterNativeBank.png");if(!IFileManager::Get().FileExists(*Shot)&&!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Shot,false,false,false);}
        }
        return true;
    }
};
}
void StartQuartermasterPackageProbe(AHorizonController* PC,AWayfinderHUD* HUD)
{
    const TCHAR* Args=FCommandLine::Get();FString Mode;const bool Resume=FoundrySession::Running(TEXT("Quartermaster")) ? FoundrySession::Reading() : FParse::Value(Args,TEXT("GenesisQuartermasterProbe="),Mode)&&Mode==TEXT("Resume");if(!FoundrySession::Running(TEXT("Quartermaster"))&&!Resume&&!FParse::Param(Args,TEXT("GenesisQuartermasterProbe")))return;
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT")),Signal=FPlatformMisc::GetEnvironmentVariable(FoundrySession::Running(TEXT("Quartermaster")) ? TEXT("UNWRITTEN_REVIEW_YIELD") : TEXT("UNWRITTEN_SMOKE_SIGNAL"));FString UserDir;
    if(!PC||!HUD||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("GenesisPackageSmoke"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||
       !FParse::Value(Args,TEXT("UserDir="),UserDir)||(!FoundrySession::Running(TEXT("Quartermaster"))&&!FPaths::GetCleanFilename(UserDir).StartsWith(TEXT("WayfinderTest-Quartermaster-")))||Root.IsEmpty()||FPaths::IsRelative(Root)||FPaths::IsRelative(UserDir)||
       !FPaths::IsSamePath(FPaths::GetPath(UserDir),Root/TEXT("Tests"))||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),UserDir)||
       !Signal.EndsWith(TEXT(".yield"))||!FPaths::IsSamePath(FPaths::GetPath(Signal),Root/TEXT("Evidence"))){UE_LOG(LogTemp,Error,TEXT("QUARTERMASTER_NATIVE_PROBE refused unsafe profile"));return;}
    auto Probe=MakeShared<FBankPackageProbe>();Probe->PC=PC;Probe->HUD=HUD;Probe->Root=Root;Probe->Signal=Signal;Probe->Resume=Resume;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Probe](float Dt){return Probe->Tick(Dt);}),.05f);
}
#endif
