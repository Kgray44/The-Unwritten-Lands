#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/Verdant/Zephyr/HanamiGroundDeposit.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiHorizonEcology.h"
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
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiTravelGrassPlan.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiWideHabitatReadback.h"
int main(){
    namespace G=W::HanamiHorizonEcology;
    unsigned TotalRoots=0,TotalBroad=0,TotalHorizon=0;
    for(std::uint64_t Seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)}){
        W::TerrainRecipe T;T.Seed=Seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
        W::TerrainField Historical,Field;assert(Historical.Build(T));T.ContinuousDryValley=true;T.NaturalInletBanks=true;assert(Field.Build(T));const auto& Layout=Field.GetRosewaterLayout();
        const auto Source=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};
        const auto Walk=W::Rosewater::FindWalk(Layout,Source);assert(Walk.Found&&Walk.MeadowFound);
        const auto Pt=[](const W::Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};
        H::RegionAnchors R;R.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
        R.IslandCrown=Pt(Layout.IslandCrown);R.Ridge=Pt(Layout.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));
        const auto Outlet=Layout.Local(Layout.OutletSill.X,Layout.OutletSill.Y);
        for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto Pnt=Layout.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(Pnt.X,Pnt.Y);if(H::Dry(Q)){R.OutletBank={Pnt.X,Pnt.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
        const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,Layout,Source);
        std::printf("HORIZON_RECIPE seed=%llu valley=%d found=%d name=%s region_count=%llu approach=%.6f,%.6f grove=%.6f,%.6f bank=%.6f,%.6f meadow=%.6f,%.6f island=%d ridge=%d outlet=%d\n",static_cast<unsigned long long>(Seed),1,int(bool(Recipe)),Recipe?Recipe->Name.c_str():"none",Recipe?static_cast<unsigned long long>(Recipe->Size):0ull,Walk.Approach.X,Walk.Approach.Y,Walk.Grove.X,Walk.Grove.Y,Walk.Bank.X,Walk.Bank.Y,Walk.Meadow.X,Walk.Meadow.Y,int(R.ActualIslandDry),int(R.ActualRidgeDry),int(R.ActualOutletDry));std::fflush(stdout);
        assert(Recipe&&Recipe->Name=="rosewater-hollow-v7");
        W::BiomePopulation::Frozen Spring;assert(Spring.Begin(*Recipe,T,H::YoshinoLineage,true));
        W::AdaptiveMesh Mesh;W::AdaptivePlan MP;W::PhysicalGroundRelief::Stats Macro;W::ForestHummocks::Stats Hummocks;
        // Production MeadowRelief requires the signed ground owner and macro stats.
        assert(W::BuildStudioAdaptive(Field,Mesh,MP,W::StudioAdaptiveTriangleBudget,&Macro,nullptr,nullptr,&Hummocks,&Historical,true));
        assert(Hummocks.MeadowFeatures>0&&Hummocks.MeadowNamed.Admitted>0&&Hummocks.MeadowGlobal.Admitted==Hummocks.MeadowFeatures);
        std::printf("ACTUAL_TRAVEL_PHYSICAL_MEADOW features=%zu named=%zu\n",Hummocks.MeadowFeatures,Hummocks.MeadowNamed.Admitted);std::fflush(stdout);
        const auto Physical=[&](double X,double Y){W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;
            P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;
            P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
        const auto New=[&](double X,double Y){return Spring.Sample(Field,X,Y,Physical(X,Y),true);};
        const auto PopulationSeed=Spring.Seed(T.Seed);auto M=Metrics();M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;M.YoshinoLandmarkX=Layout.IslandCrown.X;M.YoshinoLandmarkY=Layout.IslandCrown.Y;
        M.HanamiSpringHabitatV8=true;M.GrassSwardTier=3;M.HanamiMeadowV9=true;M.HanamiMeadowIrregular=true;M.HanamiMeadowEcotone=true;

        namespace S=W::HanamiTravelGrassStock;namespace Q=W::HanamiTravelGrassPlan;
        const auto Clear=[](const A::Placement&){return true;};
        M.HanamiBroadField=false;
        S::Roster Previous;
        S::LeaseBook Book;
        for(const auto& Focus:{Walk.Bank,Walk.Meadow}){
            const int CX=int(std::floor(Focus.X/16.)),CY=int(std::floor(Focus.Y/16.));
            std::vector<S::Key> Keys;for(int Y=CY-1;Y<=CY+1;++Y)for(int X=CX-1;X<=CX+1;++X)if(std::abs(X)<16&&std::abs(Y)<16)Keys.push_back({X,Y,S::Role::Broad});
            const std::vector<A::Placement> Empty;std::vector<G::Chunk> Rank;
            for(int Y=CY-7;Y<=CY+7;++Y)for(int X=CX-7;X<=CX+7;++X){const S::Key K{X,Y,S::Role::Horizon};if(std::abs(X)>=16||std::abs(Y)>=16||!S::Range(K,Focus.X,Focus.Y,false))continue;const auto R0=G::Rank(PopulationSeed,X,Y,New,M,Empty,Empty);if(R0.Score>0.)Rank.push_back(R0);}
            std::sort(Rank.begin(),Rank.end(),[](const auto& L,const auto& R){return L.Score!=R.Score?L.Score>R.Score:L.Id<R.Id;});
            // Bounded actual source terrain subset; native owner may request
            // up to 48 ranked sources, not claimed exercised by this fixture.
            for(std::size_t I=0;I<std::min<std::size_t>(Rank.size(),12);++I)Keys.push_back({Rank[I].X,Rank[I].Y,S::Role::Horizon});
            std::vector<S::ReadyPlan> Ready;
            int BroadPositive=0,HorizonPositive=0;unsigned AllRoots=0;double Projection=0.;
            for(const auto& K:Keys){
                const auto Near=A::PlanTile(PopulationSeed,K.X,K.Y,New,Clear,&M,true,true,false,true);
                const auto Baseline=Near.Items;auto MC=M;MC.HorizonCaptureHalo=true;
                const auto Crown=A::PlanTile(PopulationSeed,K.X,K.Y,New,Clear,&MC,false,true,true,true);
                assert(!Near.Truncated&&!Crown.Truncated);
                const auto Extra=Q::Build(K.Layer,Near,PopulationSeed,New,Clear,M,Crown.HorizonCrownHalo,Crown.HorizonMidstoryHalo,{G::MaxRootsPerChunk,G::MaxRootsPerChunk*G::SourceTriangleCeiling},true,true);
                assert(!Extra.Truncated&&Near.Items==Baseline);
                if(Extra.Items.empty())continue;
                const bool Broad=K.Layer==S::Role::Broad;BroadPositive+=int(Broad);HorizonPositive+=int(!Broad);
                std::set<std::uint64_t> Ids;for(const auto& P0:Baseline)Ids.insert(P0.Id);
                std::uint64_t Digest=0;for(const auto& P0:Extra.Items){assert(Ids.insert(P0.Id).second&&P0.Scale==1.&&P0.Kind==A::Role::Grass&&P0.Interaction==A::Contact::Rooted);const auto Site=New(P0.X,P0.Y);assert(Site.Valid&&!Site.Wet&&!Site.Channel&&Site.WaterDepthM<=.001&&std::abs(Site.HeightM-P0.Z-P0.EmbedM)<.0001);Digest=A::Mix(Digest^P0.Id);}
                S::ReadyPlan P0;P0.Tile=K;P0.CanonicalGeneration=A::Mix(A::Key(K.X,K.Y,Seed,0x331182ull));P0.PlanDigest=Digest;
                P0.Stock={Broad?Extra.HanamiFieldRoots:Extra.HorizonRoots,Broad?Extra.HanamiFieldNearTriangles:0u,Broad?Extra.HanamiFieldTallTriangles:Extra.HorizonTriangles,Broad?Extra.HanamiFieldPatches:0u};
                P0.HabitatScore=Broad?Extra.HanamiFieldEligibleM2:1.;P0.CompleteCanonical=P0.CompleteCrownHalo=P0.PhysicalSample=P0.SupplementOnly=true;
                assert(S::Good(P0));Ready.push_back(P0);AllRoots+=P0.Stock.Roots;Projection+=Extra.HanamiFieldSourceProjectionM2;
            }
            const auto Current=S::Select(Ready,Focus.X,Focus.Y,Previous);assert(Current.Valid);
            S::Ledger L;for(const auto& Pair:Current.Desired){assert(S::Spend(L,Pair.second));assert(S::Range(Pair.first,Focus.X,Focus.Y,Previous.count(Pair.first)!=0));}
            assert(L.Roots<=G::ExistingRootBudget&&L.TallTriangles<=G::ExistingTallBudget);
            unsigned Retired=0,Committed=0;
            for(unsigned Stage=0;Stage<2*(S::BroadTiles+S::HorizonTiles)+2;++Stage){const auto Op=Book.Next(Current);if(Op.Kind==S::Operation::None)break;
                if(Op.Kind==S::Operation::Retire){assert(!Book.CompleteRetirement(Op.Plan,false));assert(Book.CompleteRetirement(Op.Plan,true));++Retired;}
                else{assert(!Book.CompleteBuild(Op.Plan,Current,false));assert(Book.CompleteBuild(Op.Plan,Current,true));++Committed;}}
            assert(Book.Resident().size()==Current.Desired.size());for(const auto& P0:Current.Desired)assert(S::Same(P0.second,Book.Resident().at(P0.first)));
            std::printf("ACTUAL_TRAVEL_TERRAIN seed=%llx focus=%.5f,%.5f broad_positive=%d horizon_positive=%d all_candidate_roots=%u selected_roots=%u selected_near_tri=%u selected_tall_tri=%u retired=%u committed=%u source_projection_sum=%.6f native=0 optical=0\n",static_cast<unsigned long long>(Seed),Focus.X,Focus.Y,BroadPositive,HorizonPositive,AllRoots,L.Roots,L.NearTriangles,L.TallTriangles,Retired,Committed,Projection);std::fflush(stdout);
            TotalRoots+=L.Roots;TotalBroad+=L.BroadCount;TotalHorizon+=L.HorizonCount;Previous=Current.Desired;
        }
    }
    assert(TotalRoots>0&&TotalBroad>0&&TotalHorizon>0);std::puts("ACTUAL_PORTABLE_TRAVEL_GRASS_TERRAIN_AND_STOCK_PASS_NO_NATIVE");
}
