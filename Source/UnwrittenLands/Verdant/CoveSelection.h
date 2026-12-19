#pragma once
#include "Journey.h"
#include "CoreMinimal.h"

namespace Verdant::CoveSelection
{
inline const TCHAR* Name(int32 Seed)
{
    if (uint32(Seed)==Birch.Seed) return TEXT("Birch Strand");
    if (uint32(Seed)==Bluff.Seed) return TEXT("Amber Bluff");
    if (uint32(Seed)==Shelf.Seed) return TEXT("Glacier Shelf");
    if (uint32(Seed)==Sound.Seed) return TEXT("Tidal Sound");
    if (uint32(Seed)==Gorge.Seed) return TEXT("River Gorge");
    if (uint32(Seed)==Wildwood.Seed) return TEXT("Wildwood");
    if (uint32(Seed)==Corrie.Seed) return TEXT("High Corrie");
    return TEXT("Verdant Cove");
}
}
