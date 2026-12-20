#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace Radiance
{
// Called only from the private review's main family, on the game thread.
// Values are requests. The paired RAD_VIEW and RAD_BUFFER establish raster size.
inline void ReviewScale(const UWorld* World, uint64 Frame)
{
    static const bool Enabled=[]()
    {
        const TCHAR* Args=FCommandLine::Get();
        FString Folder;
        return FParse::Param(Args,TEXT("RadianceScale")) && FParse::Param(Args,TEXT("SaveToUserDir")) &&
            FParse::Value(Args,TEXT("-UserDir="),Folder) && !Folder.IsEmpty() && !FPaths::IsRelative(Folder) &&
            FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Folder);
    }();
    if (!Enabled || !Frame || !World || World->WorldType!=EWorldType::Game || World->GetNetMode()!=NM_Standalone)
        return;
    const auto Find=[](const TCHAR* Name){ return IConsoleManager::Get().FindConsoleVariable(Name); };
    static const auto* Group=Find(TEXT("sg.ResolutionQuality"));
    static const auto* Screen=Find(TEXT("r.ScreenPercentage"));
    static const auto* Mode=Find(TEXT("r.ScreenPercentage.Default.Desktop.Mode"));
    static const auto* Default=Find(TEXT("r.ScreenPercentage.Default"));
    static const auto* Multiplier=Find(TEXT("r.ScreenPercentage.Auto.PixelCountMultiplier"));
    static const auto* Low=Find(TEXT("r.ScreenPercentage.MinResolution"));
    static const auto* High=Find(TEXT("r.ScreenPercentage.MaxResolution"));
    static const auto* Thin=Find(TEXT("r.TSR.ThinGeometryDetection"));
    static const auto* Foliage=Find(TEXT("r.Nanite.Foliage"));
    static const auto* Range=Find(TEXT("r.TSR.ThinGeometryDetection.Coverage.ShadingRange"));
    static const auto* Flicker=Find(TEXT("r.TSR.ShadingRejection.Flickering"));
    static const auto* Keep=Find(TEXT("r.TSR.ThinGeometryDetection.Coverage.MinKeepLineContrast"));
    const auto Value=[](const IConsoleVariable* V){ return V ? V->GetFloat() : -9999.f; };
    const auto Priority=[](const IConsoleVariable* V)
    {
        return V ? int32((uint32(V->GetFlags()) & uint32(ECVF_SetByMask)) >> 24) : -1;
    };
    UE_LOG(LogTemp,Display,TEXT("RAD_SCALE f=%llu group=%.9g groupBy=%d screen=%.9g screenBy=%d mode=%.0f base=%.9g multiplier=%.9g low=%.9g high=%.9g thin=%.0f foliage=%.0f range=%.0f flicker=%.0f keep=%.9g"),
        Frame,Value(Group),Priority(Group),Value(Screen),Priority(Screen),Value(Mode),Value(Default),
        Value(Multiplier),Value(Low),Value(High),Value(Thin),Value(Foliage),Value(Range),Value(Flicker),Value(Keep));
}
}
#endif
