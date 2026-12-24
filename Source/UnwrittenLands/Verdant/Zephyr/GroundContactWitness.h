#pragma once
#include "CoreMinimal.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "Misc/App.h"
#include "Engine/World.h"
namespace Verdant::Zephyr::Witness
{
inline bool Enabled(const UWorld* World)
{
#if UE_BUILD_DEVELOPMENT
    static const bool Private=[]()
    {
        const TCHAR* Cmd=FCommandLine::Get();
        if (!FApp::IsUnattended() || !FParse::Param(Cmd,TEXT("GroundContactWitness")) ||
            !FParse::Param(Cmd,TEXT("WaymarkTest")) || !FParse::Param(Cmd,TEXT("SaveToUserDir")) ||
            !FParse::Param(Cmd,TEXT("RenderOffscreen"))) return false;
        const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
        FString Dir;
        return !Root.IsEmpty() && FParse::Value(Cmd,TEXT("UserDir="),Dir) &&
            FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests")) &&
            FPaths::GetCleanFilename(Dir).StartsWith(TEXT("BookRoute-LanternGroundContact-")) &&
            FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir);
    }();
    return Private && World && World->WorldType==EWorldType::Game && World->GetNetMode()==NM_Standalone;
#else
    (void)World; return false;
#endif
}
}
