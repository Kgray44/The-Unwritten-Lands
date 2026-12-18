#pragma once
#include "../../Expedition/Geography.h"
#include "../Contracts.h"
#include "Landscape.h"

namespace Verdant::Biosphere
{
// Read-only enrichment for Journey AFTER its manual Record, matching
// Landscape's observed feature, world and recipe. No map, target list,
// unobserved anchor, new key, per-instance discovery or journal writes.
struct GroveNote
{
    FGuid Place;
    Community Habitat;
    HerbMix Nearby;
};

inline TOptional<GroveNote> DescribeRecordedGrove(const FGuid& recordedPlace,uint64 observedGroveKey,
    const FRegion& observation,const FRegion& current,const Prepared& planting,
    const Unwritten::Perception::FToken& live,const FVector2D& observerLocalM,const Site& here)
{
    const auto* tile=planting.Resolve(live);
    if (!tile || !here.Valid() || !observedGroveKey || !recordedPlace.IsValid() ||
        observation!=current || !current.World.IsValid() || observerLocalM.ContainsNaN() ||
        Expedition::GeographyId(current.World,Expedition::EFeature::Grove,observedGroveKey)!=recordedPlace)
        return {};
    const auto& recipe=live.Id.Recipe;
    if (recipe.Seed!=uint32(current.Seed) || recipe.Version!=current.RecipeVersion ||
        recipe.Radius!=current.RadiusM || recipe.Relief!=current.ReliefM ||
        std::floor(observerLocalM.X/TileM)!=double(live.Id.X) ||
        std::floor(observerLocalM.Y/TileM)!=double(live.Id.Y)) return {};
    const Coast::Field field{recipe.Seed,recipe.Radius,recipe.Relief};
    return GroveNote{recordedPlace,CommunityAt(field,observerLocalM.X,observerLocalM.Y,here),tile->Mix};
}
}
