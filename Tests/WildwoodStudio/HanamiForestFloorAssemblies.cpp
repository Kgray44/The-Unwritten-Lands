#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/Verdant/Zephyr/HanamiGroundDeposit.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiForestFloorAssemblies.h"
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
namespace G=W::GroundLife;
int main(){
    unsigned Total=0,ActualTiles=0;
    for(std::uint64_t Seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)}){
        unsigned SeedChildren=0,SeedClusters=0,SeedLeaves=0,SeedWood=0;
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
        W::TerrainRecipe ValleyT=T;ValleyT.ContinuousDryValley=true;W::TerrainField Valley;assert(Valley.Build(ValleyT));
        W::AdaptiveMesh Mesh;W::AdaptivePlan MP;W::PhysicalGroundRelief::Stats Macro;W::ForestHummocks::Stats Hummocks;
        assert(W::BuildStudioAdaptive(Valley,Mesh,MP,W::StudioAdaptiveTriangleBudget,&Macro,nullptr,nullptr,&Hummocks,&Field));assert(Hummocks.Features>0);
        const auto Physical=[&](double X,double Y){W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;
            P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;
            P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
        const auto New=[&](double X,double Y){return Spring.Sample(Valley,X,Y,Physical(X,Y),true);};
        const auto PopulationSeed=Spring.Seed(T.Seed);auto M=Metrics();M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;M.YoshinoLandmarkX=Layout.IslandCrown.X;M.YoshinoLandmarkY=Layout.IslandCrown.Y;
        M.HanamiSpringHabitatV8=true;M.GrassSwardTier=3;M.HanamiMeadowV9=true;M.HanamiMeadowIrregular=true;M.HanamiMeadowEcotone=true;
        auto Trial=M;Trial.HanamiBroadField=true;Trial.HanamiBroadFieldX=Walk.Meadow.X;Trial.HanamiBroadFieldY=Walk.Meadow.Y;

        // Current actual d533 native geometry costs and exact source dimensions.
        auto& MRef=Trial;
 MRef.Scans[4][0]={0.551941,0.613421,0.286804};MRef.HabitatRecoveryLod0[4][0]=517;
 MRef.Scans[4][1]={0.989747,0.893690,0.427695};MRef.HabitatRecoveryLod0[4][1]=1096;
 MRef.Scans[4][2]={0.874326,0.765226,0.349020};MRef.HabitatRecoveryLod0[4][2]=1321;
 MRef.Scans[4][3]={0.572782,0.593278,0.213088};MRef.HabitatRecoveryLod0[4][3]=537;
 MRef.Scans[5][0]={0.317009,0.326559,0.146689};MRef.HabitatRecoveryLod0[5][0]=1553;
 MRef.Scans[5][1]={0.284097,0.275740,0.169263};MRef.HabitatRecoveryLod0[5][1]=1357;
 MRef.Scans[5][2]={0.278791,0.255070,0.142347};MRef.HabitatRecoveryLod0[5][2]=1381;
 MRef.Scans[5][3]={0.215615,0.221378,0.217744};MRef.HabitatRecoveryLod0[5][3]=1172;
 MRef.Scans[5][4]={0.187789,0.201029,0.177722};MRef.HabitatRecoveryLod0[5][4]=676;
 MRef.Scans[5][5]={0.192331,0.202855,0.144636};MRef.HabitatRecoveryLod0[5][5]=775;
 MRef.Scans[5][6]={0.184840,0.162313,0.140427};MRef.HabitatRecoveryLod0[5][6]=599;
 MRef.Scans[5][7]={0.165957,0.189892,0.099895};MRef.HabitatRecoveryLod0[5][7]=520;
 MRef.Scans[5][8]={0.160956,0.158531,0.322546};MRef.HabitatRecoveryLod0[5][8]=255;
 MRef.Scans[5][9]={0.149948,0.134790,0.285663};MRef.HabitatRecoveryLod0[5][9]=256;
 MRef.Scans[5][10]={0.153031,0.128157,0.236256};MRef.HabitatRecoveryLod0[5][10]=256;
 MRef.Scans[5][11]={0.067348,0.073769,0.112453};MRef.HabitatRecoveryLod0[5][11]=79;
 MRef.Scans[5][12]={0.023570,0.034399,0.060208};MRef.HabitatRecoveryLod0[5][12]=28;
 MRef.Scans[5][13]={0.016031,0.029004,0.082389};MRef.HabitatRecoveryLod0[5][13]=40;
 MRef.Scans[5][14]={0.043040,0.088582,0.047827};MRef.HabitatRecoveryLod0[5][14]=32;
 MRef.Scans[5][15]={0.085266,0.074152,0.049451};MRef.HabitatRecoveryLod0[5][15]=62;
 MRef.Scans[5][16]={0.055196,0.068890,0.047075};MRef.HabitatRecoveryLod0[5][16]=60;
 MRef.Scans[14][0]={1.066114,1.333455,1.372436};MRef.HabitatRecoveryLod0[14][0]=7590;
 MRef.Scans[14][1]={0.902158,1.040040,1.224005};MRef.HabitatRecoveryLod0[14][1]=5242;
 MRef.Scans[14][2]={1.435656,1.856804,1.068358};MRef.HabitatRecoveryLod0[14][2]=9234;
 MRef.Scans[14][3]={0.877784,0.892220,0.998859};MRef.HabitatRecoveryLod0[14][3]=5188;
        Trial.HanamiGroundGuildRecovery=true;auto Lush=Trial;Lush.HanamiLushGuild=true;const auto Clear=[](const A::Placement&){return true;};
        for(int Y=3;Y<=5;++Y)for(int X=-3;X<=-1;++X){
          const auto Q=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Lush,true,true,false,true);assert(!Q.Truncated);
          // Native worker and old sync paths use exact whole pre-split structural lists,
          // then the same near-only interaction roster for loose contact planning.
          std::vector<A::Placement> Rocks,DuffPhysical,NearOld,NearPrepared=Q.Items;
          std::vector<G::DriftShelter> Shelters;
          for(const auto& p:Q.Items){
            if(!A::FarLayer(p))NearOld.push_back(p);
            if(p.Group==A::Assembly::Bedrock)Rocks.push_back(p);
            if(p.Interaction==A::Contact::Trunk||p.Interaction==A::Contact::Obstacle)DuffPhysical.push_back(p);
            const unsigned Kind=A::Mature(p.Kind)||A::Young(p.Kind)||p.Kind==A::Role::Root||p.Kind==A::Role::ScanRoot||p.Kind==A::Role::Stump?1u:p.Kind==A::Role::Deadwood||p.Kind==A::Role::ScanDeadfall?2u:p.Kind==A::Role::Moss||p.Kind==A::Role::Stone||p.Kind==A::Role::Cliff?3u:0u;
            if(Kind){const double radius=std::clamp(p.HeelRadiusM,.10,2.);Shelters.push_back({p.Id,Kind,p.X,p.Y,A::FittedLong(p)?p.FootprintYaw:p.Yaw,A::FittedLong(p)?p.HalfLengthM:radius,A::FittedLong(p)?p.HalfWidthM:radius});}
          }
          std::erase_if(NearPrepared,[](const auto& p){return A::FarLayer(p);});assert(NearPrepared==NearOld);
          const auto ClearLitter=[&](double x,double y,double radius){for(const auto& p:NearOld)if(p.Interaction==A::Contact::Obstacle&&std::hypot(x-p.X,y-p.Y)<radius+p.HeelRadiusM)return false;A::Placement loose;loose.X=x;loose.Y=y;loose.HeelRadiusM=radius;for(const auto& r:Rocks)if(A::PhysicalConflict(loose,r))return false;return true;};
          const auto ClearDuff=[&](double x,double y,double radius){if(!ClearLitter(x,y,radius))return false;A::Placement loose;loose.X=x;loose.Y=y;loose.HeelRadiusM=radius;for(const auto& r:DuffPhysical)if(A::PhysicalConflict(loose,r))return false;return true;};
          const auto original=G::PrepareLitter(PopulationSeed,X,Y,false,true,true,New,ClearLitter,Shelters,ClearDuff).Items;
          auto items=original,repeat=original;auto shuffled=Shelters;std::reverse(shuffled.begin(),shuffled.end());
          const auto stats=G::Assemblies::Append(PopulationSeed,X,Y,New,ClearDuff,Shelters,items);
          const auto again=G::Assemblies::Append(PopulationSeed,X,Y,New,ClearDuff,shuffled,repeat);
          assert(items==repeat&&stats.Children==again.Children&&std::equal(original.begin(),original.end(),items.begin()));
          assert(items.size()==original.size()+stats.Children&&stats.Children<=G::Assemblies::TileCap&&stats.Clusters<=G::Assemblies::ClusterCap&&stats.Children==stats.Leaf+stats.Wood);
          std::set<std::uint64_t> ids;std::map<std::uint64_t,unsigned> clusters;
          for(const auto& v:items)assert(ids.insert(v.Id).second);
          for(std::size_t i=original.size();i<items.size();++i){
              const auto& v=items[i];const auto h=New(v.X,v.Y);assert(G::Assemblies::Suitable(h)&&v.Z==h.HeightM&&v.NX==h.NormalX&&v.NY==h.NormalY&&v.NZ==h.NormalZ);
              assert(std::any_of(Shelters.begin(),Shelters.end(),[&](const auto& p){return p.Id==v.DriftParent&&p.Kind==v.DriftKind;}));assert(++clusters[v.DriftCluster]<=G::Assemblies::MembersPerCluster);
          }
          assert(clusters.size()==stats.Clusters);
          SeedChildren+=stats.Children;SeedClusters+=stats.Clusters;SeedLeaves+=stats.Leaf;SeedWood+=stats.Wood;++ActualTiles;
        }
        std::fprintf(stderr,"HANAMI_APRON_SOURCE seed=%llu children=%u clusters=%u leaf=%u wood=%u native=0 optical=0\n",static_cast<unsigned long long>(Seed),SeedChildren,SeedClusters,SeedLeaves,SeedWood);
        assert(SeedChildren>0&&SeedClusters>0&&SeedLeaves>=4*SeedClusters&&SeedWood>=SeedClusters);Total+=SeedChildren;
    }
    const auto Plane=[](double x,double y){A::Site s;s.Valid=true;s.HeightM=.03*x+.02*y;s.NormalX=-.03/std::sqrt(1.0013);s.NormalY=-.02/std::sqrt(1.0013);s.NormalZ=1./std::sqrt(1.0013);s.Slope=std::sqrt(.0013);s.CanopyPotential=.88;s.Moisture=.55;s.Exposure=.25;s.Biome.Active=true;s.Biome.HanamiFloor=.8;s.Biome.Grass=.25;return s;};
    const auto ClearAll=[](double,double,double){return true;};
    const auto RejectAll=[](double,double,double){return false;};
    const std::vector<G::DriftShelter> Synthetic={{1,1,3.,4.,.4,.4,.3},{2,2,8.,9.,.3,1.4,.3},{3,3,12.,11.,.2,.6,.4}};
    std::vector<G::Litter> mixed,empty;const auto p=G::Assemblies::Append(583,0,0,Plane,ClearAll,Synthetic,mixed);
    assert(p.Clusters>=2&&p.Children>=16&&p.Leaf>=8&&p.Wood>=2);
    assert(G::Assemblies::Append(583,0,0,Plane,RejectAll,Synthetic,empty).Children==0&&empty.empty());
    assert(ActualTiles==18&&Total>0);
}
