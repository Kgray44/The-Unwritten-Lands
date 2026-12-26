#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/Verdant/Zephyr/HanamiGroundDeposit.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedWoodland.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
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
    auto M=NativeGroundReadbackFixture();PopulateCC0ActualBounds(M);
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
    namespace QW=W::HanamiMappedWoodland;
    unsigned Total=0;
    for(std::uint64_t Seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)}){
        W::TerrainRecipe T;T.Seed=Seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
        W::TerrainField Historical,Field;assert(Historical.Build(T));T.ContinuousDryValley=true;assert(Field.Build(T));const auto& Layout=Field.GetRosewaterLayout();
        const auto Source=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};
        const auto Walk=W::Rosewater::FindWalk(Layout,Source);assert(Walk.Found&&Walk.MeadowFound);
        const auto Pt=[](const W::Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};
        H::RegionAnchors R;R.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
        R.IslandCrown=Pt(Layout.IslandCrown);R.Ridge=Pt(Layout.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));
        const auto Outlet=Layout.Local(Layout.OutletSill.X,Layout.OutletSill.Y);
        for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto Pnt=Layout.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(Pnt.X,Pnt.Y);if(H::Dry(Q)){R.OutletBank={Pnt.X,Pnt.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
        const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,Layout,Source);assert(Recipe&&Recipe->Name=="rosewater-hollow-v7");
        W::BiomePopulation::Frozen Spring;assert(Spring.Begin(*Recipe,T,H::YoshinoLineage,true));
        W::AdaptiveMesh Mesh;W::AdaptivePlan MP;W::PhysicalGroundRelief::Stats Macro;W::ForestHummocks::Stats Hummocks;assert(W::BuildStudioAdaptive(Field,Mesh,MP,W::StudioAdaptiveTriangleBudget,&Macro,nullptr,nullptr,&Hummocks,&Historical));
        const auto Physical=[&](double X,double Y){W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;
            P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;
            P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
        const auto New=[&](double X,double Y){return Spring.Sample(Field,X,Y,Physical(X,Y),true);};
        const auto PopulationSeed=Spring.Seed(T.Seed);auto M=Metrics();M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;M.YoshinoLandmarkX=Layout.IslandCrown.X;M.YoshinoLandmarkY=Layout.IslandCrown.Y;
        M.HanamiSpringHabitatV8=true;M.GrassSwardTier=3;M.HanamiMeadowV9=true;M.HanamiMeadowIrregular=true;M.HanamiMeadowEcotone=true;
        auto Trial=M;Trial.HanamiBroadField=true;Trial.HanamiBroadFieldX=Walk.Meadow.X;Trial.HanamiBroadFieldY=Walk.Meadow.Y;
        // Rich woodland probe deliberately suppresses only the optional lush
        // additions and horizon capture, retaining current fitted geology.
        Trial.HanamiCoherentGeology=true;Trial.HanamiGroundGuildRecovery=true;
        for(const auto& S:W::HanamiBroadField::Sources)Trial.HabitatRecoveryLod0[unsigned(A::Role::Grass)][S.Variant]=S.Triangles;
        constexpr unsigned FernCosts[]{517,1096,1321,537},ShrubCosts[]{7590,5242,9234,5188};
        for(unsigned I=0;I<4;++I){Trial.HabitatRecoveryLod0[unsigned(A::Role::Fern)][I]=FernCosts[I];Trial.HabitatRecoveryLod0[unsigned(A::Role::ShrubMiddle)][I]=ShrubCosts[I];}

        const double Yaw=std::atan2(Walk.Grove.Y-Walk.Approach.Y,Walk.Grove.X-Walk.Approach.X),FX=std::cos(Yaw),FY=std::sin(Yaw);
        const auto Clear=[&](const A::Placement& P0){
            const double DX=P0.X-Walk.Approach.X,DY=P0.Y-Walk.Approach.Y,Radius=2.+P0.HeelRadiusM;
            if(DX*DX+DY*DY<=Radius*Radius)return false;
            if(P0.Kind==A::Role::ShrubMiddle&&P0.HabitatRecoveryTriangles){const auto* D=Trial.Scan(P0.Kind,P0.Variant);if(!D||P0.TargetLengthM!=0.)return false;
              const double Radius0=W::HanamiSpringHabitat::MediumShrubRadius(D->WidthM,D->DepthM,D->HeightM,P0.Scale,P0.NX,P0.NY,P0.NZ);
              if(!W::HanamiSpringHabitat::MediumShrubRouteClear({P0.X,P0.Y},Radius0,{Walk.Approach.X,Walk.Approach.Y},{Walk.Approach.X+12.*FX,Walk.Approach.Y+12.*FY},{Walk.Approach.X,Walk.Approach.Y},{Walk.Grove.X,Walk.Grove.Y},{Walk.Bank.X,Walk.Bank.Y}))return false;}
            if(P0.Interaction==A::Contact::Trunk||P0.Interaction==A::Contact::Obstacle){
                const auto Segment=[&](const W::Rosewater::Point& A0,const W::Rosewater::Point& B0){const double VX=P0.X-A0.X,VY=P0.Y-A0.Y,SX=B0.X-A0.X,SY=B0.Y-A0.Y,U=std::clamp((VX*SX+VY*SY)/(SX*SX+SY*SY),0.,1.),Rad=.90+P0.HeelRadiusM;return (VX-U*SX)*(VX-U*SX)+(VY-U*SY)*(VY-U*SY)<Rad*Rad;};
                if(Segment(Walk.Approach,Walk.Grove)||Segment(Walk.Grove,Walk.Bank))return false;
                if(A::Ecological(P0.Group)||P0.Kind==A::Role::OakCohort){const double Along=DX*FX+DY*FY,Across=std::abs(FX*DY-FY*DX);if(Along>-P0.HeelRadiusM&&Along<12.+P0.HeelRadiusM&&Across<.80+P0.HeelRadiusM)return false;}
            }return true;
        };struct SiteRow{int X,Y;double Rank;};std::vector<SiteRow> Eligible;unsigned RawFalse=0,Sampled=0;for(int Y=-216;Y<=216;Y+=8)for(int X=-216;X<=216;X+=8){++Sampled;const auto Raw=A::FromTerrain(Physical(X,Y));const auto Mapped=New(X,Y);if(Raw.Valid&&!Raw.Wet&&Raw.CanopyPotential>.5&&!QW::Eligible(Raw,Mapped))++RawFalse;if(QW::Eligible(Raw,Mapped)&&std::hypot(X-Walk.Approach.X,Y-Walk.Approach.Y)>=36.&&Raw.HeightM>=1.5)Eligible.push_back({X,Y,QW::Rank(Raw,Mapped)});}
        std::sort(Eligible.begin(),Eligible.end(),[](const SiteRow& Left,const SiteRow& Right){return Left.Rank!=Right.Rank?Left.Rank>Right.Rank:(Left.Y!=Right.Y?Left.Y<Right.Y:Left.X<Right.X);});std::map<std::pair<int,int>,std::vector<A::Placement>> Cache;unsigned Qualified=0,Tested=0;
        for(const auto& Site:Eligible){if(Tested>=48)break;++Tested;const int X=int(std::floor(double(Site.X)/16.)),Y=int(std::floor(double(Site.Y)/16.));const auto Near=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,true,true,false,true);std::vector<A::Placement> Crowns;
          for(int J=Y-2;J<=Y+2;++J)for(int I=X-2;I<=X+2;++I){const auto Key=std::pair{I,J};if(!Cache.contains(Key)){auto Far=A::PlanTile(PopulationSeed,I,J,New,Clear,&Trial,false,true,true,true);std::erase_if(Far.Items,[](const auto& P){return !A::Mature(P.Kind);});Cache.emplace(Key,std::move(Far.Items));}for(const auto& P:Cache.at(Key))if(std::hypot(P.X-Site.X,P.Y-Site.Y)<=QW::RadiusM)Crowns.push_back(P);}
          bool Found=false;for(const auto& P:Near.Items)if(P.Kind==A::Role::Fern){const double DX=P.X-Site.X,DY=P.Y-Site.Y,D=std::hypot(DX,DY);if(D<1.||D>=6.)continue;QW::Count Count;for(const auto& Crown:Crowns)Count.Add(Crown.X-Site.X,Crown.Y-Site.Y,DX/D,DY/D);if(Count.Suitable()){Found=true;break;}}if(Found){++Qualified;break;}
        }
        Total+=Qualified;std::printf("MAPPED_WOODLAND actual_current_dry_valley_hummock_seed=%llu sampled=%u raw_false_woodland=%u mapped_eligible=%zu tested=%u source_planned_positive=%u native=0\n",static_cast<unsigned long long>(Seed),Sampled,RawFalse,Eligible.size(),Tested,Qualified);std::fflush(stdout);assert(Qualified==1);
    }assert(Total==2);
}
