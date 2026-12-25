#pragma once
#include "HanamiFirstWalk.h"
namespace Unwritten::Hanami
{
// Geographic owner supplies candidate anchors, actual sample supplies support.
// This is only an author of the existing Ecoregions map recipe grammar. No
// independent terrain, population, climate, wind or physics generator.
struct RegionAnchors
{
    Walk First{};
    Point IslandCrown{},Ridge{},OutletBank{};
    bool ActualIslandDry=false,ActualRidgeDry=false,ActualOutletDry=false;
};
template<class Sample> std::optional<Map::Recipe> AuthorRosewaterMap(const TerrainRecipe& Terrain,const RegionAnchors& A,Sample&& Surface)
{
    auto Base=AuthorRecipe(Terrain,A.First);if(!Base)return {};
    auto& R=*Base;R.Name="rosewater-hollow";
    // Optional mapped geographic roles are admitted only on supported actual
    // dry terrain. Wet pixels remain owned by the shared physical water map.
    using F=Map::Family;
    const auto Add=[&](const char* Name,std::uint32_t Id,Point P,double Inner,double Outer,double Jitter,const auto& Configure){
        if(R.Size>=R.Regions.size()||!Dry(Surface(P.X,P.Y)))return false;
        auto& Q=R.Regions[R.Size++];Q.Name=Name;Q.Definition.RegionId=Id;Q.Definition.Normal=R.Regions[0].Definition.Normal;
        Q.X=P.X;Q.Y=P.Y;Q.InnerM=Inner;Q.OuterM=Outer;Q.JitterM=Jitter;Configure(Q.Definition);return true;
    };
    if(A.ActualIslandDry&&!Add("island-flowering-crown",0x48410115u,A.IslandCrown,5.,13.,2.,[](auto& D){
        D.Accent={YoshinoLineage,.84,4.,23.,.25};
        D.Targets.Rows[unsigned(F::Hardwood)]={10,76,11,3,88,39,66,42,20,38,88,51,76};
        D.Targets.Rows[unsigned(F::Mixed)]={22,64,11,3,83,42,64,45,20,36,80,47,79};
    }))return {};
    if(A.ActualRidgeDry&&!Add("ridge-sheltered-shoulder",0x48410116u,A.Ridge,9.,30.,5.,[](auto& D){
        D.Accent={YoshinoLineage,.16,4.,23.,.32};
        D.Targets.Rows[unsigned(F::Mountain)]={68,18,12,2,52,38,35,35,70,56,57,38,35};
        D.Targets.Rows[unsigned(F::Mixed)]={69,21,9,1,72,59,66,44,30,43,74,52,64};
    }))return {};
    if(A.ActualOutletDry&&!Add("outlet-riparian-mosaic",0x48410117u,A.OutletBank,5.,21.,3.,[](auto& D){
        D.Accent={YoshinoLineage,.24,4.,23.,.30};
        D.Targets.Rows[unsigned(F::Riparian)]={18,38,13,31,56,58,54,91,47,51,84,65,95};
        D.Targets.Rows[unsigned(F::Mossy)]={32,48,9,11,63,62,64,72,25,38,88,55,100};
    }))return {};
    return R.Fingerprint(Terrain)?Base:std::nullopt;
}
}
