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
    namespace F=W::HanamiMatureInfill;
    unsigned Total=0,BaseCount=0;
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

        auto Candidate=Trial;Candidate.HanamiMatureInfill=true;const auto Clear=[](const A::Placement&){return true;};std::vector<A::Placement> Added;
        // Survey all signed 16m owner tiles on the actual 512m adaptive terrain,
        // rather than silently assuming the old lowland camera neighborhood is
        // a physically eligible conifer/pioneer woodland. Reuse exact candidate
        // coordinates, source habitat, lottery and root ring before ranking.
        struct CandidateTile{int X,Y;unsigned Opportunities;};std::vector<CandidateTile> Sites;
        unsigned Sampled=0,Safe=0,Bound=0,Habitat=0,Lottery=0,Ring=0,Tests=0,Proposals=0,Rejected=0,Accepted=0;
        for(int Y=-16;Y<16;++Y)for(int X=-16;X<16;++X){unsigned Ready=0;
          for(int J=Y*2;J<Y*2+2;++J)for(int I=X*2;I<X*2+2;++I){const auto K=A::Key(I,J,PopulationSeed,0x4d43494e46494c4cull);const double CX=(I+.5)*F::CellM,CY=(J+.5)*F::CellM;
            bool CellReady=false;
            for(unsigned O=0;O<5;++O){const double Angle=double(O)*A::Pi*.5+2.*A::Pi*A::Unit(K^0x13ull),OffsetRadius=O?F::MaximumOffsetM:0.;const double XX=CX+OffsetRadius*std::cos(Angle),YY=CY+OffsetRadius*std::sin(Angle);const auto Site=New(XX,YY);++Sampled;
              if(!A::Safe(Site,.35,1.9))continue;++Safe;if(Site.Biome.Conifer+Site.Biome.Pioneer>=.12)++Bound;
              const auto G=F::Respond(Site,A::Region(XX,YY,22.,PopulationSeed,0x4d43494e46494c50ull));if(G.Chance<=0.)continue;++Habitat;if(A::Unit(K^0x14ull)>G.Chance)continue;++Lottery;
              bool Fit=true;for(unsigned N=0;N<8&&Fit;++N){const double A0=N*A::Pi*.25,DX=F::SeatRadiusM*std::cos(A0),DY=F::SeatRadiusM*std::sin(A0);const auto Q=New(XX+DX,YY+DY);const double Z=Site.HeightM-(Site.NormalX*DX+Site.NormalY*DY)/Site.NormalZ;Fit=A::Safe(Q,.35,1.9)&&!Q.Wet&&Q.WaterDepthM<=.001&&Q.NormalZ>=.93&&std::abs(Q.HeightM-Z)<=F::MaxSeatResidualM;}
              if(Fit){++Ring;CellReady=true;}
            }if(CellReady)++Ready;
          }if(Ready)Sites.push_back({X,Y,Ready});
        }
        std::sort(Sites.begin(),Sites.end(),[](const CandidateTile& Left,const CandidateTile& Right){return Left.Opportunities!=Right.Opportunities?Left.Opportunities>Right.Opportunities:(Left.Y!=Right.Y?Left.Y<Right.Y:Left.X<Right.X);});
        std::printf("MATURE_INFILL survey seed=%llu domain_tiles=1024 sampled=%u safe=%u bound=%u habitat=%u lottery=%u ring=%u eligible_tiles=%zu\n",static_cast<unsigned long long>(Seed),Sampled,Safe,Bound,Habitat,Lottery,Ring,Sites.size());std::fflush(stdout);
        // At most 64 genuinely eligible tiles per seed. No threshold or
        // physical clearance is weakened if the actual habitat proves empty.
        for(const auto& Tile:Sites){if(Tests>=64)break;++Tests;const int X=Tile.X,Y=Tile.Y;const auto B=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,false,true,true,true);const auto C=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Candidate,false,true,true,true);const auto N=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,true,true,false,true);
          assert(C.Items.size()==B.Items.size()+C.MatureInfillAccepted&&C.MatureInfillAccepted<=F::TileCap);for(const auto& P:B.Items){assert(std::find(C.Items.begin(),C.Items.end(),P)!=C.Items.end());BaseCount+=A::Mature(P.Kind);}
          for(const auto& P:C.Items)if(P.MatureInfill){const auto S=New(P.X,P.Y);assert(A::Owns(P,X,Y)&&!S.Wet&&!S.Channel&&S.WaterDepthM<=.001&&S.Slope<=.35&&S.Biome.Conifer+S.Biome.Pioneer>.12&&P.Scale==1.);for(const auto& Q:N.Items)if(Q.Interaction==A::Contact::Obstacle||Q.Interaction==A::Contact::Trunk)assert(!A::PhysicalConflict(P,Q));Added.push_back(P);}
          Total+=C.MatureInfillAccepted;Proposals+=C.MatureInfillProposed;Rejected+=C.MatureInfillPhysicalRejected;Accepted+=C.MatureInfillAccepted;
        }
        std::printf("MATURE_INFILL actual seed=%llu tested=%u proposed=%u physical_halo_rejected=%u accepted=%u\n",static_cast<unsigned long long>(Seed),Tests,Proposals,Rejected,Accepted);std::fflush(stdout);
        for(const auto& P:Added)for(const auto& Q:Added)if(P.Id!=Q.Id)assert(!A::PhysicalConflict(P,Q));
    }
    std::printf("MATURE_INFILL prior actual adaptive terrain canonical=%u extras=%u native=0\n",BaseCount,Total);std::fflush(stdout);assert(Total>0);
}
