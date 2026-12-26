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
namespace BudgetProof=W::HanamiBroadField;
static_assert(BudgetProof::NativeBudget(320+512+640,512,640,320,512,true,1600000,90000,3));
static_assert(!BudgetProof::NativeBudget(321+512+640,512,640,320,512,true,1600000,90000,3));
static_assert(!BudgetProof::NativeBudget(320+513+640,513,640,320,512,true,1600000,90000,3));
static_assert(!BudgetProof::NativeBudget(320+512+641,512,641,320,512,true,1600000,90000,3));
static_assert(!BudgetProof::NativeBudget(320+512+640,512,640,320,512,false,1600000,90000,3));
static_assert(!BudgetProof::NativeBudget(320+512+640,512,640,320,512,true,1600001,90000,3));
static_assert(!BudgetProof::NativeBudget(320+512+640,512,640,320,512,true,1600000,90001,3));
static_assert(!BudgetProof::NativeBudget(320+512+640,512,640,320,512,true,1600000,90000,4));
static_assert(BudgetProof::NativeBudget(832,512,0,320,512,false,0,0,0));
static_assert(!BudgetProof::NativeBudget(833,512,0,320,512,false,0,0,0));
static_assert(!BudgetProof::NativeBudget(832,512,0,320,512,false,1,0,0));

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
    namespace B=W::HanamiBroadField;namespace G=W::HanamiGroundGuildRecovery;
    unsigned Total=0;
    for(std::uint64_t Seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)}){
        W::TerrainRecipe T;T.Seed=Seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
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
        const auto Physical=[&](double X,double Y){W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;
            P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;
            P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
        const auto New=[&](double X,double Y){return Spring.Sample(Field,X,Y,Physical(X,Y),true);};
        const auto PopulationSeed=Spring.Seed(T.Seed);auto M=Metrics();M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;M.YoshinoLandmarkX=Layout.IslandCrown.X;M.YoshinoLandmarkY=Layout.IslandCrown.Y;
        M.HanamiSpringHabitatV8=true;M.GrassSwardTier=3;M.HanamiMeadowV9=true;M.HanamiMeadowIrregular=true;M.HanamiMeadowEcotone=true;
        auto Trial=M;Trial.HanamiBroadField=true;Trial.HanamiBroadFieldX=Walk.Meadow.X;Trial.HanamiBroadFieldY=Walk.Meadow.Y;

        // Portable fixture uses historical source dimensions and raw authored
        // grass triangles; actual native LOD0 cost is verified independently.
        for(const auto& S:B::Sources)Trial.HabitatRecoveryLod0[unsigned(A::Role::Grass)][S.Variant]=S.Triangles;
        const A::ScanDimensions Shrubs[]={{1.066114,1.333455,1.372436},{.902158,1.040040,1.224005},{1.435656,1.856804,1.068358},{.877784,.892220,.998859}};
        constexpr unsigned ShrubCosts[]={7590,5242,9234,5188};
        for(unsigned I=0;I<4;++I){Trial.Scans[unsigned(A::Role::ShrubMiddle)][I]=Shrubs[I];Trial.HabitatRecoveryLod0[unsigned(A::Role::ShrubMiddle)][I]=ShrubCosts[I];}
        // Preserve the same entire baseline palette before opt-in. Native fern
        // cost is not available in this historical fixture and stays zero.
        auto Control=Trial;Trial.HanamiGroundGuildRecovery=true;
        const auto Clear=[](const A::Placement&){return true;};
        std::array<unsigned,3> Guilds{};unsigned Triangles=0,Eligible=0;
        for(int Y=3;Y<=5;++Y)for(int X=-3;X<=-1;++X){
            auto P=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Control,true,true,false,true);
            const auto Q=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,true,true,false,true);
            const auto Repeat=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,true,true,false,true);
            assert(Q.Items==Repeat.Items&&Q.Items.size()==P.Items.size()+Q.HabitatRecoveryRoots);
            assert(Q.GrassSwardAccepted==P.GrassSwardAccepted&&Q.HanamiFieldRoots==P.HanamiFieldRoots);
            assert(Q.HabitatRecoveryRoots<=G::RootCap&&Q.HabitatRecoveryTriangles<=G::TriangleCap);
            assert(Q.Items.size()-Q.GrassSwardAccepted-Q.HanamiFieldRoots<=A::TileBudget);
            for(const auto& Old:P.Items)assert(std::find(Q.Items.begin(),Q.Items.end(),Old)!=Q.Items.end());
            for(const auto& V:Q.Items)if(V.HabitatRecoveryTriangles){
                const auto S=New(V.X,V.Y);
                assert(A::Owns(V,X,Y)&&!S.Wet&&!S.Channel&&S.Slope<=.48&&S.NormalZ>=.90&&V.Scale==1.);
                assert((V.Kind==A::Role::Grass&&V.GroundCanopyLight>=.58)||(V.Kind==A::Role::ShrubMiddle&&S.Moisture>=.37));
                for(const auto& Old:Q.Items)if(Old.Id!=V.Id)assert(!A::PhysicalConflict(V,Old));
            }
            for(unsigned I=0;I<3;++I)Guilds[I]+=Q.HabitatRecoveryGuilds[I];
            Total+=Q.HabitatRecoveryRoots;Triangles+=Q.HabitatRecoveryTriangles;Eligible+=Q.HabitatRecoveryEligible;
        }
        std::printf("GUILD mapped_seed=%llu eligible=%u grass=%u fern_unmeasured=%u shrub=%u triangles=%u native=0\n",static_cast<unsigned long long>(Seed),Eligible,Guilds[0],Guilds[1],Guilds[2],Triangles);std::fflush(stdout);
    }
    A::Site Habitat;Habitat.Valid=true;Habitat.NormalZ=1.;Habitat.Moisture=.68;Habitat.Exposure=.70;Habitat.RockPotential=.15;Habitat.DrainageDistanceM=5.;Habitat.Biome.Active=true;Habitat.Biome.Grass=Habitat.Biome.Fern=Habitat.Biome.Shrub=1.;
    const auto Open=G::Respond(Habitat,.95,.90,.95),Shade=G::Respond(Habitat,.25,.90,.95),Edge=G::Respond(Habitat,.55,.90,.95);
    assert(Open.Grass>0.&&Open.Fern==0.&&Open.Shrub==0.);
    assert(Shade.Grass==0.&&Shade.Fern>0.&&Edge.Shrub>Shade.Shrub);
    Habitat.Wet=true;assert(G::Respond(Habitat,.95,.90,.95).Grass==0.);Habitat.Wet=false;Habitat.RockPotential=.8;assert(G::Respond(Habitat,.25,.90,.95).Fern==0.);
    assert(Total>0);
}
