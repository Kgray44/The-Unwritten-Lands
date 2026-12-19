#pragma once
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Verdant::Wildwood
{
inline bool ReviewLayer(const TCHAR* Switch)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Cmd=FCommandLine::Get();
    return FApp::IsUnattended() && FParse::Param(Cmd,TEXT("WaymarkTest")) &&
        FParse::Param(Cmd,TEXT("RenderOffscreen")) && FParse::Param(Cmd,TEXT("SaveToUserDir")) &&
        FParse::Param(Cmd,Switch) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty();
#else
    return false;
#endif
}

// An ordinary comparison walk can isolate the previous ground without
// also disabling unrelated trees and floor layers.
inline bool PreviousGround()
{
    return ReviewLayer(TEXT("WildwoodSwale"));
}

// Display only. The owning island checks the signed world and stock grants.
// An isolated control can request individual layers against the prior forest.
inline bool Comparison()
{
#if UE_BUILD_DEVELOPMENT
    const TCHAR* Cmd=FCommandLine::Get();
    static const bool Compare=FApp::IsUnattended() && FParse::Param(Cmd,TEXT("WaymarkTest")) &&
        FParse::Param(Cmd,TEXT("RenderOffscreen")) && FParse::Param(Cmd,TEXT("SaveToUserDir")) &&
        FParse::Param(Cmd,TEXT("WildwoodCompare"));
    return Compare;
#else
    return false;
#endif
}

// A study owns its own juvenile switch. Preserve the earlier comparison
// profiles without adding any new plants to their baselines.
inline bool YoungForest()
{
    static const bool Enabled=!Comparison() && !PreviousGround() &&
        !ReviewLayer(TEXT("WildwoodStudy")) && !ReviewLayer(TEXT("WildwoodNoJuvenile"));
    return Enabled;
}

inline bool NewStand()
{
    static const bool Enabled=YoungForest() && !ReviewLayer(TEXT("WoodlandLegacy"));
    return Enabled;
}

inline constexpr const TCHAR* RunPackage=TEXT("/Game/UnwrittenLands/Verdant/Water/M_WhiteRun");
inline constexpr const TCHAR* RunObject=TEXT("/Game/UnwrittenLands/Verdant/Water/M_WhiteRun.M_WhiteRun");

inline bool RunningWater()
{
    static const bool Enabled=YoungForest() && !ReviewLayer(TEXT("WoodlandOutlet")) &&
        !ReviewLayer(TEXT("WildwoodWater"));
    return Enabled;
}

inline bool WoodyBanks()
{
    // Flexible bank trees are a final display pass on the existing v2
    // forest. Keep earlier rights studies and the original margin as controls.
    return NewStand() && !ReviewLayer(TEXT("WildwoodStudy")) && !ReviewLayer(TEXT("WoodlandEarly")) &&
        !ReviewLayer(TEXT("WoodlandFirst")) && !ReviewLayer(TEXT("WoodlandBare")) &&
        !ReviewLayer(TEXT("WoodlandRefuges")) && !ReviewLayer(TEXT("WoodlandRiparianControl"));
}

inline bool WideCanopy()
{
    return !ReviewLayer(TEXT("WoodlandNarrow"));
}

// These nonphysical saplings take only remaining space on mixed forests.
// The earlier reserved version is a separate standalone editor experiment.
inline bool ShowMidstory()
{
    return NewStand() && WideCanopy() && !ReviewLayer(TEXT("WoodlandNoMidstory"));
}

inline bool LayeredTrees()
{
    return !ReviewLayer(TEXT("WoodlandMidstory")) || ReviewLayer(TEXT("WoodlandLayered"));
}

inline bool UprightMaple()
{
    return NewStand() && WideCanopy() && !ReviewLayer(TEXT("WoodlandMapleControl"));
}

inline bool FullShoots()
{
    return NewStand() && WideCanopy() && !ReviewLayer(TEXT("WoodlandShootControl"));
}

// The complete four-species trial remains available for paired editor walks.
// Only the two deciduous models are selected on normal mixed-forest visits.
inline bool BroadleafShoot(unsigned Code)
{
    if (ReviewLayer(TEXT("WoodlandBrushwood"))) return true;
    return (Code==314 || Code==315) && !ReviewLayer(TEXT("WoodlandYouthControl"));
}

inline bool DisplayLayer(const TCHAR* Switch)
{
    return !Comparison() || FParse::Param(FCommandLine::Get(),Switch);
}
}
