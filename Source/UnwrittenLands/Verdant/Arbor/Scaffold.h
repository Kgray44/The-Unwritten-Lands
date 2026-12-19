#pragma once
#include "Bankwood.h"

namespace Verdant::Arbor::Hillside
{
// Optional A34 for 203 slope grants only. Retain the original entire
// support profile, MI, thresholds and conservative Bankwood height bands.
// Never infer a successful asset swap from triangle counts alone.
inline constexpr auto ScaffoldReach=[] {
    auto Result=*BankFor(203);
    Result.Mesh="SM_Scaffold_Reach";
    return Result;
}();
}
