#include "ArtisanBasketPreview.h"
#if UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "../Integration/MaterialPractice.h"
#include "../Quartermaster/QuartermasterPracticeBank.h"
#include "../UI/WayfinderHUD.h"
#include "Containers/Ticker.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
namespace {
struct FBasketProbe
{
    TWeakObjectPtr<AHorizonController> PC;TWeakObjectPtr<AWayfinderHUD> HUD;TWeakObjectPtr<AArtisanBasketPreview> Preview;TWeakObjectPtr<ACameraActor> Camera;
    FString Root,Signal;double Start=FPlatformTime::Seconds(),StepAt=0;int Stage=0,Try=0;bool BrowserDone=false,Resume=false,GameplayDone=false;
    bool End(bool Pass,const TCHAR* Why){if(Camera.IsValid())Camera->Destroy();if(Preview.IsValid())Preview->Destroy();UE_LOG(LogTemp,Display,TEXT("ARTISAN_BASKET_NATIVE_PROBE %s %s"),Pass?TEXT("PASS"):TEXT("FAIL"),Why);FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);return false;}
    bool Tick(float){
        TArray<FString> Leases;IFileManager::Get().FindFiles(Leases,*(Root/TEXT("lease-*")),true,false);
        if(!Leases.IsEmpty()||IFileManager::Get().FileExists(*Signal)){UE_LOG(LogTemp,Display,TEXT("GENESIS_SMOKE YIELD player launch"));FPlatformMisc::RequestExitWithStatus(false,75);return false;}
        const double Now=FPlatformTime::Seconds();if(Now-Start>75.)return End(false,TEXT("timeout"));if(!PC.IsValid()||!HUD.IsValid())return End(false,TEXT("controller unavailable"));
        auto* C=PC->GetCharacter();if(!C||!C->GetCharacterMovement())return true;
        if(Stage==20&&Now-StepAt>.3){
            const FString Shot=FPaths::ProjectSavedDir()/TEXT("GameplayInventory.png");
            if(!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Shot,true,false,false);
            Stage=21;StepAt=Now;return true;
        }
        if(Stage==21&&Now-StepAt>.4){
            if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("GameplayInventory.png")))||!HUD->ProbeOpenGameplayCraftingPage())return End(false,TEXT("gameplay inventory capture or no-bench gate missing"));
            Stage=25;StepAt=Now;return true;
        }
        if(Stage==25&&Now-StepAt>.16){
            if(!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("GameplayCraftingUnroll.png"),true,false,false);
            Stage=27;return true;
        }
        if(Stage==27&&Now-StepAt>1.45){
            if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("GameplayCraftingUnroll.png"))))return End(false,TEXT("opening parchment capture missing"));
            const FString Shot=FPaths::ProjectSavedDir()/TEXT("GameplayCraftingBeforeBench.png");
            if(!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Shot,true,false,false);
            Stage=26;StepAt=Now;return true;
        }
        if(Stage==26&&Now-StepAt>.4){
            if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("GameplayCraftingBeforeBench.png"))))return End(false,TEXT("crafting page capture missing"));
            if(Try>=8)return End(false,TEXT("no clear gameplay workstation"));
            C->SetActorRotation(FRotator(0,Try++*45.,0));if(!HUD->ProbePlaceGameplayStation())return true;
            Stage=22;StepAt=Now;return true;
        }
        if(Stage==22){
            auto* B=AQuartermasterPracticeBank::Find(*C);if(!B)return End(false,TEXT("physical station disappeared"));
            FVector Eye;FRotator Aim;PC->GetPlayerViewPoint(Eye,Aim);PC->SetControlRotation((B->ProbeCraftingPoint()-Eye).Rotation());
            if(Now-StepAt>4.)return End(false,TEXT("physical crafting tray interaction blocked"));
            if(Now-StepAt>.35&&B->Interact(*C)){Stage=23;StepAt=Now;}
            return true;
        }
        if(Stage==23&&Now-StepAt>1.45){
            const FString Shot=FPaths::ProjectSavedDir()/TEXT("GameplayCraftingAtBench.png");
            if(!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Shot,true,false,false);
            Stage=24;StepAt=Now;return true;
        }
        if(Stage==24&&Now-StepAt>.45){
            if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("GameplayCraftingAtBench.png")))||!HUD->ProbeCraftGameplayStation())return End(false,TEXT("exact gameplay craft, capture or physical basket failed"));
            if(!HUD->ProbeResetGameplayStation())return End(false,TEXT("private gameplay fixture reset failed"));
            GameplayDone=true;Try=0;Stage=0;StepAt=Now;
            UE_LOG(LogTemp,Display,TEXT("ARTISAN_GAMEPLAY_PACK_CRAFT PASS real inventory UI selection, no craft without station, place physical bank, E tray opens crafting, exact woven result on bench"));
            return true;
        }
        if(Stage==10&&Now-StepAt>.35){
            const FString Shot=FPaths::ProjectSavedDir()/TEXT("ArtisanNativeStockBrowser.png");
            if(!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Shot,true,false,false);
            Stage=11;StepAt=Now;return true;
        }
        if(Stage==11&&Now-StepAt>.45){
            if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("ArtisanNativeStockBrowser.png"))))return End(false,TEXT("stock browser capture missing"));
            if(!HUD->ProbeSelectAndCraftMaterial())return End(false,TEXT("native stock browser row selection/craft"));
            UE_LOG(LogTemp,Display,TEXT("ARTISAN_NATIVE_STOCK PASS actual menu rows; selected #103/tree #4003 and crafted exact member"));
            UE_LOG(LogTemp,Display,TEXT("ARTISAN_NATIVE_REVERSE PASS consumed twig #103/tree #4003 links back to basket #800 after leaving stock"));
            Stage=12;StepAt=Now;return true;
        }
        if(Stage==12&&Now-StepAt>.35){
            const FString Shot=FPaths::ProjectSavedDir()/(Resume?TEXT("ArtisanNativeResumedHistory.png"):TEXT("ArtisanNativeConsumedHistory.png"));
            if(!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Shot,true,false,false);
            Stage=13;StepAt=Now;return true;
        }
        if(Stage==13&&Now-StepAt>.45){
            if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/(Resume?TEXT("ArtisanNativeResumedHistory.png"):TEXT("ArtisanNativeConsumedHistory.png")))))return End(false,TEXT("consumed history capture missing"));
            if(Try>=8)return End(false,TEXT("no clear preview location"));
            C->SetActorRotation(FRotator(0,Try++*45.,0));
            if(!HUD->ProbeDisplayMaterialBasket())return true;
            BrowserDone=true;Stage=0;return true;
        }
        if(Stage==0){AIsland* Island=nullptr;for(TActorIterator<AIsland> It(C->GetWorld());It;++It)if(It->Ready){Island=*It;break;}
            if(!Island||!C->GetCharacterMovement()->IsMovingOnGround()||Now-Start<2.)return true;
            if(!Resume&&!GameplayDone){if(!HUD->ProbeGameplayInventory())return End(false,TEXT("native gameplay inventory selection or unauthorized craft gate"));Stage=20;StepAt=Now;return true;}
            if(!BrowserDone){
                if(Resume){if(!HUD->ProbeResumeMaterialHistory())return End(false,TEXT("native journal resume and reverse lookup"));Stage=12;}
                else{if(!HUD->ProbeOpenMaterialBrowser())return End(false,TEXT("native stock browser open"));Stage=10;}
                StepAt=Now;return true;
            }
            if(!HUD->ProbeVerifyMaterialBasket())return End(false,TEXT("authoritative material state changed during display"));
            for(TActorIterator<AArtisanBasketPreview> It(C->GetWorld());It;++It)if(IsValid(*It)){if(Preview.IsValid())return End(false,TEXT("duplicated preview"));Preview=*It;}
            if(!Preview.IsValid())return End(false,TEXT("no native preview"));
            auto* Mesh=Preview->FindComponentByClass<UProceduralMeshComponent>();const auto* Section=Mesh?Mesh->GetProcMeshSection(0):nullptr;
            if(Preview->ProbeItem()!=800||Preview->ProbeTwig()!=103||Preview->ProbeSource()!=4003||!Section||Section->ProcVertexBuffer.Num()<100)return End(false,TEXT("wrong actual mesh or provenance"));
            // A private test-profile field photograph, not a player camera change.
            const FVector Target=Preview->GetActorLocation()+FVector(0,0,6);
            const FVector Eye=Target+C->GetActorForwardVector().GetSafeNormal2D()*55.+C->GetActorRightVector().GetSafeNormal2D()*22.+FVector(0,0,26);
            FActorSpawnParameters Params;Params.ObjectFlags|=RF_Transient;
            Camera=C->GetWorld()->SpawnActor<ACameraActor>(Eye,(Target-Eye).Rotation(),Params);
            if(!Camera.IsValid())return End(false,TEXT("field photograph camera"));
            Camera->GetCameraComponent()->SetFieldOfView(35.f);
            PC->SetViewTarget(Camera.Get());

            Stage=1;StepAt=Now;return true;
        }
        if(Stage==1&&Now-StepAt>.35){if(!Camera.IsValid()||PC->GetViewTarget()!=Camera.Get())return End(false,TEXT("closeup camera not adopted"));const FString Shot=FPaths::ProjectSavedDir()/(Resume?TEXT("ArtisanNativeResumedBasket.png"):TEXT("ArtisanNativeBasket.png"));if(!IFileManager::Get().FileExists(*Shot)&&!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Shot,false,false,false);Stage=2;StepAt=Now;return true;}
        if(Stage==2&&Now-StepAt>.45){if(!IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/(Resume?TEXT("ArtisanNativeResumedBasket.png"):TEXT("ArtisanNativeBasket.png")))))return End(false,TEXT("field photograph missing"));return End(true,Resume?TEXT("RESUME exact persisted basket #800 / twig #103 tree #4003, reverse lookup and actual render, stock unchanged"):TEXT("actual selected basket #800 / twig #103 tree #4003, journal saved and same authoritative object rendered"));}return true;
    }
};
}
void StartArtisanBasketPackageProbe(AHorizonController* PC,AWayfinderHUD* HUD)
{
    const TCHAR* Args=FCommandLine::Get();FString Mode;FParse::Value(Args,TEXT("GenesisArtisanBasketProbe="),Mode);const bool Resume=Mode==TEXT("Resume");if(!Resume&&!FParse::Param(Args,TEXT("GenesisArtisanBasketProbe")))return;
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT")),Signal=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_SMOKE_SIGNAL"));FString UserDir;
    if(!PC||!HUD||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("GenesisPackageSmoke"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||
       !FParse::Value(Args,TEXT("UserDir="),UserDir)||!FPaths::GetCleanFilename(UserDir).StartsWith(TEXT("WayfinderTest-Artisan-"))||Root.IsEmpty()||FPaths::IsRelative(Root)||FPaths::IsRelative(UserDir)||
       !FPaths::IsSamePath(FPaths::GetPath(UserDir),Root/TEXT("Tests"))||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),UserDir)||
       !Signal.EndsWith(TEXT(".yield"))||!FPaths::IsSamePath(FPaths::GetPath(Signal),Root/TEXT("Evidence"))){UE_LOG(LogTemp,Error,TEXT("ARTISAN_BASKET_NATIVE_PROBE refused unsafe profile"));return;}
    auto P=MakeShared<FBasketProbe>();P->PC=PC;P->HUD=HUD;P->Root=Root;P->Signal=Signal;P->Resume=Resume;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([P](float Dt){return P->Tick(Dt);}),.05f);
}
#endif
