#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiCompactFSourceFit.h"
#include <HanamiCompactFSourceGeometryPrivate.h>
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
#include <bit>
#include <unordered_map>
namespace W=WildwoodStudio;namespace H=Unwritten::Hanami;namespace A=W::ForestArt;
namespace F=W::HanamiCompactF;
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
    const auto& Profile=F::Private::Actual;assert(Profile.Valid()&&Profile.LowerSkirt.size()==2954);
    constexpr std::uint64_t seed=UINT64_C(0x48414e414d493031);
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
    const auto Physical=[&](double X,double Y){W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;
        P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;
        P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;
        P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
    const auto Query=[&](double X,double Y){return Spring.Sample(Field,X,Y,Physical(X,Y),true);};
    const auto PopulationSeed=Spring.Seed(T.Seed);
    auto M=Metrics();M.CanopyGroundResponse=false;M.YoshinoRootedMicrocells=M.YoshinoConnectedGroves=M.YoshinoInteriorCohorts=M.YoshinoLandmark=true;
    M.YoshinoLandmarkX=Layout.IslandCrown.X;M.YoshinoLandmarkY=Layout.IslandCrown.Y;
    M.IndyAdult=true;M.IndyAdultRadiusM=.04;M.IndyAdultHalfM=.35;M.IndyAdultEmbedM=.17;M.IndyAdultSeatM=.3720318458622274;
    M.Scans[unsigned(A::Role::Yoshino)][A::IndyAdultYoshinoVariant]={9.896,8.978,8.319};
    const auto Distance=[](double X,double Y,const H::Point& P,const H::Point& Q){const double DX=Q.X-P.X,DY=Q.Y-P.Y;const double D=DX*DX+DY*DY;if(D<=1.e-8)return std::hypot(X-P.X,Y-P.Y);const double U=std::clamp(((X-P.X)*DX+(Y-P.Y)*DY)/D,0.,1.);return std::hypot(X-P.X-U*DX,Y-P.Y-U*DY);};
    const auto RouteDist=[&](double X,double Y){return std::min({Distance(X,Y,R.First.Approach,R.First.Grove),Distance(X,Y,R.First.Grove,R.First.Bank),Distance(X,Y,R.First.Bank,R.First.Meadow)});};
    const auto ClearPlacement=[&](const A::Placement& V){if(std::hypot(V.X-R.First.Approach.X,V.Y-R.First.Approach.Y)<=2.+V.HeelRadiusM)return false;return (V.Interaction!=A::Contact::Trunk&&V.Interaction!=A::Contact::Obstacle)||(Distance(V.X,V.Y,R.First.Approach,R.First.Grove)>=.9+V.HeelRadiusM&&Distance(V.X,V.Y,R.First.Grove,R.First.Bank)>=.9+V.HeelRadiusM);};
    std::set<std::pair<int,int>> Grid,Tiles;for(const H::Point& C:{R.First.Approach,R.First.Grove,R.First.Bank,R.First.Meadow}){
        const int GX=int(std::floor(C.X/4.)),GY=int(std::floor(C.Y/4.));
        for(int J=-5;J<=5;++J)for(int I=-5;I<=5;++I){const double X=(GX+I)*4.+2.,Y=(GY+J)*4.+2.;if(RouteDist(X,Y)<=22.&&RouteDist(X,Y)>=Profile.CrownClearanceM+.9){Grid.emplace(GX+I,GY+J);const int TX=int(std::floor(X/16.)),TY=int(std::floor(Y/16.));for(int DY=-1;DY<=1;++DY)for(int DX=-1;DX<=1;++DX)Tiles.emplace(TX+DX,TY+DY);}}
    }
    std::vector<A::Placement> Existing;std::set<std::uint64_t> Canon;
    for(const auto& K:Tiles){const auto Plan=A::PlanTile(PopulationSeed,K.first,K.second,Query,ClearPlacement,&M,true,true,false,true);for(const auto& P:Plan.Items)if(A::Owns(P,K.first,K.second)&&Canon.insert(P.Id).second)Existing.push_back(P);}
    unsigned Bench=0,TrunkClear=0,TerrainFit=0,FullFit=0;std::set<std::uint64_t> Sites;
    const auto Traversal=[&](double X,double Y,double R0){return RouteDist(X,Y)>=R0+.9;};
    const auto Woody=[&](double X,double Y,double R0){for(const auto& P:Existing)if((P.Interaction==A::Contact::Trunk||P.Interaction==A::Contact::Obstacle)&&std::hypot(P.X-X,P.Y-Y)<R0+P.HeelRadiusM)return false;return true;};
    const auto All=[&](double X,double Y,double R0){for(const auto& P:Existing)if(std::hypot(P.X-X,P.Y-Y)<R0+P.HeelRadiusM)return false;return true;};
    for(const auto& G:Grid){const double X=G.first*4.+2.,Y=G.second*4.+2.;if(!F::Habitat(Query(X,Y)))continue;++Bench;
        if(!Woody(X,Y,Profile.SeatRadiusM))continue;++TrunkClear;
        const auto ID=A::Key(G.first,G.second,PopulationSeed,UINT64_C(0x48414e414d4946));assert(!Canon.contains(ID)&&Sites.insert(ID).second);
        const double Yaw=A::Unit(ID)*2.*A::Pi;const auto Fit=F::Fit(Profile,X,Y,Yaw,Query,Woody,Traversal);
        if(!Fit.Fits())continue;++TerrainFit;assert(Fit.Checked==Profile.LowerSkirt.size());
        if(!All(X,Y,Profile.SeatRadiusM)){std::printf("HANAMI_COMPACT_F_TERRAIN_FIT_COVER_CONFLICT id=%llu x=%.6f y=%.6f supports=%u native=0\n",static_cast<unsigned long long>(ID),X,Y,Fit.Checked);continue;}
        ++FullFit;std::printf("HANAMI_COMPACT_F_SOURCE_FIT id=%llu x=%.6f y=%.6f yaw=%.6f supports=%u gap_m=%.6f burial_m=%.6f native=0\n",static_cast<unsigned long long>(ID),X,Y,Yaw,Fit.Checked,Fit.MaxGapM,Fit.MaxBurialM);
    }
    std::printf("HANAMI_COMPACT_F_REAL_PRIMARY_PROBE grid=%zu tiles=%zu canonical=%zu bench=%u woody_clear=%u source_terrain=%u all_existing_clear=%u source_only=1 native=0 optical=0 release=0\n",Grid.size(),Tiles.size(),Canon.size(),Bench,TrunkClear,TerrainFit,FullFit);
    // Legitimate zero is a held result; never pretend a source or world fit.
    return FullFit?0:4;
}
