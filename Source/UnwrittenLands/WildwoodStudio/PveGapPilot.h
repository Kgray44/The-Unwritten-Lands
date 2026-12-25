#pragma once
#include "PveMidstoryPilot.h"
#include <cstddef>
#include <limits>
#include <span>
namespace WildwoodStudio::PveGapPilot
{
// A DIFFERENT experiment than replacing an existing Aspen. A single new tree
// may occupy genuinely empty habitat only in an independently saved Studio
// experimental world. No canonical mutation, no production/default admission.
inline constexpr std::size_t MaxCandidateSites=128;
inline const double CrownRadiusM=.5*std::sqrt(PveMidstoryPilot::NativeWidthM*PveMidstoryPilot::NativeWidthM+PveMidstoryPilot::NativeDepthM*PveMidstoryPilot::NativeDepthM);
inline const double RequiredCrownHaloM=CrownRadiusM+.50;
struct SiteEvidence
{
    // Native owner enumerates fixed metre-grid gap candidates, not a random
    // tree-generation stream; signed world grid coords avoid floating ID drift.
    std::int32_t GridX=0,GridY=0;
    ForestArt::Site Terrain{};
    double Yaw=0.,ArrivalDistanceM=0.,DryRootRadiusM=0.,RootSeatErrorM=0.;
    double NearestCanopyEdgeM=0.,NearestPhysicalObstacleM=0.,NearestRouteM=0.;
    bool CompleteHaloActual=false,FootprintSupportActual=false,CanonicalIdUnoccupied=false;
};
struct Approval
{
    bool IndependentStudio=false,PrivateAssetClosure=false,StandaloneWoodMotion=false,LowerWoodProfileActual=false;
    // A closed contour at sampled heights alone does NOT qualify collision.
    // Native owner must prove actual new collision including ground and cap,
    // path traversal, overlap/queries and the exact isolated stable ID.
    bool NativeColliderAndSeatReviewed=false,ExactGapReviewed=false;
    std::uint64_t WorldIdentity=0,SelectedId=0;
};
struct Gap
{
    std::uint64_t Id=0;std::int32_t GridX=0,GridY=0;double Z=0.,Yaw=0.;
    bool Found=false;
};
inline constexpr std::uint64_t Mix(std::uint64_t z)
{
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ull;z=(z^(z>>27))*0x94d049bb133111ebull;return z^(z>>31);
}
inline constexpr std::uint64_t StableId(std::uint64_t world,std::int32_t x,std::int32_t y)
{
    return Mix(world^0x5056454741503031ull^Mix((std::uint64_t(std::uint32_t(x))<<32)|std::uint32_t(y)));
}
inline bool Eligible(const SiteEvidence& s)
{
    using PveMidstoryPilot::Finite;
    const auto& h=s.Terrain;
    return s.CompleteHaloActual&&s.FootprintSupportActual&&s.CanonicalIdUnoccupied&&h.Valid&&!h.Wet&&!h.Channel&&
        Finite(h.HeightM)&&Finite(s.Yaw)&&Finite(h.WaterDepthM)&&h.WaterDepthM>=0.&&h.WaterDepthM<=.001&&
        Finite(h.Slope)&&h.Slope>=0.&&h.Slope<=.20&&Finite(h.Moisture)&&h.Moisture>=.30&&h.Moisture<=.82&&
        Finite(h.Exposure)&&h.Exposure>=.25&&h.Exposure<=.80&&Finite(h.CanopyPotential)&&h.CanopyPotential>=.20&&h.CanopyPotential<=.80&&
        Finite(h.DrainageDistanceM)&&h.DrainageDistanceM>=3.&&Finite(s.ArrivalDistanceM)&&s.ArrivalDistanceM>=36.&&
        Finite(s.DryRootRadiusM)&&s.DryRootRadiusM>=.50&&Finite(s.RootSeatErrorM)&&s.RootSeatErrorM>=0.&&s.RootSeatErrorM<=.01&&
        Finite(s.NearestCanopyEdgeM)&&s.NearestCanopyEdgeM>=RequiredCrownHaloM&&
        Finite(s.NearestPhysicalObstacleM)&&s.NearestPhysicalObstacleM>=1.50&&Finite(s.NearestRouteM)&&s.NearestRouteM>=3.;
}
inline Gap Select(std::uint64_t world,std::span<const SiteEvidence> sites)
{
    if(!world||sites.empty()||sites.size()>MaxCandidateSites)return {};
    Gap result{};std::uint64_t best=std::numeric_limits<std::uint64_t>::max();
    for(std::size_t i=0;i<sites.size();++i)
    {
        const auto& s=sites[i];
        for(std::size_t j=0;j<i;++j)if(s.GridX==sites[j].GridX&&s.GridY==sites[j].GridY)return {}; // duplicate actual evidence is ambiguous
        if(!Eligible(s))continue;
        const auto id=StableId(world,s.GridX,s.GridY);if(!id)continue;
        if(!result.Found||id<best){best=id;result={id,s.GridX,s.GridY,s.Terrain.HeightM,s.Yaw,true};}
    }
    return result;
}
inline bool Admit(const Approval& a,std::span<const SiteEvidence> sites,WindBudget::Cost cost)
{
    const auto g=Select(a.WorldIdentity,sites);
    return a.IndependentStudio&&a.PrivateAssetClosure&&a.StandaloneWoodMotion&&a.LowerWoodProfileActual&&
        a.NativeColliderAndSeatReviewed&&a.ExactGapReviewed&&g.Found&&a.WorldIdentity&&g.Id&&a.SelectedId==g.Id&&
        g.Id==StableId(a.WorldIdentity,g.GridX,g.GridY)&&PveMidstoryPilot::Finite(g.Z)&&PveMidstoryPilot::Finite(g.Yaw)&&
        cost.Sources==8&&cost.Add(PveMidstoryPilot::RawBones,PveMidstoryPilot::CardinalPoses);
}
}
