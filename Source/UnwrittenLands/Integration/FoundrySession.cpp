#include "FoundrySession.h"
#if UE_BUILD_DEVELOPMENT && WITH_EDITOR
#include "../Horizon.h"
#include "../UI/WayfinderHUD.h"
#include "../Artisan/ArtisanBasketPreview.h"
#include "../Quartermaster/QuartermasterPracticeBank.h"
#include "Containers/Ticker.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

bool RunMaterialPracticePackageProbe();
void StartQuartermasterPackageProbe(AHorizonController*, AWayfinderHUD*);
void StartArtisanBasketPackageProbe(AHorizonController*, AWayfinderHUD*);

namespace FoundrySession
{
    static TArray<FString> Cases;
    static FString Phase;
    static int32 Index = 0;
    static bool Active = false, Failed = false;
    static double Started = 0;
    static TWeakObjectPtr<AHorizonController> Controller;
    static TWeakObjectPtr<AWayfinderHUD> Screen;
    static TWeakObjectPtr<UWorld> Previous;

    bool Running(const TCHAR* Name) { return Active && Cases[Index] == Name; }
    bool Reading() { return Phase == TEXT("Read"); }

    static void Abort()
    {
        UE_LOG(LogTemp, Error, TEXT("FOUNDRY_ABORT invalid session or world reset"));
        FPlatformMisc::RequestExitWithStatus(false, 2);
    }

    void Finish(const TCHAR* Name, bool Passed, const TCHAR* Detail)
    {
        if (!Running(Name) || !Controller.IsValid() || !Screen.IsValid()) { Abort(); return; }
        Active = false;
        Failed |= !Passed;
        UE_LOG(LogTemp, Display, TEXT("FOUNDRY_RESULT pid=%u index=%d case=%s phase=%s outcome=%s seconds=%.6f detail=%s"),
               FPlatformProcess::GetCurrentProcessId(), Index, Name, *Phase, Passed ? TEXT("pass") : TEXT("fail"),
               FPlatformTime::Seconds()-Started, Detail);
        Screen->CloseFieldMenu();
        Controller->FlushPressedKeys();
        Controller->SetInputMode(FInputModeGameOnly());
        if (Controller->GetPawn()) Controller->SetViewTarget(Controller->GetPawn());
        FScreenshotRequest::Reset();
        Previous = Controller->GetWorld();
        if (++Index == Cases.Num())
        {
            UE_LOG(LogTemp, Display, TEXT("FOUNDRY_END pid=%u count=%d"), FPlatformProcess::GetCurrentProcessId(), Index);
            FPlatformMisc::RequestExitWithStatus(false, Failed ? 1 : 0);
            return;
        }
        // Non-seamless travel tears down HUD delegates, timers, controller and transient actors.
        UGameplayStatics::OpenLevel(Previous.Get(), FName(TEXT("/Game/UnwrittenLands/Worlds/Maps/L_Windward")), true);
    }

    bool Begin(AHorizonController* PC, AWayfinderHUD* HUD)
    {
        const TCHAR* Args = FCommandLine::Get();
        FString List, Dir;
        if (!FParse::Value(Args, TEXT("FoundryCases="), List, false)) return false;
        const FString Root = FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
        const FString Signal = FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD"));
        if (Cases.IsEmpty()) List.ParseIntoArray(Cases, TEXT("+"), true);
        if (!PC || !HUD || Active || !Cases.IsValidIndex(Index) || Cases.Num()>4 ||
            !FApp::IsUnattended() || PC->GetNetMode()!=NM_Standalone || PC->GetWorld()->WorldType!=EWorldType::Game ||
            Root.IsEmpty() || FPaths::IsRelative(Root) || !Signal.EndsWith(TEXT(".yield")) ||
            !FPaths::IsSamePath(FPaths::GetPath(Signal), Root/TEXT("Evidence")) ||
            !FParse::Param(Args,TEXT("WaymarkTest")) || !FParse::Param(Args,TEXT("RenderOffscreen")) ||
            !FParse::Param(Args,TEXT("GenesisPackageSmoke")) || !FParse::Param(Args,TEXT("SaveToUserDir")) ||
            !FParse::Value(Args,TEXT("UserDir="),Dir) || FPaths::IsRelative(Dir) ||
            !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Foundry-")) ||
            !FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests")) ||
            !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir) ||
            !FParse::Value(Args,TEXT("FoundryPhase="),Phase) || (!Reading() && Phase!=TEXT("Write")) ||
            (Index && (Previous.IsValid() || Screen.IsValid() || Controller.IsValid())))
        {
            Abort();
            return true;
        }
        Controller = PC;
        Screen = HUD;
        Active = true;
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            if (!Controller.IsValid() || !Screen.IsValid()) { Abort(); return false; }
            UWorld* World = Controller->GetWorld();
            if (TActorIterator<AQuartermasterPracticeBank>(World) || TActorIterator<AArtisanBasketPreview>(World)
                || FScreenshotRequest::IsScreenshotRequested()) { Abort(); return false; }
            Started = FPlatformTime::Seconds();
            UE_LOG(LogTemp, Display, TEXT("FOUNDRY_BEGIN pid=%u index=%d case=%s world=%u clean=1"),
                   FPlatformProcess::GetCurrentProcessId(), Index, *Cases[Index], World->GetUniqueID());
            if (Running(TEXT("Material"))) RunMaterialPracticePackageProbe();
            else if (Running(TEXT("Quartermaster"))) StartQuartermasterPackageProbe(Controller.Get(), Screen.Get());
            else if (Running(TEXT("Artisan"))) StartArtisanBasketPackageProbe(Controller.Get(), Screen.Get());
            else if (Running(TEXT("Fault"))) Finish(TEXT("Fault"), false, TEXT("injected recoverable failure"));
            else Abort();
            return false;
        }), .1f);
        return true;
    }
}
#elif UE_BUILD_DEVELOPMENT
namespace FoundrySession
{
    bool Begin(AHorizonController*, AWayfinderHUD*) { return false; }
    bool Running(const TCHAR*) { return false; }
    bool Reading() { return false; }
    void Finish(const TCHAR*, bool, const TCHAR*) {}
}
#endif
