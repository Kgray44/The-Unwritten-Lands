#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace Radiance
{
// Call once at survey Pool creation. No new component, MID, per-frame work or capture.
inline UMaterialInterface* FallSurface(UWorld& World, UMaterialInterface* Stock, bool HasSite)
{
    const TCHAR* Args = FCommandLine::Get();
    if (!HasSite || !FParse::Param(Args, TEXT("RadianceFallNormal"))) return Stock;
    FString Directory;
    if (!IsInGameThread() || World.WorldType != EWorldType::Game || World.GetNetMode() != NM_Standalone ||
        IsRunningCommandlet() || !FApp::IsUnattended() || !FParse::Param(Args, TEXT("game")) ||
        !FParse::Param(Args, TEXT("unattended")) || !FParse::Param(Args, TEXT("RenderOffscreen")) ||
        !FParse::Param(Args, TEXT("WaymarkTest")) || !FParse::Param(Args, TEXT("BookRoute")) ||
        !FParse::Param(Args, TEXT("SaveToUserDir")) || !FParse::Value(Args, TEXT("-UserDir="), Directory) ||
        Directory.IsEmpty() || FPaths::IsRelative(Directory) ||
        !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()), Directory) ||
        FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT")).IsEmpty()) return Stock;

    const auto Matches = [](UMaterialInstanceConstant* MI, const TCHAR* Object, const TCHAR* Parent, bool Tangent)
    {
        if (!IsValid(MI) || !MI->GetPathName().Equals(Object, ESearchCase::CaseSensitive)) return false;
        const UMaterial* M = Cast<UMaterial>(MI->Parent.Get());
        return IsValid(M) && M->GetPathName().Equals(Parent, ESearchCase::CaseSensitive) &&
            M->MaterialDomain == MD_Surface && M->GetShadingModels().HasShadingModel(MSM_SingleLayerWater) &&
            bool(M->bTangentSpaceNormal) == Tangent;
    };
    const bool Original = IsValid(Stock) && Matches(Cast<UMaterialInstanceConstant>(Stock),
        TEXT("/Game/UnwrittenLands/Environment/MI_RiverSurf.MI_RiverSurf"),
        TEXT("/Game/UnwrittenLands/Environment/M_RiverSurf.M_RiverSurf"), false);
    constexpr auto Path = TEXT("/Game/UnwrittenLands/Radiance/MI_FallSurface.MI_FallSurface");
    UMaterialInstanceConstant* Trial = nullptr;
    if (Original && FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Radiance/MI_FallSurface")))
        Trial = LoadObject<UMaterialInstanceConstant>(nullptr, Path, nullptr, LOAD_NoRedirects | LOAD_NoWarn);
    const bool Use = Matches(Trial, Path, TEXT("/Game/UnwrittenLands/Radiance/M_FallSurface.M_FallSurface"), true);
    UE_LOG(LogTemp, Display, TEXT("RAD_FALL_SURFACE original=%d admitted=%d"), int(Original), int(Use));
    return Use ? Trial : Stock;
}
}
#endif
