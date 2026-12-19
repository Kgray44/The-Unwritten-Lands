#pragma once
#include "Terra/UplandsStudy.h"
#include "Terra/Corries.h"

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

inline constexpr auto& Shelf=Terra::Valley::Uplands::Studies[0].Terrain;
inline constexpr auto& Sound=Terra::Valley::Uplands::Studies[1].Terrain;
inline constexpr auto& Gorge=Terra::Valley::Uplands::Studies[2].Terrain;
inline constexpr auto& Wildwood=Terra::Valley::Uplands::Woodland.Terrain;
// The study reference describes the basin before erosion. Store only
// the final surface identity in the journey, never the reference digest.
inline constexpr FEntry Corrie=[](){
    auto Entry=Terra::Valley::Corries::Reference.Terrain;
    Entry.Digest=Terra::Valley::Corries::Signature;
    return Entry;
}();
static_assert(Corrie.Seed==232 && Corrie.Digest==0x996ef6ceu);
inline constexpr bool ForestSeed(std::uint32_t Seed)
{
    return Seed==Wildwood.Seed || Seed==Corrie.Seed;
}
static_assert(Wildwood.Seed==204 && Wildwood.Digest==0x845b1ddbu);
static_assert(Shelf.Seed==205 && Shelf.Digest==0x1d843395u);
static_assert(Sound.Seed==207 && Sound.Digest==0xbf9257bau);
static_assert(Gorge.Seed==222 && Gorge.Digest==0x88e632a1u);

inline constexpr const FEntry* ForSeed(std::int32_t Seed)
{
    if (static_cast<std::uint32_t>(Seed)==Published.Seed) return &Published;
    if (static_cast<std::uint32_t>(Seed)==Birch.Seed) return &Birch;
    if (static_cast<std::uint32_t>(Seed)==Bluff.Seed) return &Bluff;
    if (static_cast<std::uint32_t>(Seed)==Shelf.Seed) return &Shelf;
    if (static_cast<std::uint32_t>(Seed)==Sound.Seed) return &Sound;
    if (static_cast<std::uint32_t>(Seed)==Gorge.Seed) return &Gorge;
    if (static_cast<std::uint32_t>(Seed)==Wildwood.Seed) return &Wildwood;
    if (static_cast<std::uint32_t>(Seed)==Corrie.Seed) return &Corrie;
    return nullptr;
}

inline constexpr int PhysicalTrees(std::uint32_t Digest)
{
    if (Digest==Published.Digest) return 23;
    if (Digest==Birch.Digest) return 41;
    if (Digest==Bluff.Digest) return 24;
    if (Digest==Shelf.Digest) return 48;
    if (Digest==Sound.Digest) return 31;
    if (Digest==Gorge.Digest) return 62;
    return 0;
}

inline constexpr bool Matches(std::int32_t Seed,std::uint32_t Digest)
{
    const auto* Entry=ForSeed(Seed);
    return Entry && Entry->Digest==Digest;
}

inline constexpr bool MatchesProducer(const Coast::Field& Field,int RecipeVersion,std::uint32_t Producer,std::uint32_t Digest)
{
    if (!Matches(static_cast<std::int32_t>(Field.Seed),Digest)) return false;
    return Terra::Valley::Arrival::Matches(Field,RecipeVersion,Producer,Digest) ||
        Terra::Valley::Uplands::Matches(Field,RecipeVersion,Producer,Digest) ||
        Terra::Valley::Corries::Matches(Field,RecipeVersion,Producer,Digest);
}
}
