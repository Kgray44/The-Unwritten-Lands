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
// Explicit second ecology recipe on the same physical Rosewater3 world.
// The first walk map remains byte-for-byte unchanged unless this is selected.
// These are continuous authored catchment districts, not extra scatter calls.
template<class Sample> std::optional<Map::Recipe> AuthorRosewaterWholeMap(const TerrainRecipe& Terrain,const RegionAnchors& A,
    const WildwoodStudio::Rosewater::Layout& Layout,const Sample& Surface)
{
    if(!Layout.Valid||Layout.Seed!=Terrain.Seed||!A.ActualIslandDry||!A.First.MeadowFound)return {};
    auto Base=AuthorRosewaterMap(Terrain,A,Surface);if(!Base)return {};
    auto& R=*Base;R.Name="rosewater-hollow-v2";
    using F=Map::Family;
    auto Find=[&](std::uint32_t Id)->Map::Region*{for(std::size_t I=0;I<R.Size;++I)if(R.Regions[I].Definition.RegionId==Id)return &R.Regions[I];return nullptr;};
    auto* Main=Find(0x48410112u);auto* Island=Find(0x48410115u);
    if(!Main||!Island||R.Size>=R.Regions.size())return {};
    const auto Establish=[&](double X,double Y,Point& Out){
        // Search only actual supported dry geography. No synthetic terrain
        // change, dry stamp, or guaranteed fake actor at a landmark.
        for(bool Strict:{true,false})for(double DX:{0.,-8.,8.,-16.,16.,-24.,24.,-32.,32.})for(double DY:{0.,-8.,8.,-16.,16.,-24.,24.,-32.,32.}){
            const auto P=Layout.World(X+DX,Y+DY);const auto Q=Surface(P.X,P.Y);
            const bool RootGrade=Dry(Q)&&Q.DrainageDistanceM>=3.;
            // A district centroid may lie on a moderate slope; it is not a
            // root placement. The strict root ring remains mandatory for every
            // actual admitted cherry across the district footprint.
            const bool DryDistrict=Q.Valid&&!Q.Wet&&!Q.Channel&&!Q.Pond&&Q.WaterDepthM<=.001&&Q.DrainageDistanceM>=3.&&Q.Slope<=.60&&Q.NormalZ>=.85;
            if(Strict?RootGrade:DryDistrict){Out={P.X,P.Y,Q.HeightM};return true;}
        }
        return false;
    };
    const auto SourceGrove=Layout.Local(A.First.Grove.X,A.First.Grove.Y);
    Point West,East;
    if(!Establish(SourceGrove.X-.13*Layout.E,SourceGrove.Y,West)||
       !Establish(Layout.LakeX+Layout.RX+.30*Layout.E,.63*Layout.RY,East))return {};
    const auto Distance=[](Point P,Point Q){return std::hypot(P.X-Q.X,P.Y-Q.Y);};
    const auto ConfigureDistrict=[&](auto& D){
        D.Accent={YoshinoLineage,.91,4.,23.,.25};
        // Wetland families retain wetwood; open niches retain lawn/pioneer
        // character. True water, steep terrain and unsupported rooted seats
        // are independently rejected by the shared physical planner.
        D.Targets.Rows[unsigned(F::OldGrowth)]={17,69,10,4,85,94,85,52,14,28,94,67,89};
        D.Targets.Rows[unsigned(F::Hardwood)]={8,81,8,3,75,94,85,61,28,44,85,44,65};
        D.Targets.Rows[unsigned(F::Mixed)]={17,68,10,5,65,92,79,63,32,48,82,46,58};
        D.Targets.Rows[unsigned(F::Young)]={12,63,22,3,35,87,67,82,47,65,64,30,48};
        D.Targets.Rows[unsigned(F::Mossy)]={12,70,10,8,75,91,79,72,19,31,89,53,100};
        D.Targets.Rows[unsigned(F::Riparian)]={9,66,10,15,69,92,80,84,36,50,85,44,96};
        D.Targets.Rows[unsigned(F::Marsh)]={4,54,8,34,58,80,68,86,52,65,75,43,97};
        D.Targets.Rows[unsigned(F::Meadow)]={8,61,27,4,25,31,24,24,94,86,33,8,22};
        D.Targets.Rows[unsigned(F::Clearing)]={10,62,23,5,38,49,40,66,76,72,54,36,48};
        D.Targets.Rows[unsigned(F::Mountain)]={34,47,16,3,64,60,51,49,30,43,63,42,43};
        D.Targets.Rows[unsigned(F::Storm)]={28,49,18,5,38,57,45,77,42,62,59,70,59};
    };
    const auto District=[&](Map::Region& Q,Point P,double Radius){
        // Keep the small island signature from blending into either broad
        // mainland core. The lake remains the same real hydraulic entity.
        const double Outer=std::min(Radius,Distance(P,A.IslandCrown)-18.);
        if(Outer<70.)return false;
        Q.X=P.X;Q.Y=P.Y;Q.OuterM=Outer;Q.InnerM=Outer*.62;Q.JitterM=8.;
        ConfigureDistrict(Q.Definition);return true;
    };
    if(!District(*Main,West,.47*Layout.E))return {};
    auto& Other=R.Regions[R.Size++];Other.Name="eastern-flowering-groves";Other.Definition.RegionId=0x48410208u;Other.Definition.Normal=R.Regions[0].Definition.Normal;
    if(!District(Other,East,.43*Layout.E))return {};
    // The small supported island is an intentionally coherent signature grove,
    // not an alternative cultivar. High suitable cherry share is still subject
    // to normal source admission, physical root ring and immutable spacing.
    Island->InnerM=9.;Island->OuterM=16.;Island->JitterM=1.;
    auto& D=Island->Definition;D.Accent={YoshinoLineage,.99,4.,23.,.25};
    for(F Family:{F::OldGrowth,F::Hardwood,F::Mixed,F::Young,F::Mossy,F::Riparian,F::Marsh,F::Meadow,F::Clearing,F::Mountain,F::Storm})
        D.Targets.Rows[unsigned(Family)]={1,96,2,1,72,98,78,55,28,44,88,42,87};
    return R.Fingerprint(Terrain)?Base:std::nullopt;
}
}
