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
    for(std::uint64_t Seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)}){
        W::TerrainRecipe T;T.Seed=Seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
        W::TerrainField Historical,Field;assert(Historical.Build(T));T.ContinuousDryValley=true;assert(Field.Build(T));const auto& Layout=Field.GetRosewaterLayout();
        const auto Source=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};const auto Walk=W::Rosewater::FindWalk(Layout,Source);assert(Walk.Found&&Walk.MeadowFound);
        const auto Pt=[](const W::Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};H::RegionAnchors R;R.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
        R.IslandCrown=Pt(Layout.IslandCrown);R.Ridge=Pt(Layout.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));const auto Outlet=Layout.Local(Layout.OutletSill.X,Layout.OutletSill.Y);
        for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto Pnt=Layout.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(Pnt.X,Pnt.Y);if(H::Dry(Q)){R.OutletBank={Pnt.X,Pnt.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
        const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,Layout,Source);assert(Recipe);W::BiomePopulation::Frozen Base,New,Repeat;assert(Base.Begin(*Recipe,T,H::YoshinoLineage,true)&&New.Begin(*Recipe,T,H::YoshinoLineage,true,true)&&Repeat.Begin(*Recipe,T,H::YoshinoLineage,true,true));assert(Base.Fingerprint()!=New.Fingerprint()&&Base.Seed(T.Seed)!=New.Seed(T.Seed)&&Repeat.Fingerprint()==New.Fingerprint()&&Repeat.Seed(T.Seed)==New.Seed(T.Seed));
        W::AdaptiveMesh Mesh;W::AdaptivePlan MP;W::PhysicalGroundRelief::Stats Macro;W::ForestHummocks::Stats Hummocks;assert(W::BuildStudioAdaptive(Field,Mesh,MP,W::StudioAdaptiveTriangleBudget,&Macro,nullptr,nullptr,&Hummocks,&Historical));
        const auto Physical=[&](double X,double Y){W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
        const auto Candidate=[&](double X,double Y){return New.Sample(Field,X,Y,Physical(X,Y),true);};
        auto M=Metrics();M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;M.YoshinoLandmarkX=Layout.IslandCrown.X;M.YoshinoLandmarkY=Layout.IslandCrown.Y;M.HanamiCoherentGeology=true;auto V=M;V.HanamiWoodlandExpansion=true;
        const auto Clear=[&](const A::Placement& P){if(P.Kind==A::Role::GroundBranch){const double Heading=std::atan2(Walk.Grove.Y-Walk.Approach.Y,Walk.Grove.X-Walk.Approach.X);
            return W::HanamiSpringHabitat::MediumShrubRouteClear({P.X,P.Y},P.HeelRadiusM,{Walk.Approach.X,Walk.Approach.Y},{Walk.Approach.X+12.*std::cos(Heading),Walk.Approach.Y+12.*std::sin(Heading)},{Walk.Approach.X,Walk.Approach.Y},{Walk.Grove.X,Walk.Grove.Y},{Walk.Bank.X,Walk.Bank.Y});}
        if(P.Interaction!=A::Contact::Trunk&&P.Interaction!=A::Contact::Obstacle)return true;const auto Segment=[&](const W::Rosewater::Point& U,const W::Rosewater::Point& Z){const double Dx=P.X-U.X,Dy=P.Y-U.Y,Sx=Z.X-U.X,Sy=Z.Y-U.Y,L=Sx*Sx+Sy*Sy;if(L<=0.)return true;const double Wt=std::clamp((Dx*Sx+Dy*Sy)/L,0.,1.),Rad=.90+P.HeelRadiusM;return (Dx-Wt*Sx)*(Dx-Wt*Sx)+(Dy-Wt*Sy)*(Dy-Wt*Sy)<Rad*Rad;};return !Segment(Walk.Approach,Walk.Grove)&&!Segment(Walk.Grove,Walk.Bank)&&std::hypot(P.X-Walk.Approach.X,P.Y-Walk.Approach.Y)>2.+P.HeelRadiusM;};
        V.HanamiSpringHabitatV8=true;V.HanamiMeadowV9=true;V.HanamiMeadowIrregular=true;V.HanamiMeadowEcotone=true;V.GrassSwardTier=3;
        V.HanamiGroundGuildRecovery=true;V.HanamiLushGuild=true;
        V.Scans[unsigned(A::Role::GroundBranch)][0]={.32306373596,1.29915290833,.34098529816};
        V.Scans[unsigned(A::Role::GroundBranch)][1]={.15116379261,1.03850379944,.14188735962};
        V.Scans[unsigned(A::Role::GroundBranch)][2]={.13056896210,.77712585449,.14325979352};
        V.HabitatRecoveryLod0[4][0]=517;
        V.HabitatRecoveryLod0[4][1]=1096;
        V.HabitatRecoveryLod0[4][2]=1321;
        V.HabitatRecoveryLod0[4][3]=537;
        V.HabitatRecoveryLod0[5][0]=1553;
        V.HabitatRecoveryLod0[5][1]=1357;
        V.HabitatRecoveryLod0[5][2]=1381;
        V.HabitatRecoveryLod0[5][3]=1172;
        V.HabitatRecoveryLod0[5][4]=676;
        V.HabitatRecoveryLod0[5][5]=775;
        V.HabitatRecoveryLod0[5][6]=599;
        V.HabitatRecoveryLod0[5][7]=520;
        V.HabitatRecoveryLod0[5][8]=255;
        V.HabitatRecoveryLod0[5][9]=256;
        V.HabitatRecoveryLod0[5][10]=256;
        V.HabitatRecoveryLod0[5][11]=79;
        V.HabitatRecoveryLod0[5][12]=28;
        V.HabitatRecoveryLod0[5][13]=40;
        V.HabitatRecoveryLod0[5][14]=32;
        V.HabitatRecoveryLod0[5][15]=62;
        V.HabitatRecoveryLod0[5][16]=60;
        V.HabitatRecoveryLod0[14][0]=7590;
        V.HabitatRecoveryLod0[14][1]=5242;
        V.HabitatRecoveryLod0[14][2]=9234;
        V.HabitatRecoveryLod0[14][3]=5188;
        auto Trial=V;Trial.HanamiDryBranches=true;
        // Rank actual dry canopy opportunities, not a synthetic forced forest.
        std::vector<std::pair<unsigned,std::pair<int,int>>> Ranked;unsigned Opportunity=0;
        for(int Y=-15;Y<=15;++Y)for(int X=-15;X<=15;++X){
            unsigned Count=0;
            for(double DY:{-4.,0.,4.})for(double DX:{-4.,0.,4.}){
                const auto S=Candidate((X+.5)*A::TileM+DX,(Y+.5)*A::TileM+DY);
                if(A::Safe(S,.24,2.)&&!S.Wet&&S.WaterDepthM<=.001&&S.Biome.Active&&S.Biome.Litter>0.&&S.CanopyPotential>=.20&&S.Moisture>=.22&&S.Moisture<=.88&&S.RockPotential<=.42)++Count;
            }
            if(Count){Opportunity+=Count;Ranked.push_back({Count,{X,Y}});}
        }
        std::sort(Ranked.begin(),Ranked.end(),[](const auto& L,const auto& R0){return L.first!=R0.first?L.first>R0.first:L.second<R0.second;});
        unsigned Checked=0,Original=0,Accepted=0,B1=0,C2=0,Rejected=0;std::set<std::uint64_t> Ids;
        for(const auto& Row:Ranked){if(Checked>=24)break;const auto [X,Y]=Row.second;++Checked;
            const auto BaseTile=A::PlanTile(New.Seed(T.Seed),X,Y,Candidate,Clear,&V,true,true,false,true);
            const auto TrialTile=A::PlanTile(New.Seed(T.Seed),X,Y,Candidate,Clear,&Trial,true,true,false,true);
            auto NonBranch=TrialTile.Items;std::erase_if(NonBranch,[](const auto& B0){return B0.Kind==A::Role::GroundBranch;});
            assert(NonBranch==BaseTile.Items&&TrialTile.GroundAccents<=4&&TrialTile.GroundVariantReplaced==0);
            Original+=unsigned(NonBranch.size());Rejected+=TrialTile.GroundAccentRejected;
            for(const auto& B0:TrialTile.Items)if(B0.Kind==A::Role::GroundBranch){
                assert(B0.Variant>=1&&B0.Variant<=2&&B0.Scale==1.&&B0.Interaction==A::Contact::None&&B0.EmbedM<=.065&&A::Owns(B0,X,Y)&&Ids.insert(B0.Id).second&&Clear(B0));
                const auto Site=Candidate(B0.X,B0.Y);assert(A::Safe(Site,.24,2.)&&!Site.Wet&&Site.WaterDepthM<=.001);
                for(const auto& Old0:NonBranch)assert(!A::PhysicalConflict(B0,Old0));
                ++Accepted;B1+=unsigned(B0.Variant==1);C2+=unsigned(B0.Variant==2);
            }
            if(Checked<=2)assert(A::PlanTile(New.Seed(T.Seed),X,Y,Candidate,Clear,&V,false,true,true,true).Items==A::PlanTile(New.Seed(T.Seed),X,Y,Candidate,Clear,&Trial,false,true,true,true).Items);
        }
        std::printf("HANAMI_DRY_BRANCH seed=%llu opportunities=%u checked=%u canonical_near_stock=%u branch_candidate=%u B=%u C=%u rejected=%u native=0 optical=0\n",static_cast<unsigned long long>(Seed),Opportunity,Checked,Original,Accepted,B1,C2,Rejected);std::fflush(stdout);
        assert(Opportunity>0&&Original>0&&Accepted>0);
    }
}
