#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/Verdant/Zephyr/HanamiGroundDeposit.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiHorizonEcology.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiHorizonDenseInfill.h"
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
    namespace G=W::HanamiHorizonEcology;
    unsigned NativeMapRoots=0,ValleyRoots=0,AllInfill=0;
    namespace I=W::HanamiHorizonDenseInfill;
    for(bool Valley:{true})for(std::uint64_t Seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)}){
        W::TerrainRecipe T;T.Seed=Seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
        W::TerrainField Historical,Field;assert(Historical.Build(T));T.ContinuousDryValley=Valley;assert(Field.Build(T));const auto& Layout=Field.GetRosewaterLayout();
        const auto Source=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};
        const auto Walk=W::Rosewater::FindWalk(Layout,Source);assert(Walk.Found&&Walk.MeadowFound);
        const auto Pt=[](const W::Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};
        H::RegionAnchors R;R.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
        R.IslandCrown=Pt(Layout.IslandCrown);R.Ridge=Pt(Layout.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));
        const auto Outlet=Layout.Local(Layout.OutletSill.X,Layout.OutletSill.Y);
        for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto Pnt=Layout.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(Pnt.X,Pnt.Y);if(H::Dry(Q)){R.OutletBank={Pnt.X,Pnt.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
        const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,Layout,Source);
        std::printf("HORIZON_RECIPE seed=%llu valley=%d found=%d name=%s region_count=%llu approach=%.6f,%.6f grove=%.6f,%.6f bank=%.6f,%.6f meadow=%.6f,%.6f island=%d ridge=%d outlet=%d\n",static_cast<unsigned long long>(Seed),int(Valley),int(bool(Recipe)),Recipe?Recipe->Name.c_str():"none",Recipe?static_cast<unsigned long long>(Recipe->Size):0ull,Walk.Approach.X,Walk.Approach.Y,Walk.Grove.X,Walk.Grove.Y,Walk.Bank.X,Walk.Bank.Y,Walk.Meadow.X,Walk.Meadow.Y,int(R.ActualIslandDry),int(R.ActualRidgeDry),int(R.ActualOutletDry));std::fflush(stdout);
        assert(Recipe&&Recipe->Name=="rosewater-hollow-v7");
        W::BiomePopulation::Frozen Spring;assert(Spring.Begin(*Recipe,T,H::YoshinoLineage,true));
        W::AdaptiveMesh Mesh;W::AdaptivePlan MP;assert(W::BuildStudioAdaptive(Field,Mesh,MP,W::StudioAdaptiveTriangleBudget,nullptr,nullptr,nullptr,nullptr,Valley?&Historical:nullptr));
        const auto Physical=[&](double X,double Y){W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;
            P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;
            P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
        const auto New=[&](double X,double Y){return Spring.Sample(Field,X,Y,Physical(X,Y),true);};
        const auto PopulationSeed=Spring.Seed(T.Seed);auto M=Metrics();M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;M.YoshinoLandmarkX=Layout.IslandCrown.X;M.YoshinoLandmarkY=Layout.IslandCrown.Y;
        M.HanamiSpringHabitatV8=true;M.GrassSwardTier=3;M.HanamiMeadowV9=true;M.HanamiMeadowIrregular=true;M.HanamiMeadowEcotone=true;
        auto Trial=M;Trial.HanamiBroadField=true;Trial.HanamiBroadFieldX=Walk.Meadow.X;Trial.HanamiBroadFieldY=Walk.Meadow.Y;

        const auto Clear=[](const A::Placement&){return true;};
        const int CX=int(std::floor(Walk.Meadow.X/16.)),CY=int(std::floor(Walk.Meadow.Y/16.));
        const std::pair<int,int> Offsets[]={{-4,-4},{-4,-2},{-4,0},{-4,2},{-4,4},{-2,4},{0,4},{2,4},{4,4},{4,2},{4,0},{4,-2},{4,-4},{2,-4},{0,-4},{-2,-4}};
        std::vector<std::pair<int,int>> Selected(std::begin(Offsets),std::end(Offsets));
        unsigned SourceBroadRoots=3000,SourceBroadTall=240000;
        if(Valley){
            SourceBroadRoots=SourceBroadTall=0;
            for(int Y=CY-1;Y<=CY+1;++Y)for(int X=CX-1;X<=CX+1;++X){
                const auto Broad=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,true,true,false,true);
                assert(!Broad.Truncated);SourceBroadRoots+=Broad.HanamiFieldRoots;SourceBroadTall+=Broad.HanamiFieldTallTriangles;
            }
            std::vector<G::Chunk> Ranks;const std::vector<A::Placement> Empty;
            for(int Y=CY-7;Y<=CY+7;++Y)for(int X=CX-7;X<=CX+7;++X){
                if(std::abs(X)>=16||std::abs(Y)>=16||std::max(std::abs(X-CX),std::abs(Y-CY))<3)continue;
                const auto Rank=G::Rank(PopulationSeed,X,Y,New,Trial,Empty,Empty);if(Rank.Score>0.)Ranks.push_back(Rank);
            }
            const auto Ranked=G::Select(std::move(Ranks),Walk.Meadow.X,Walk.Meadow.Y,G::Residual(SourceBroadRoots,SourceBroadTall));
            Selected.clear();for(const auto& R0:Ranked)Selected.emplace_back(R0.X-CX,R0.Y-CY);
            Trial.HorizonCaptureHalo=true;
        }
        std::vector<G::Plan> All;const auto Limit=G::Residual(SourceBroadRoots,SourceBroadTall);G::Budget Remaining=Limit;
        const unsigned PerChunk=Selected.empty()?0u:std::min({G::MaxRootsPerChunk,Limit.Roots/unsigned(Selected.size()),Limit.Triangles/(unsigned(Selected.size())*G::SourceTriangleCeiling)});
        const G::Budget Fixed{PerChunk,PerChunk*G::SourceTriangleCeiling};
        unsigned Ranked=0,Open=0,Edge=0,Existing=0,Extra=0,RejectedSeat=0,RejectedConflict=0,Added=0,InfillCost=0,InfillPatches=0,InfillEligible=0;double Projection=0.,BaseProjection=0.;
        for(const auto& Offset:Selected){
            const int X=CX+Offset.first,Y=CY+Offset.second;
            const auto Far=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,true,true,true,true);
            std::vector<A::Placement> Crowns,Midstory;
            if(Valley){Crowns=Far.HorizonCrownHalo;Midstory=Far.HorizonMidstoryHalo;}else for(const auto& T0:Far.Items)if(A::Mature(T0.Kind))Crowns.push_back(T0);else if(T0.Group==A::Assembly::Midstory)Midstory.push_back(T0);
            const auto Rank=G::Rank(PopulationSeed,X,Y,New,Trial,Crowns,Midstory);
            if(Rank.Score<=0.)continue;++Ranked;
            auto Near=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,true,true,false,true);
            const auto Frozen=Near.Items;
            const auto Plan=G::Build(Rank,PopulationSeed,Valley?Fixed:Remaining,New,Clear,Trial,Near,Crowns,Midstory,!Valley,Valley);
            const auto Other=G::Build(Rank,PopulationSeed,Valley?Fixed:Remaining,New,Clear,Trial,Near,Crowns,Midstory,!Valley,Valley);
            auto Dense=Plan;auto DenseAgain=Plan;
            const auto Infill=I::Append(Dense,PopulationSeed,Fixed,New,Clear,Trial,Near,Crowns,Midstory);
            const auto Again=I::Append(DenseAgain,PopulationSeed,Fixed,New,Clear,Trial,Near,Crowns,Midstory);
            assert(Infill.Added==Again.Added&&Dense.RootCost==DenseAgain.RootCost&&Dense.TriangleCost==DenseAgain.TriangleCost);
            assert(Dense.RootCost==Plan.RootCost+Infill.Added&&Dense.TriangleCost==Plan.TriangleCost+Infill.SourceTriangles);
            for(std::size_t J=0;J<Plan.Roots.size();++J)assert(Dense.Roots[J].Place==Plan.Roots[J].Place);
            for(std::size_t J=0;J<Dense.Roots.size();++J)assert(Dense.Roots[J].Place==DenseAgain.Roots[J].Place);
            for(std::size_t J=Plan.Roots.size();J<Dense.Roots.size();++J){
                const auto& Q=Dense.Roots[J].Place;assert(Q.Scale==1.&&Dense.Roots[J].Supplemental&&A::Owns(Q,X,Y));
                const auto Bed=std::pair(int(std::floor(Q.X/I::PatchPitchM)),int(std::floor(Q.Y/I::PatchPitchM)));
                assert(std::any_of(Plan.Roots.begin(),Plan.Roots.end(),[&](const G::Root& R0){return R0.Supplemental&&std::pair(int(std::floor(R0.Place.X/I::PatchPitchM)),int(std::floor(R0.Place.Y/I::PatchPitchM)))==Bed;}));
                for(const auto& R0:Near.Items)assert(!I::RootConflict(Q,R0));
                for(const auto& R0:Dense.Roots)if(R0.Place.Id!=Q.Id)assert(!I::RootConflict(Q,R0.Place));
                const auto H0=New(Q.X,Q.Y);assert(!H0.Wet&&!H0.Channel&&H0.WaterDepthM<=.001&&H0.Slope<=.50);
            }
            assert(Dense.RootCost<=Fixed.Roots&&Dense.TriangleCost<=Fixed.Triangles);
            Added+=Infill.Added;InfillCost+=Infill.SourceTriangles;InfillPatches+=Infill.Patches;InfillEligible+=Infill.Eligible;Projection+=Dense.SourceProjectionM2;BaseProjection+=Plan.SourceProjectionM2;

            assert(Other.RootCost==Plan.RootCost&&Other.TriangleCost==Plan.TriangleCost);
            for(std::size_t I=0;I<Plan.Roots.size();++I)assert(Plan.Roots[I].Place==Other.Roots[I].Place&&Plan.Roots[I].Supplemental==Other.Roots[I].Supplemental);
            assert(G::AppendNear(Plan,Frozen,Near));assert(Near.Items.size()==Frozen.size()+Plan.RootCost-Plan.ExistingRoots);
            for(const auto& P:Frozen)assert(std::find(Near.Items.begin(),Near.Items.end(),P)!=Near.Items.end());
            for(const auto& V:Plan.Roots){assert(G::Contains(Plan,V.Place.Id));assert(std::count(Near.Items.begin(),Near.Items.end(),V.Place)==1);const auto LocalSite=New(V.Place.X,V.Place.Y);assert(!LocalSite.Wet&&!LocalSite.Channel&&LocalSite.WaterDepthM<=.001&&V.Place.Scale==1.);}
            Open+=Plan.OpenRoots;Edge+=Plan.EdgeRoots;Existing+=Plan.ExistingRoots;Extra+=Plan.RootCost-Plan.ExistingRoots;RejectedSeat+=Plan.RejectSeat;RejectedConflict+=Plan.RejectConflict;
            Remaining.Roots-=Dense.RootCost;Remaining.Triangles-=Dense.TriangleCost;All.push_back(std::move(Dense));
        }
        assert(G::GlobalBudget(All,Limit));if(Valley)ValleyRoots+=Existing+Extra;else NativeMapRoots+=Existing+Extra;AllInfill+=Added;
        assert(Added>0&&Projection>BaseProjection&&Existing+Extra==(Seed==UINT64_C(0x48414e414d493031)?508u:413u));
        std::printf("HORIZON_DENSE_INFILL seed=%llu base=%u added=%u total=%u patch_cells=%u eligible=%u cost_added=%u base_projection=%.6f total_projection=%.6f source_only=1 native=0 optical=0\n",static_cast<unsigned long long>(Seed),Existing+Extra,Added,Existing+Extra+Added,InfillPatches,InfillEligible,InfillCost,BaseProjection,Projection);std::fflush(stdout);
        std::printf("HORIZON source_map_seed=%llu valley=%d ranked=%u existing=%u extra=%u open=%u edge=%u triangles=%u reject_seat=%u reject_conflict=%u native=0 optical=0\n",static_cast<unsigned long long>(Seed),int(Valley),Ranked,Existing,Extra,Open,Edge,Limit.Triangles-Remaining.Triangles,RejectedSeat,RejectedConflict);std::fflush(stdout);
    }
    A::Site Site;Site.Valid=true;Site.NormalZ=1.;Site.Moisture=.65;Site.Exposure=.85;Site.RockPotential=.1;Site.DrainageDistanceM=5.;Site.Biome.Active=true;Site.Biome.Grass=1.;
    assert(G::Habitat(Site,.95,.9,.9,false).Open>0.);
    assert(G::Habitat(Site,.35,.9,.9,true).Total()==0.);
    assert(G::Habitat(Site,.62,.9,.9,true).Edge>0.&&G::Habitat(Site,.62,.9,.9,false).Total()==0.);
    Site.Wet=true;assert(G::Habitat(Site,.95,.9,.9,false).Total()==0.);Site.Wet=false;Site.RockPotential=.8;assert(G::Habitat(Site,.95,.9,.9,false).Total()==0.);
    G::Handoff Handoff;assert(G::Commit(Handoff,G::Owner::None,G::Owner::Far,0,true,true,true,false));
    assert(!G::Commit(Handoff,G::Owner::Far,G::Owner::Near,1,true,true,true,false));
    assert(G::Commit(Handoff,G::Owner::Far,G::Owner::Near,1,true,true,true,true));
    assert(!G::Commit(Handoff,G::Owner::Near,G::Owner::Far,1,true,true,true,false));
    assert(G::Commit(Handoff,G::Owner::Near,G::Owner::Far,2,true,true,true,false));
    assert(G::NativeSource(8,255,.322546)&&!G::NativeSource(8,256,.322546)&&!G::NativeSource(8,255,.5));
    assert(NativeMapRoots==0&&ValleyRoots==921&&AllInfill>0);
}
