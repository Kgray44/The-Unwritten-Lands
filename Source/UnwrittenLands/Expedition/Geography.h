#pragma once

#include "CoreMinimal.h"

namespace Expedition
{
// Assigned families never change value. StableKey is a generator-owned
// feature key within that family, never a display name or realization index.
enum class EFeature : uint8 { Channel=1, Outlet=2, Cove=3, Ridge=4, Grove=5, Cascade=6, Pool=7, Stack=8 };

inline FGuid GeographyId(const FGuid World,EFeature Family,uint64 StableKey)
{
    if (!World.IsValid() || uint8(Family)<1 || uint8(Family)>uint8(EFeature::Stack)) return {};
    const FString Key=FString::Printf(TEXT("Expedition/v1/%s/%u/%016llx"),
        *World.ToString(EGuidFormats::Digits),uint32(Family),static_cast<unsigned long long>(StableKey));
    return FGuid::NewDeterministicGuid(Key);
}
}
