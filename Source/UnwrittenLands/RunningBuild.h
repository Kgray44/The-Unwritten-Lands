#pragma once

// The packaging worker generates this file only in its isolated snapshot.
// The value travels with the executable, even if a newer build is published.
#if __has_include("../../Intermediate/GenesisBuild.h")
#include "../../Intermediate/GenesisBuild.h"
#else
namespace Genesis::RunningBuild
{
#if WITH_EDITOR
    inline constexpr auto Title = TEXT("Editor preview");
#else
    inline constexpr auto Title = TEXT("Local build");
#endif
    inline constexpr auto Revision = TEXT("Unnumbered");
}
#endif
