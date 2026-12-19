#pragma once
#include "Terra/CoveArrival.h"
#include "CoreMinimal.h"

namespace Verdant::CoveSelection
{
using FEntry=Terra::Valley::Arrival::Trial;
inline constexpr auto& Published=Terra::Valley::Arrival::Candidates[0];
static_assert(Published.Seed==1166 && Published.Digest==0x13780f7cu);

// Each released passage has an immutable recipe and digest. Loading a save
// must never depend on which entry the player picked most recently.
inline constexpr auto& Birch=Terra::Valley::Arrival::Candidates[1];
inline constexpr auto& Bluff=Terra::Valley::Arrival::Candidates[2];
static_assert(Birch.Seed==31 && Birch.Digest==0xd18624afu);
static_assert(Bluff.Seed==109 && Bluff.Digest==0x0aeba0a3u);

inline const FEntry* ForSeed(int32 Seed)
{
    if (uint32(Seed)==Published.Seed) return &Published;
    if (uint32(Seed)==Birch.Seed) return &Birch;
    if (uint32(Seed)==Bluff.Seed) return &Bluff;
    return nullptr;
}

inline const TCHAR* Name(int32 Seed)
{
    if (uint32(Seed)==Birch.Seed) return TEXT("Birch Strand");
    if (uint32(Seed)==Bluff.Seed) return TEXT("Amber Bluff");
    return TEXT("Verdant Cove");
}

inline int32 PhysicalTrees(uint32 Digest)
{
    if (Digest==Published.Digest) return 23;
    if (Digest==Birch.Digest) return 41;
    if (Digest==Bluff.Digest) return 24;
    return 0;
}

inline bool Matches(int32 Seed,uint32 Digest)
{
    const auto* Entry=ForSeed(Seed);
    return Entry && Entry->Digest==Digest;
}
}
