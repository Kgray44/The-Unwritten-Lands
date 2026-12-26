#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioMixedRoutePhysicalPlan.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRouteSampleMemo.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <tuple>
#include <chrono>
namespace W=WildwoodStudio;namespace H=Unwritten::Hanami;namespace A=W::ForestArt;
namespace MR=W::MixedRoutePhysical;namespace MW=W::MixedWalk;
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
static bool DEqual(const MW::Diagnostics& a,const MW::Diagnostics& b){
 return a.DryNodes==b.DryNodes&&a.OakStarts==b.OakStarts&&a.Components==b.Components&&a.LargestComponent==b.LargestComponent&&a.Attempts==b.Attempts&&a.NoPath==b.NoPath&&a.Found==b.Found&&a.EdgeTests==b.EdgeTests&&a.EdgeRejected==b.EdgeRejected&&a.LongestGeodesicM==b.LongestGeodesicM&&a.GridStepM==b.GridStepM;
}
static void Test(std::uint64_t Seed,bool CandidateValley,bool RecipeOnly=false){
        W::TerrainRecipe T;T.Seed=Seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
        W::TerrainField HistoricalTopology;assert(HistoricalTopology.Build(T));T.ContinuousDryValley=CandidateValley;
        W::TerrainField Field;assert(Field.Build(T));const auto& Layout=Field.GetRosewaterLayout();
        const auto Source=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};
        const auto Walk=W::Rosewater::FindWalk(Layout,Source);assert(Walk.Found&&Walk.MeadowFound);
        const auto Pt=[](const W::Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};
        H::RegionAnchors R;R.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
        R.IslandCrown=Pt(Layout.IslandCrown);R.Ridge=Pt(Layout.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));
        const auto Outlet=Layout.Local(Layout.OutletSill.X,Layout.OutletSill.Y);
        for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto Pnt=Layout.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(Pnt.X,Pnt.Y);if(H::Dry(Q)){R.OutletBank={Pnt.X,Pnt.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
        const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,Layout,Source);
        std::printf("HANAMI_LANDSCAPE_RECIPE_PREFLIGHT seed=%llx valley=%d found=%d name=%s approach=%.6f,%.6f grove=%.6f,%.6f bank=%.6f,%.6f meadow=%.6f,%.6f island=%d ridge=%d outlet=%d\n",static_cast<unsigned long long>(Seed),int(CandidateValley),int(bool(Recipe)),Recipe?Recipe->Name.c_str():"none",Walk.Approach.X,Walk.Approach.Y,Walk.Grove.X,Walk.Grove.Y,Walk.Bank.X,Walk.Bank.Y,Walk.Meadow.X,Walk.Meadow.Y,int(R.ActualIslandDry),int(R.ActualRidgeDry),int(R.ActualOutletDry));
        if(!Recipe){
            const auto V1=H::AuthorRosewaterMap(T,R,Source);
            const auto V2=H::AuthorRosewaterWholeMap(T,R,Layout,Source);
            const auto V3=H::AuthorRosewaterBloomCatchment(T,R,Layout,Source);
            const auto V4=H::AuthorRosewaterRootedSignature(T,R,Layout,Source);
            std::printf("HANAMI_LANDSCAPE_RECIPE_STAGE v1=%d v2=%d v3=%d v4=%d\n",int(bool(V1)),int(bool(V2)),int(bool(V3)),int(bool(V4)));
            if(V2)for(std::size_t I=0;I<V2->Size;++I){
                const auto& Q=V2->Regions[I];std::printf("HANAMI_LANDSCAPE_RECIPE_DISTRICT stage=2 region=%s center=%.6f,%.6f outer=%.6f island_distance=%.6f\n",Q.Name.c_str(),Q.X,Q.Y,Q.OuterM,std::hypot(Q.X-R.IslandCrown.X,Q.Y-R.IslandCrown.Y));}
            if(V3)for(std::size_t I=0;I<V3->Size;++I){
                const auto& Q=V3->Regions[I];std::printf("HANAMI_LANDSCAPE_RECIPE_DISTRICT stage=3 region=%s center=%.6f,%.6f outer=%.6f island_distance=%.6f\n",Q.Name.c_str(),Q.X,Q.Y,Q.OuterM,std::hypot(Q.X-R.IslandCrown.X,Q.Y-R.IslandCrown.Y));}
        }
        std::fflush(stdout);
        assert(Recipe&&Recipe->Name=="rosewater-hollow-v7");
        if(RecipeOnly){
            unsigned Cores=0;
            for(std::size_t I=0;I<Recipe->Size;++I){
                const auto& Q=Recipe->Regions[I];const auto Id=Q.Definition.RegionId;
                if(Id!=0x48410112u&&Id!=0x48410208u&&Id!=0x48410309u&&Id!=0x48410117u)continue;
                const auto P=Layout.Local(Q.X,Q.Y);const auto H0=Source(Q.X,Q.Y);
                assert((Id!=0x48410112u||P.X<Layout.LakeX)&&(Id!=0x48410208u||P.X>Layout.LakeX)&&(Id!=0x48410309u||P.Y>0.)&&(Id!=0x48410117u||P.Y<0.));
                assert(H0.Valid&&!H0.Wet&&!H0.Channel&&!H0.Pond&&H0.WaterDepthM<=.001&&H0.Slope<=.60&&Q.OuterM>=62.&&std::hypot(Q.X-R.IslandCrown.X,Q.Y-R.IslandCrown.Y)>=82.);
                unsigned Seats=0;for(double U=-40.;U<=40.;U+=8.)for(double V=-40.;V<=40.;V+=8.){
                    if(std::hypot(U,V)>40.)continue;
                    const auto S=Source(Q.X+U,Q.Y+V);
                    if(!H::Dry(S)||S.Slope>.26||S.DrainageDistanceM<3.)continue;
                    bool Ring=true;for(unsigned K=0;K<8;++K){const double Ang=K*3.141592653589793/4.;const auto N=Source(Q.X+U+.35*std::cos(Ang),Q.Y+V+.35*std::sin(Ang));if(!H::Dry(N)||N.Slope>.26||N.DrainageDistanceM<3.||std::abs(N.HeightM-S.HeightM)>.11)Ring=false;}
                    if(Ring)++Seats;
                }
                assert(Seats>0);++Cores;
                std::printf("HANAMI_LANDSCAPE_ROOTABLE_CORE valley=%d region=%s center=%.6f,%.6f local=%.6f,%.6f outer=%.6f physical_ring_sites=%u\n",int(CandidateValley),Q.Name.c_str(),Q.X,Q.Y,P.X,P.Y,Q.OuterM,Seats);
            }
            std::fflush(stdout);assert(Cores==4);return;
        }
        W::BiomePopulation::Frozen Spring;assert(Spring.Begin(*Recipe,T,H::YoshinoLineage,true));
        W::AdaptiveMesh Mesh;W::AdaptivePlan MP;W::PhysicalGroundRelief::Stats Macro;W::ForestHummocks::Stats SignedGround;assert(W::BuildStudioAdaptive(Field,Mesh,MP,W::StudioAdaptiveTriangleBudget,&Macro,nullptr,nullptr,&SignedGround,CandidateValley?&HistoricalTopology:nullptr));
        const auto Physical=[&](double X,double Y){W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;
            P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::sqrt(Q.NX*Q.NX+Q.NY*Q.NY)/Q.NZ;
            P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
        const auto New=[&](double X,double Y){return Spring.Sample(Field,X,Y,Physical(X,Y),true);};
        const auto PopulationSeed=Spring.Seed(T.Seed);auto M=Metrics();M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;M.YoshinoLandmarkX=Layout.IslandCrown.X;M.YoshinoLandmarkY=Layout.IslandCrown.Y;
        M.HanamiSpringHabitatV8=true;M.GrassSwardTier=3;M.HanamiMeadowV9=true;M.HanamiMeadowIrregular=true;M.HanamiMeadowEcotone=true;
        auto Trial=M;Trial.HanamiBroadField=true;Trial.HanamiBroadFieldX=Walk.Meadow.X;Trial.HanamiBroadFieldY=Walk.Meadow.Y;
        // Same measured historical source dimensions/triangle counts as
        // the actual b5c0 portable guild fixture. No unknown fern cost.
        for(const auto& SourceMesh:W::HanamiBroadField::Sources)Trial.HabitatRecoveryLod0[unsigned(A::Role::Grass)][SourceMesh.Variant]=SourceMesh.Triangles;
        const A::ScanDimensions Shrubs[]={{1.066114,1.333455,1.372436},{.902158,1.040040,1.224005},{1.435656,1.856804,1.068358},{.877784,.892220,.998859}};
        constexpr unsigned ShrubCosts[]={7590,5242,9234,5188};
        for(unsigned I=0;I<4;++I){Trial.Scans[unsigned(A::Role::ShrubMiddle)][I]=Shrubs[I];Trial.HabitatRecoveryLod0[unsigned(A::Role::ShrubMiddle)][I]=ShrubCosts[I];}
        Trial.HanamiGroundGuildRecovery=true;
        const double Yaw=std::atan2(Walk.Grove.Y-Walk.Approach.Y,Walk.Grove.X-Walk.Approach.X),FX=std::cos(Yaw),FY=std::sin(Yaw);
        const auto Clear=[&](const A::Placement& P0){
            const double DX=P0.X-Walk.Approach.X,DY=P0.Y-Walk.Approach.Y,Radius=2.+P0.HeelRadiusM;
            if(DX*DX+DY*DY<=Radius*Radius)return false;
            if(P0.Interaction==A::Contact::Trunk||P0.Interaction==A::Contact::Obstacle){
                const auto Segment=[&](const W::Rosewater::Point& A0,const W::Rosewater::Point& B0){const double VX=P0.X-A0.X,VY=P0.Y-A0.Y,SX=B0.X-A0.X,SY=B0.Y-A0.Y,U=std::clamp((VX*SX+VY*SY)/(SX*SX+SY*SY),0.,1.),Rad=.90+P0.HeelRadiusM;return (VX-U*SX)*(VX-U*SX)+(VY-U*SY)*(VY-U*SY)<Rad*Rad;};
                if(Segment(Walk.Approach,Walk.Grove)||Segment(Walk.Grove,Walk.Bank))return false;
                if(A::Ecological(P0.Group)||P0.Kind==A::Role::OakCohort){const double Along=DX*FX+DY*FY,Across=std::abs(FX*DY-FY*DX);if(Along>-P0.HeelRadiusM&&Along<12.+P0.HeelRadiusM&&Across<.80+P0.HeelRadiusM)return false;}
            }
            return true;
        };

        using Key=std::tuple<int,int,bool>;std::map<Key,A::TilePlan> Projected;
        W::RouteSampleMemo::Cache<A::Site> Memo;
        std::uint64_t FullQueries=0,PhysicalQueries=0,Blocking=0,Omitted=0,V9=0,GuildRoots=0;
        double PlainTileMs=0.,MemoTileMs=0.;using Clock=std::chrono::steady_clock;
        const auto Ms=[](Clock::time_point At){return std::chrono::duration<double,std::milli>(Clock::now()-At).count();};
        const auto Filter=[](A::TilePlan& p){std::erase_if(p.Items,[](const A::Placement& v){return v.Interaction!=A::Contact::Trunk&&v.Interaction!=A::Contact::Obstacle;});};
        const auto Full=[&](int x,int y,bool far){
            const auto OldQuery=[&](double a,double b){++FullQueries;return New(a,b);};
            const auto NewQuery=[&](double a,double b){++PhysicalQueries;return Memo.Read(a,b,New);};
            const auto T0=Clock::now();auto old=A::PlanTile(PopulationSeed,x,y,OldQuery,Clear,&Trial,!far,true,far,true,true);PlainTileMs+=Ms(T0);
            const auto T1=Clock::now();auto fast=A::PlanTile(PopulationSeed,x,y,NewQuery,Clear,&Trial,!far,true,far,true,true);MemoTileMs+=Ms(T1);
            const auto Before=old.Items.size();V9+=old.HanamiV9BaselineRoots+old.HanamiV9AdditiveRoots;GuildRoots+=old.HabitatRecoveryRoots;
            Filter(old);Filter(fast);Blocking+=old.Items.size();Omitted+=Before-old.Items.size();
            assert(old.Truncated==fast.Truncated&&old.Items==fast.Items);
            assert(Projected.emplace(Key{x,y,far},std::move(fast)).second);return old;
        };
        const auto Old=MR::Build(New,Full,MW::NoCancel{},A::Role::Yoshino);
        const auto Fast=[&](int x,int y,bool far){return Projected.at(Key{x,y,far});};
        const auto TileRequests=Memo.Requests(),TileMisses=Memo.Misses();
        const auto MemoSource=[&](double x,double y){return Memo.Read(x,y,New);};
        const auto Actual=MR::Build(MemoSource,Fast,MW::NoCancel{},A::Role::Yoshino);
        assert(!Old.Canceled&&!Actual.Canceled&&Old.BudgetTruncatedTiles==Actual.BudgetTruncatedTiles&&!Old.Routes.empty()&&Old.Routes.size()==Actual.Routes.size());
        assert(Old.CanopyTiles==Actual.CanopyTiles&&Old.NearTiles==Actual.NearTiles&&Projected.size()==Old.CanopyTiles+Old.NearTiles&&Old.CanopyTiles&&Old.NearTiles);
        assert(Old.DryReject==Actual.DryReject&&Old.HeightReject==Actual.HeightReject&&Old.SideReject==Actual.SideReject&&Old.ObstacleReject==Actual.ObstacleReject&&DEqual(Old.Coarse,Actual.Coarse)&&DEqual(Old.Fine,Actual.Fine));
        for(std::size_t i=0;i<Old.Routes.size();++i){const auto& a=Old.Routes[i];const auto& b=Actual.Routes[i];assert(a.Valid()&&b.Valid()&&a.Points==b.Points&&a.Length==b.Length&&a.OakStations==b.OakStations);}
        assert(FullQueries==PhysicalQueries&&PhysicalQueries==TileRequests&&TileMisses<TileRequests&&Memo.Hits()>0&&Blocking>0);
        unsigned Samples=0;const auto Canceled=MR::Build(New,Fast,[&](){return ++Samples>8;},A::Role::Yoshino);assert(Canceled.Canceled&&Canceled.Routes.empty()&&Canceled.CanopyTiles==0&&Canceled.NearTiles==0);
        std::printf("HANAMI_ASYNC_ROUTE_PARITY seed=%llx valley=%d guild=1 routes=%zu first_points=%zu first_length=%.9f canopy_tiles=%u near_tiles=%u budget_truncated_tiles=%u obstacles=%llu omitted_nonblocking=%llu v9_roots=%llu guild_roots=%llu full_queries=%llu physical_queries=%llu exact_vectors=1 cancellation=1 native=0\n",static_cast<unsigned long long>(Seed),int(CandidateValley),Old.Routes.size(),Old.Routes[0].Points.size(),Old.Routes[0].Length,Old.CanopyTiles,Old.NearTiles,Old.BudgetTruncatedTiles,static_cast<unsigned long long>(Blocking),static_cast<unsigned long long>(Omitted),static_cast<unsigned long long>(V9),static_cast<unsigned long long>(GuildRoots),static_cast<unsigned long long>(FullQueries),static_cast<unsigned long long>(PhysicalQueries));std::printf("HANAMI_ROUTE_MEMO valley=%d requests=%llu misses=%llu hits=%llu bytes=%zu tile_requests=%llu tile_misses=%llu plain_tile_ms=%.3f memo_tile_ms=%.3f exact_xy_bits=1 native=0\n",int(CandidateValley),static_cast<unsigned long long>(Memo.Requests()),static_cast<unsigned long long>(Memo.Misses()),static_cast<unsigned long long>(Memo.Hits()),Memo.Bytes(),static_cast<unsigned long long>(TileRequests),static_cast<unsigned long long>(TileMisses),PlainTileMs,MemoTileMs);std::fflush(stdout);
}
static void CacheCollision(){
    struct V{std::uint64_t X=0,Y=0;};
    W::RouteSampleMemo::Cache<V,1> C;
    const auto Source=[](double x,double y){return V{std::bit_cast<std::uint64_t>(x),std::bit_cast<std::uint64_t>(y)};};
    for(unsigned i=0;i<256;++i){const double x=double(i)/7.,y=-double(i)/13.;const auto R=C.Read(x,y,Source);const auto Q=Source(x,y);assert(R.X==Q.X&&R.Y==Q.Y);}
    for(double x:{0.,-0.,1.,1.0000000000000002}){const auto R=C.Read(x,-0.,Source),Q=Source(x,-0.);assert(R.X==Q.X&&R.Y==Q.Y);}
    const auto Before=C.Requests();C.Read(1.,2.,Source);C.Read(1.,2.,Source);assert(C.Requests()==Before+2&&C.Hits()>0);
}
int main(){CacheCollision();Test(UINT64_C(0x48414e414d493031),false,true);Test(UINT64_C(0x48414e414d493031),true,true);Test(UINT64_C(0x48414e414d493031),false);Test(UINT64_C(0x48414e414d493031),true);}
