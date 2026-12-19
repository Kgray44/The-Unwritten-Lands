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

// Display only. The owning island checks the signed world and stock grants.
// An isolated control can request individual layers against the prior forest.
inline bool DisplayLayer(const TCHAR* Switch)
{
#if UE_BUILD_DEVELOPMENT
    const TCHAR* Cmd=FCommandLine::Get();
    static const bool Compare=FApp::IsUnattended() && FParse::Param(Cmd,TEXT("WaymarkTest")) &&
        FParse::Param(Cmd,TEXT("RenderOffscreen")) && FParse::Param(Cmd,TEXT("SaveToUserDir")) &&
        FParse::Param(Cmd,TEXT("WildwoodCompare"));
    if (Compare) return FParse::Param(Cmd,Switch);
#endif
    return true;
}
}
