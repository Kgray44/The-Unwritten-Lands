#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/Verdant/Zephyr/HanamiGroundDeposit.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
#include <bit>
#include <unordered_map>
namespace W=WildwoodStudio;namespace H=Unwritten::Hanami;namespace A=W::ForestArt;
namespace P=Verdant::Zephyr::HanamiGround;
// Exact actual d19f native STUDIO_GROUND_SOURCE dimensions, independent
// historical log SHA256 244cbed60b321479b64ee10a8038e5c365225c2900a93226e3b098e51776d0d1.
// Source geometry sizes are observations, not projected foliage area or a
// claim that this portable plan is native registered, rendered or optical.
static A::CrownMetrics Metrics()
{
    A::CrownMetrics M{{10.050,10.137,7.001},{5.304,3.927,2.764}};
    M.SpatialLayers=true;M.GeologicalLayers=true;M.CC0Production=true;M.CanopyGroundResponse=true;M.Yoshino=true;
    // Native crown and juvenile source dimensions from the same exact d19f log.
    M.Scans[0][0]={10.022,10.078,28.845};M.Scans[0][1]={10.583,9.710,23.170};M.Scans[0][2]={7.118,6.886,18.087};
    M.Scans[1][0]={5.430,5.181,14.632};M.Scans[1][1]={3.996,3.858,10.868};M.Scans[1][2]={2.816,2.712,7.682};
    M.Scans[2][0]={3.21357,3.74560,7.70675};M.Scans[3][0]={1.78753,1.78271,4.99879};
    M.Scans[unsigned(A::Role::Yoshino)][0]={13.67588135,13.84561401,8.462453};
    M.YoshinoProxyRadiusM=.11;M.YoshinoProxyHalfHeightM=.18;M.YoshinoProxyEmbedM=.06;
    const A::ScanDimensions fern[]={
        {.55194,.61342,.28680},{.98975,.89369,.42769},{.87433,.76523,.34902},{.57278,.59328,.21309}};
    const A::ScanDimensions grass[]={
        {.31701,.32656,.14669},{.28410,.27574,.16926},{.27879,.25507,.14235},
        {.21562,.22138,.21774},{.18779,.20103,.17772},{.19233,.20286,.14464},
        {.18484,.16231,.14043},{.16596,.18989,.09990},{.16096,.15853,.32255},
        {.14995,.13479,.28566},{.15303,.12816,.23626},{.06735,.07377,.11245},
        {.02357,.03440,.06021},{.01603,.02900,.08239},{.04304,.08858,.04783},
        {.08527,.07415,.04945},{.05520,.06889,.04707}};
    const A::ScanDimensions flower[]={
        {.22035,.25766,.16423},{.20180,.21796,.11387},{.16987,.16713,.10094},
        {.12211,.14354,.05544},{.21387,.20529,.04747}};
    for(unsigned I=0;I<4;++I)M.Scans[unsigned(A::Role::Fern)][I]=fern[I];
    for(unsigned I=0;I<17;++I)M.Scans[unsigned(A::Role::Grass)][I]=grass[I];
    for(unsigned I=0;I<5;++I)M.Scans[unsigned(A::Role::Flower)][I]=flower[I];
    return M;
}
int main(){
    unsigned AllRoots=0,AllFlowers=0,AllAdded=0;
    for(std::uint64_t seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)}){
        W::TerrainRecipe T;T.Seed=seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
        W::TerrainField Field;assert(Field.Build(T));const auto& Layout=Field.GetRosewaterLayout();
        const auto Source=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};
        const auto Walk=W::Rosewater::FindWalk(Layout,Source);assert(Walk.Found&&Walk.MeadowFound);
        const auto Pt=[](const W::Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};
        H::RegionAnchors R;R.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
        R.IslandCrown=Pt(Layout.IslandCrown);R.Ridge=Pt(Layout.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));
        const auto Outlet=Layout.Local(Layout.OutletSill.X,Layout.OutletSill.Y);
        for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto Pnt=Layout.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(Pnt.X,Pnt.Y);if(H::Dry(Q)){R.OutletBank={Pnt.X,Pnt.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
        const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,Layout,Source);assert(Recipe&&Recipe->Name=="rosewater-hollow-v7");
        W::BiomePopulation::Frozen Spring;assert(Spring.Begin(*Recipe,T,H::YoshinoLineage,true));
        W::AdaptiveMesh Mesh;W::AdaptivePlan MP;assert(W::BuildStudioAdaptive(Field,Mesh,MP));
        const auto Physical=[&](double X,double Y){
            W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;
            P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;
            P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;
            P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;
        };
        const auto New=[&](double X,double Y){return Spring.Sample(Field,X,Y,Physical(X,Y),true);};
        const auto PopulationSeed=Spring.Seed(T.Seed);
        auto M=Metrics();M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;
        M.YoshinoLandmarkX=Layout.IslandCrown.X;M.YoshinoLandmarkY=Layout.IslandCrown.Y;
        M.HanamiSpringHabitatV8=true;M.GrassSwardTier=3;M.HanamiMeadowV9=true;M.HanamiMeadowIrregular=true;
        auto Trial=M;Trial.HanamiMeadowEcotone=true;
        const auto Clear=[&](const A::Placement& P0){return std::hypot(P0.X-R.First.Approach.X,P0.Y-R.First.Approach.Y)>2.+P0.HeelRadiusM;};
        std::set<std::pair<int,int>> Tiles;
        for(const auto& Point:{R.First.Meadow,R.First.Grove,R.First.Bank}){
            const int X=int(std::floor(Point.X/A::TileM)),Y=int(std::floor(Point.Y/A::TileM));
            for(int DY=-1;DY<=1;++DY)for(int DX=-1;DX<=1;++DX)Tiles.emplace(X+DX,Y+DY);
        }
        unsigned BaseRoots=0,TrialRoots=0,Canonical=0,Flowers=0;double SumArea=0.;
        for(const auto& [X,Y]:Tiles){
            const auto P0=A::PlanTile(PopulationSeed,X,Y,New,Clear,&M,true,true,false,true);
            const auto Q=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,true,true,false,true);
            const auto Repeat=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,true,true,false,true);
            assert(Q.Items==Repeat.Items&&Q.HanamiV9Patches<=W::HanamiMeadowV9::PatchCap+W::HanamiMeadowEcotone::AdditivePatchCap&&Q.GrassSwardAccepted<=W::HanamiMeadowV9::RootCap);
            assert(Q.HanamiV9BaselineRoots==P0.GrassSwardAccepted&&Q.GrassSwardAccepted==P0.GrassSwardAccepted+Q.HanamiV9AdditiveRoots&&Q.HanamiV9Patches==P0.HanamiV9Patches+Q.HanamiV9AdditivePatches);
            assert(Q.HanamiV9AdditiveRoots<=W::HanamiMeadowEcotone::AdditiveRootCap&&Q.HanamiV9AdditivePatches<=W::HanamiMeadowEcotone::AdditivePatchCap);
            for(const auto& Item:P0.Items)assert(std::find(Q.Items.begin(),Q.Items.end(),Item)!=Q.Items.end());
            for(const auto& Item:Q.Items)if(std::find(P0.Items.begin(),P0.Items.end(),Item)==P0.Items.end()){
                const auto H0=New(Item.X,Item.Y);assert(Item.Group==A::Assembly::GrassSward&&Item.Kind==A::Role::Grass&&Item.GrassSwardLight>=W::HanamiMeadowEcotone::OpenMinimumLight&&H0.Exposure>=W::HanamiMeadowEcotone::OpenMinimumExposure);
            }
            AllAdded+=Q.HanamiV9AdditiveRoots;
            for(const auto& Item:P0.Items)if(Item.Group!=A::Assembly::GrassSward){assert(std::find(Q.Items.begin(),Q.Items.end(),Item)!=Q.Items.end());++Canonical;Flowers+=unsigned(Item.Kind==A::Role::Flower);}
            for(const auto& Item:Q.Items)if(Item.Group==A::Assembly::GrassSward){
                const auto H0=New(Item.X,Item.Y);assert(A::Owns(Item,X,Y)&&Clear(Item)&&!H0.Wet&&!H0.Channel&&H0.WaterDepthM<=.001&&Item.ParentId);
                assert(std::any_of(Q.Items.begin(),Q.Items.end(),[&](const A::Placement& Parent){return Parent.Id==Item.ParentId&&Parent.Kind==A::Role::Grass&&Parent.Group==A::Assembly::GroundMass;}));
                for(const auto& Other:Q.Items)if(Other.Id!=Item.Id){assert(!A::PhysicalConflict(Item,Other));if(Other.Group==A::Assembly::GrassSward)assert(std::hypot(Other.X-Item.X,Other.Y-Item.Y)>=.1799999);}
            }
            BaseRoots+=P0.GrassSwardAccepted;TrialRoots+=Q.GrassSwardAccepted;SumArea+=Q.GrassSwardAreaM2;
        }
        assert(Canonical>0);AllRoots+=TrialRoots;AllFlowers+=Flowers;
        std::printf("HANAMI_ECOTONE seed=%llu tiles=%zu base_roots=%u trial_roots=%u canonical=%u flowers_unchanged=%u area_proxy=%.4f native=0 optical=0\n",static_cast<unsigned long long>(seed),Tiles.size(),BaseRoots,TrialRoots,Canonical,Flowers,SumArea);
        auto Site=New(R.First.Meadow.X,R.First.Meadow.Y);
        // Controlled ecology monotonic exercise on a real physical source sample
        // (modified copy only, not a world change or optical acceptance).
        Site.Valid=true;Site.Wet=false;Site.Channel=false;Site.WaterDepthM=0.;Site.Slope=.05;Site.NormalZ=1.;Site.DrainageDistanceM=5.;Site.Exposure=.85;Site.RockPotential=.1;Site.Moisture=.65;Site.Biome.Active=true;Site.Biome.HanamiFloor=.95;Site.Biome.Grass=1.;
        using W::HanamiMeadowEcotone::Opportunity;
        assert(Opportunity(Site,.92,.75)>Opportunity(Site,.69,.75));assert(Opportunity(Site,.92,.75)>Opportunity(Site,.92,.35));assert(Opportunity(Site,.50,.85)==0.);
        using W::HanamiMeadowEcotone::OpenOpportunity;
        assert(OpenOpportunity(Site,.92,.75)>OpenOpportunity(Site,.79,.75));assert(OpenOpportunity(Site,.70,.75)==0.);
        Site.Moisture=.90;assert(OpenOpportunity(Site,.92,.75)>W::HanamiMeadowEcotone::OpenMinimumOpportunity);
        Site.Wet=true;assert(Opportunity(Site,.92,.75)==0.&&OpenOpportunity(Site,.92,.75)==0.);
        Site.Wet=false;Site.Biome.HanamiFloor=.3;assert(Opportunity(Site,.92,.75)==0.&&OpenOpportunity(Site,.92,.75)==0.);
    }
    assert(AllRoots>0&&AllFlowers>0);
    // Controlled open field fixture: actual native source dimensions, real
    // planner and signed parents, but intentionally flat dry synthetic terrain.
    // The candidate must add useful roots without changing any prior placement.
    auto M=Metrics();M.HanamiSpringHabitatV8=true;M.GrassSwardTier=3;M.HanamiMeadowV9=true;M.HanamiMeadowIrregular=true;
    A::Site Open;Open.Valid=true;Open.NormalZ=1.;Open.Moisture=.87;Open.Exposure=.85;Open.CanopyPotential=.05;Open.RockPotential=.1;Open.DrainageDistanceM=5.;
    Open.Biome.Active=true;Open.Biome.HanamiFloor=.95;Open.Biome.Grass=1.;
    const auto Sample=[&](double,double){return Open;};const auto Clear=[](const A::Placement&){return true;};
    unsigned AddedOpen=0;for(int Tile=-2;Tile<=2;++Tile){
        A::TilePlan Base;Base.X=Tile;Base.Y=-1;
        for(unsigned I=0;I<16;++I){A::Placement Parent;Parent.Id=UINT64_C(0x341001)+I;Parent.Group=A::Assembly::GroundMass;Parent.Kind=A::Role::Grass;Parent.Interaction=A::Contact::Rooted;Parent.X=Tile*A::TileM+2.+4.*double(I%4);Parent.Y=-A::TileM+2.+4.*double(I/4);Parent.HeelRadiusM=.09;Parent.GroundCanopyLight=.90;Base.Items.push_back(Parent);}
        const std::vector<A::Placement> NoCanopy;
        A::AppendHanamiMeadowV9(Base,UINT64_C(0x6052),Sample,Clear,M,NoCanopy,NoCanopy);
        auto Candidate=Base;A::AppendHanamiMeadowV9Phase(Candidate,UINT64_C(0x6052),Sample,Clear,M,NoCanopy,NoCanopy,true);
        assert(Candidate.Items.size()==Base.Items.size()+Candidate.HanamiV9AdditiveRoots&&std::equal(Base.Items.begin(),Base.Items.end(),Candidate.Items.begin()));
        assert(Candidate.GrassSwardAccepted<=W::HanamiMeadowV9::RootCap&&Candidate.HanamiV9AdditiveRoots<=W::HanamiMeadowEcotone::AdditiveRootCap);
        AddedOpen+=Candidate.HanamiV9AdditiveRoots;
        const auto Closed=[&](double,double){auto H=Open;H.Exposure=.25;return H;};
        auto ClosedTrial=Base;A::AppendHanamiMeadowV9Phase(ClosedTrial,UINT64_C(0x6052),Closed,Clear,M,NoCanopy,NoCanopy,true);assert(ClosedTrial.Items==Base.Items);
        const auto Wet=[&](double,double){auto H=Open;H.Wet=true;H.WaterDepthM=.03;return H;};
        auto WetTrial=Base;A::AppendHanamiMeadowV9Phase(WetTrial,UINT64_C(0x6052),Wet,Clear,M,NoCanopy,NoCanopy,true);assert(WetTrial.Items==Base.Items);
    }
    assert(AddedOpen>0);
    std::printf("HANAMI_ADDITIVE synthetic_open_added=%u actual_field_plan_added=%u native=0 optical=0\n",AddedOpen,AllAdded);
}
