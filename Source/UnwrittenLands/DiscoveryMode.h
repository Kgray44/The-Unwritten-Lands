#pragma once

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Unwritten::Discovery
{
// One launch decision for subsystem creation, input, camera override and grip.
// Keep isolated PIE fixtures opt-in. The packaged Development game is the
// normal player route, including the authority in a cooperative session.
struct Mode
{
    bool Gaze, Field;
};

constexpr Mode Resolve(bool normal, bool editor, bool stock, bool isolated,
                       bool gaze, bool field)
{
    if (stock || isolated) return {false,false};
    if (normal && !gaze && !field) return {true,true};
    return {gaze,field && (editor || gaze)};
}

inline Mode Current()
{
    static const Mode Launch=[]{
        const TCHAR* Args=FCommandLine::Get();
        return Resolve(!WITH_EDITOR && UE_BUILD_DEVELOPMENT, WITH_EDITOR!=0,
            FParse::Param(Args,TEXT("StockCamera")),
            FParse::Param(Args,TEXT("FiveFaces")) || FParse::Param(Args,TEXT("Embodiment")),
            FParse::Param(Args,TEXT("FreeGaze")),FParse::Param(Args,TEXT("FieldCamera")));
    }();
    return Launch;
}
}
