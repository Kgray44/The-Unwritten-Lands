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
// Third explicit mapped ecology candidate: a complete signature catchment,
// not the minimum route-grove experiment or a new terrain generator. The
// same physical population planner and admitted native source remain in use.
template<class Sample> std::optional<Map::Recipe> AuthorRosewaterBloomCatchment(const TerrainRecipe& Terrain,const RegionAnchors& A,
    const WildwoodStudio::Rosewater::Layout& Layout,const Sample& Surface)
{
    auto Base=AuthorRosewaterWholeMap(Terrain,A,Layout,Surface);if(!Base)return {};
    auto& R=*Base;R.Name="rosewater-hollow-v3";
    using F=Map::Family;
    // The optional ridge belongs to the unchanged mixed background here.
    // Its actual terrain, native slope and family weights do not change.
    for(std::size_t I=0;I<R.Size;++I)if(R.Regions[I].Definition.RegionId==0x48410116u){
        for(std::size_t J=I+1;J<R.Size;++J)R.Regions[J-1]=std::move(R.Regions[J]);
        --R.Size;R.Regions[R.Size]={};break;
    }
    auto Find=[&](std::uint32_t Id)->Map::Region*{for(std::size_t I=0;I<R.Size;++I)if(R.Regions[I].Definition.RegionId==Id)return &R.Regions[I];return nullptr;};
    auto Add=[&](const char* Name,std::uint32_t Id)->Map::Region*{
        if(auto* Q=Find(Id))return Q;
        if(R.Size>=R.Regions.size())return nullptr;
        auto& Q=R.Regions[R.Size++];Q.Name=Name;Q.Definition.RegionId=Id;Q.Definition.Normal=R.Regions[0].Definition.Normal;return &Q;
    };
    auto* West=Find(0x48410112u);auto* East=Find(0x48410208u);auto* Meadow=Find(0x48410114u);
    auto* South=Add("southern-flowering-riparian-groves",0x48410117u);auto* North=Add("northern-flowering-groves",0x48410309u);
    if(!West||!East||!Meadow||!South||!North||!Find(0x48410115u))return {};
    South->Name="southern-flowering-riparian-groves";
    const auto Center=[&](double X,double Y,Point& Out){
        for(bool Strict:{true,false})for(double DX:{0.,-8.,8.,-16.,16.,-24.,24.,-32.,32.})for(double DY:{0.,-8.,8.,-16.,16.,-24.,24.,-32.,32.}){
            const auto P=Layout.World(X+DX,Y+DY);const auto Q=Surface(P.X,P.Y);
            const bool RootGrade=Dry(Q)&&Q.DrainageDistanceM>=3.;
            const bool DistrictGrade=Q.Valid&&!Q.Wet&&!Q.Channel&&!Q.Pond&&Q.WaterDepthM<=.001&&Q.DrainageDistanceM>=3.&&Q.Slope<=.60&&Q.NormalZ>=.85;
            if(Strict?RootGrade:DistrictGrade){Out={P.X,P.Y,Q.HeightM};return true;}
        }
        return false;
    };
    Point N,S;if(!Center(Layout.LakeX-.18*Layout.E,.65*Layout.E,N)||!Center(Layout.LakeX+.15*Layout.E,-.67*Layout.E,S))return {};
    const auto SetDistrict=[&](Map::Region& Q,Point P,double Radius,bool Shore){
        const double Outer=std::min(Radius,std::hypot(P.X-A.IslandCrown.X,P.Y-A.IslandCrown.Y)-18.);
        if(Outer<72.)return false;
        Q.X=P.X;Q.Y=P.Y;Q.InnerM=Outer*.70;Q.OuterM=Outer;Q.JitterM=8.;
        auto& D=Q.Definition;D.Accent={YoshinoLineage,.97,4.,23.,.25};
        // Strong signature in woodland / mature cores. Existing shared
        // family allocation gives natural openings, succession and moisture
        // transitions. No invented cultivar, no extra canopy population.
        D.Targets.Rows[unsigned(F::OldGrowth)]={10,82,6,2,86,97,87,55,12,25,93,62,83};
        D.Targets.Rows[unsigned(F::Hardwood)]={6,86,6,2,76,97,87,63,24,42,85,44,68};
        D.Targets.Rows[unsigned(F::Mixed)]={10,81,7,2,66,96,83,64,30,44,82,46,62};
        D.Targets.Rows[unsigned(F::Young)]={8,76,14,2,41,92,73,84,46,64,66,32,51};
        D.Targets.Rows[unsigned(F::Mossy)]={9,79,7,5,76,95,84,74,18,30,89,53,100};
        D.Targets.Rows[unsigned(F::Riparian)]=Shore?
            Verdant::Ecoregions::Profile{6,77,7,10,66,95,82,88,39,52,85,48,98}:
            Verdant::Ecoregions::Profile{8,81,7,4,69,96,83,84,35,50,86,44,96};
        D.Targets.Rows[unsigned(F::Marsh)]={4,61,7,28,58,83,70,89,53,66,76,43,97};
        D.Targets.Rows[unsigned(F::Meadow)]={6,73,18,3,27,45,33,28,91,85,35,8,24};
        D.Targets.Rows[unsigned(F::Clearing)]={8,76,13,3,42,64,50,67,73,70,56,37,49};
        D.Targets.Rows[unsigned(F::Mountain)]={22,64,11,3,66,77,62,51,29,42,64,42,44};
        D.Targets.Rows[unsigned(F::Storm)]={20,63,13,4,40,69,54,78,41,61,62,70,59};
        return true;
    };
    if(!SetDistrict(*West,{West->X,West->Y,0.},.57*Layout.E,false)||
       !SetDistrict(*East,{East->X,East->Y,0.},.54*Layout.E,false)||
       !SetDistrict(*North,N,.48*Layout.E,false)||!SetDistrict(*South,S,.49*Layout.E,true))return {};
    // Protect the explicit sunlit meadow as a distinct open ecological
    // region even when it overlaps a broad signature district.
    Meadow->InnerM=9.;Meadow->OuterM=30.;Meadow->JitterM=4.;
    auto& M=Meadow->Definition;
    for(F Family:{F::OldGrowth,F::Hardwood,F::Mixed,F::Young,F::Mossy,F::Riparian,F::Marsh,F::Meadow,F::Clearing,F::Mountain,F::Storm})
        M.Targets.Rows[unsigned(Family)]={13,20,61,6,22,9,15,25,94,88,22,9,20};
    return R.Fingerprint(Terrain)?Base:std::nullopt;
}
// V4 contracts the excessive V3 district area and places each core over the
// strongest connected dry root-support footprint inside its named quadrant.
// No terrain or physical rooting gates are changed.
template<class Sample> std::optional<Map::Recipe> AuthorRosewaterRootedSignature(const TerrainRecipe& Terrain,const RegionAnchors& A,
    const WildwoodStudio::Rosewater::Layout& L,const Sample& Surface)
{
    auto Base=AuthorRosewaterBloomCatchment(Terrain,A,L,Surface);if(!Base)return {};
    auto& R=*Base;R.Name="rosewater-hollow-v4";
    for(std::size_t I=0;I<R.Size;++I){
        auto& Q=R.Regions[I];const auto Id=Q.Definition.RegionId;
        if(Id!=0x48410112u&&Id!=0x48410208u&&Id!=0x48410309u&&Id!=0x48410117u)continue;
        const auto Initial=L.Local(Q.X,Q.Y);double Best=-1.e9;Point Chosen{};
        for(double DX:{-24.,-12.,0.,12.,24.})for(double DY:{-24.,-12.,0.,12.,24.}){
            const double X=Initial.X+DX,Y=Initial.Y+DY;
            if((Id==0x48410112u&&X>=L.LakeX)||(Id==0x48410208u&&X<=L.LakeX)||(Id==0x48410309u&&Y<=0.)||(Id==0x48410117u&&Y>=0.))continue;
            const auto P=L.World(X,Y);const auto H=Surface(P.X,P.Y);if(!H.Valid||H.Wet||H.Channel||H.Pond||H.WaterDepthM>.001||H.Slope>.60)continue;
            if(std::hypot(P.X-A.IslandCrown.X,P.Y-A.IslandCrown.Y)<82.)continue;
            double Score=0.;unsigned Count=0;
            for(double U=-40.;U<=40.;U+=8.)for(double V=-40.;V<=40.;V+=8.){
                if(std::hypot(U,V)>40.)continue;
                const auto S=Surface(P.X+U,P.Y+V);++Count;
                if(!Dry(S)||S.Slope>.26||S.DrainageDistanceM<3.)continue;
                bool Ring=true;for(unsigned K=0;K<8;++K){const double Ang=K*3.141592653589793/4.;const auto N=Surface(P.X+U+.35*std::cos(Ang),P.Y+V+.35*std::sin(Ang));if(!Dry(N)||N.Slope>.26||N.DrainageDistanceM<3.||std::abs(N.HeightM-S.HeightM)>.11)Ring=false;}
                if(Ring)Score+=.5+.5*(1.-S.RockPotential);
            }
            Score=Count?Score/double(Count)-.0003*std::hypot(DX,DY):-1.;
            if(Score>Best){Best=Score;Chosen={P.X,P.Y,H.HeightM};}
        }
        if(Best<=0.)return {};
        // A bounded smaller catchment, with complete regional falloff. The
        // independent dual-seed fixture must still prove area & groves.
        Q.X=Chosen.X;Q.Y=Chosen.Y;Q.OuterM=std::min(Q.OuterM*.82,std::hypot(Chosen.X-A.IslandCrown.X,Chosen.Y-A.IslandCrown.Y)-18.);
        if(Q.OuterM<62.)return {};
        Q.InnerM=Q.OuterM*.76;Q.JitterM=std::min(6.,(Q.OuterM-Q.InnerM)*.5);
    }
    return R.Fingerprint(Terrain)?Base:std::nullopt;
}

