#pragma once
#include "Terra/UplandsStudy.h"
#include "Terra/Corries.h"
#include "Terra/Aretes.h"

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
// The two 204 surveys have distinct terrain signatures. A seed-only
// request continues to mean the original Wildwood, including older saves.
inline constexpr FEntry Ridge=[](){
    auto Entry=Wildwood;
    Entry.Digest=Terra::Valley::Aretes::Signature;
    return Entry;
}();
static_assert(Ridge.Digest==0xcdc194a5u && Ridge.Seed==Wildwood.Seed);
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

inline constexpr const FEntry* ForMark(std::int32_t Seed,std::uint32_t Digest)
{
    if (std::uint32_t(Seed)==Ridge.Seed && Digest==Ridge.Digest) return &Ridge;
    const auto* Entry=ForSeed(Seed);
    return Entry && Entry->Digest==Digest ? Entry : nullptr;
}

inline constexpr bool Matches(std::int32_t Seed,std::uint32_t Digest)
{
    return ForMark(Seed,Digest)!=nullptr;
}

// New occupancy requires a new save schema so earlier builds cannot
// silently reconstruct a different set of trunks on the same terrain.
inline constexpr bool ForestMark(int Schema,int ForestVersion,int SurfaceRecipe,std::int32_t Seed,std::uint32_t Digest,int BankEdition=0)
{
    if (BankEdition)
        return BankEdition==1 && Schema==4 && ForestVersion==2 && SurfaceRecipe==Terra::Valley::Recipe &&
            std::uint32_t(Seed)==Wildwood.Seed && Digest==Wildwood.Digest;
    if (!ForestVersion) return Schema==1;
    return ((Schema==2 && ForestVersion==1) || (Schema==3 && ForestVersion==2)) && SurfaceRecipe==Terra::Valley::Recipe &&
        ForestSeed(std::uint32_t(Seed)) && Matches(Seed,Digest);
}

inline constexpr bool MatchesProducer(const Coast::Field& Field,int RecipeVersion,std::uint32_t Producer,std::uint32_t Digest)
{
    if (!Matches(static_cast<std::int32_t>(Field.Seed),Digest)) return false;
    if (Digest==Ridge.Digest) return Terra::Valley::Aretes::Matches(Field,RecipeVersion,Producer,Digest);
    return Terra::Valley::Arrival::Matches(Field,RecipeVersion,Producer,Digest) ||
        Terra::Valley::Uplands::Matches(Field,RecipeVersion,Producer,Digest) ||
        Terra::Valley::Corries::Matches(Field,RecipeVersion,Producer,Digest);
}

// Resolve the signed pair before launching a numerical job. Never fall
// through to another producer if a request is stale or incomplete.
inline Terra::Valley::World ForestFor(const Coast::Field& Field,std::uint32_t Digest)
{
    if (!ForestSeed(Field.Seed) || Field.Radius!=512. || Field.Relief!=84. ||
        !Matches(std::int32_t(Field.Seed),Digest)) return {};
    if (Digest==Ridge.Digest) return Terra::Valley::Aretes::Generate(Field);
    if (Digest==Corrie.Digest) return Terra::Valley::Corries::Generate(Field);
    return Terra::Valley::Drumlins::Generate(Field);
}
}
