#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

#if WITH_EDITOR
#include "Containers/Ticker.h"
#include "HAL/FileManager.h"

// A review may already be running when the owner launches Play. Only a
// leased, isolated offscreen game can volunteer to exit. Never exit an
// authoring editor, cook, packaged game or an interactive play session.
class FUnwrittenReviewModule final : public FDefaultGameModuleImpl
{
    FTSTicker::FDelegateHandle PlayerCheck;
public:
    void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
        const TCHAR* Args=FCommandLine::Get();
        if (IsRunningCommandlet() || !FParse::Param(Args,TEXT("game")) ||
            !FParse::Param(Args,TEXT("unattended")) || !FParse::Param(Args,TEXT("RenderOffscreen")) ||
            !FParse::Param(Args,TEXT("WaymarkTest"))) return;
        const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
        if (Root.IsEmpty()) return;
        PlayerCheck=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Root](float)
        {
            TArray<FString> Markers;
            IFileManager::Get().FindFiles(Markers,*(Root / TEXT("lease-*")),true,false);
            if (Markers.IsEmpty()) return true;
            UE_LOG(LogTemp,Display,TEXT("GENESIS_REVIEW YIELD player launch"));
            FPlatformMisc::RequestExit(false);
            return false;
        }),.25f);
    }
    void ShutdownModule() override
    {
        FTSTicker::RemoveTicker(PlayerCheck);
        FDefaultGameModuleImpl::ShutdownModule();
    }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FUnwrittenReviewModule, UnwrittenLands, "UnwrittenLands");
#else
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, UnwrittenLands, "UnwrittenLands");
#endif