// V5 preserves the V4 region geometry exactly; it changes the signature
// candidate search policy rather than expanding the flowering area.
template<class Sample> std::optional<Map::Recipe> AuthorRosewaterRootedMicrocells(const TerrainRecipe& Terrain,const RegionAnchors& A,
    const WildwoodStudio::Rosewater::Layout& L,const Sample& Surface)
{
    auto Base=AuthorRosewaterRootedSignature(Terrain,A,L,Surface);if(!Base)return {};
    Base->Name="rosewater-hollow-v5";return Base;
}

// V6 preserves actual geography and background seed; its distinct
// placement policy reserves connected supported flowering cohorts.
template<class Sample> std::optional<Map::Recipe> AuthorRosewaterConnectedGroves(const TerrainRecipe& Terrain,const RegionAnchors& A,
    const WildwoodStudio::Rosewater::Layout& L,const Sample& Surface)
{
    auto Base=AuthorRosewaterRootedMicrocells(Terrain,A,L,Surface);if(!Base)return {};
    Base->Name="rosewater-hollow-v6";return Base;
}
// V7 keeps all district geography, with connected interior cohort priority.
template<class Sample> std::optional<Map::Recipe> AuthorRosewaterInteriorCohorts(const TerrainRecipe& Terrain,const RegionAnchors& A,
    const WildwoodStudio::Rosewater::Layout& L,const Sample& Surface)
{
    auto Base=AuthorRosewaterConnectedGroves(Terrain,A,L,Surface);if(!Base)return {};
    Base->Name="rosewater-hollow-v7";return Base;
}
// New explicitly separate physical geography, not a new population owner or
// an alias of V7. The larger open region follows the actual graded landform;
// physical terrain/crown/light acceptance remains authoritative at every root.
template<class Sample> std::optional<Map::Recipe> AuthorRosewaterWideMeadow(const TerrainRecipe& Terrain,const RegionAnchors& A,
    const WildwoodStudio::Rosewater::Layout& L,const Sample& Surface)
{
    if(Terrain.Version!=WildwoodStudio::RosewaterWideMeadowTerrainVersion||!L.WideMeadow||!A.First.MeadowFound)return {};
    auto Base=AuthorRosewaterInteriorCohorts(Terrain,A,L,Surface);if(!Base)return {};
    auto& R=*Base;R.Name="rosewater-wide-meadow-v1";
    for(std::size_t I=0;I<R.Size;++I)if(R.Regions[I].Definition.RegionId==0x48410114u){
        auto& Meadow=R.Regions[I];
        Meadow.Name="graded-east-meadow";Meadow.X=A.First.Meadow.X;Meadow.Y=A.First.Meadow.Y;
        Meadow.InnerM=.13*L.E;Meadow.OuterM=.26*L.E;Meadow.JitterM=5.;
        // Preserve previous open-family Grass/Fern/Shrub role rules; only
        // physical footprint and independent map name change.
        return R.Fingerprint(Terrain)?Base:std::nullopt;
    }
    return {};
}
}
