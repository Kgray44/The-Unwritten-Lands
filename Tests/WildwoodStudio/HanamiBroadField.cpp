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
    namespace B=W::HanamiBroadField;
    unsigned PlannedAdded=0,NaturalAdded=0,OuterAdded=0;double LegacyProjection=0.,NaturalProjection=0.;
    static_assert(B::RemainingOuter(0,0,0).Roots<=256);
    static_assert(B::RemainingOuter(B::TotalRoots,B::TotalNear,B::TotalTall).Roots==0);
    B::RootGrid Grid;assert(Grid.Add(.2,.2)&&!Grid.Add(.21,.2)&&!Grid.Add(.32,.32)&&Grid.Add(.39,.2));
    assert(!Grid.Add(-.01,.2)&&!Grid.Add(16.,.2));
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
        const auto Clear=[&](const A::Placement& P0){return std::hypot(P0.X-R.First.Approach.X,P0.Y-R.First.Approach.Y)>2.+P0.HeelRadiusM;};
        const int X0=int(std::floor(Walk.Meadow.X/16.)),Y0=int(std::floor(Walk.Meadow.Y/16.));
        unsigned Added=0,Near=0,Tall=0;double Projection=0.,Eligible=0.;
        std::vector<A::Placement> AllAdded;
        for(int Y=Y0-1;Y<=Y0+1;++Y)for(int X=X0-1;X<=X0+1;++X){
            const auto P=A::PlanTile(PopulationSeed,X,Y,New,Clear,&M,true,true,false,true);
            const auto Q=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,true,true,false,true);
            const auto Repeat=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Trial,true,true,false,true);
            assert(Q.Items==Repeat.Items&&Q.GrassSwardAccepted==P.GrassSwardAccepted&&Q.Items.size()==P.Items.size()+Q.HanamiFieldRoots);
            for(const auto& Old:P.Items)assert(std::find(Q.Items.begin(),Q.Items.end(),Old)!=Q.Items.end());
            assert(Q.HanamiFieldPatches<=B::PatchCap&&Q.HanamiFieldRoots<=B::RootCap&&Q.HanamiFieldNearTriangles<=B::NearTriangleCap&&Q.HanamiFieldTallTriangles<=B::TallTriangleCap);
            for(const auto& Item:Q.Items)if(Item.Group==A::Assembly::GrassField){
                const auto G=New(Item.X,Item.Y);assert(A::Owns(Item,X,Y)&&Clear(Item)&&!G.Wet&&!G.Channel&&G.WaterDepthM<=.001&&Item.Scale==1.&&Item.HeelRadiusM==B::HeelM&&Item.GrassSwardLight>=W::HanamiMeadowEcotone::OpenMinimumLight&&B::Find(Item.Variant));
                for(const auto& Old:Q.Items)if(Old.Id!=Item.Id){assert(!A::PhysicalConflict(Item,Old));if(Old.Kind==A::Role::Grass)assert(std::hypot(Old.X-Item.X,Old.Y-Item.Y)>=B::MinSeparationM-1.e-9);}
                AllAdded.push_back(Item);
            }
            Added+=Q.HanamiFieldRoots;Near+=Q.HanamiFieldNearTriangles;Tall+=Q.HanamiFieldTallTriangles;Projection+=Q.HanamiFieldSourceProjectionM2;Eligible+=Q.HanamiFieldEligibleM2;
        }
        for(const auto& A1:AllAdded)for(const auto& A2:AllAdded)if(A1.Id!=A2.Id)assert(std::hypot(A1.X-A2.X,A1.Y-A2.Y)>=B::MinSeparationM-1.e-9);
        PlannedAdded+=Added;std::printf("HANAMI_BROAD_FIELD seed=%llu actual_terrain_plan_tiles=9 added=%u near_source_triangles=%u tall_source_triangles=%u eligible_m2=%.6f raw_projection_sum_m2=%.6f native=0 optical=0\n",static_cast<unsigned long long>(Seed),Added,Near,Tall,Eligible,Projection);
        LegacyProjection+=Projection;auto Natural=Trial;Natural.HanamiBroadNatural=true;
        unsigned NR=0,NN=0,NT=0,OR=0;double NP=0.;std::vector<A::Placement> NaturalRoots;
        const auto VerifyNatural=[&](int X,int Y,const A::TilePlan& Q){
            const auto Canonical=A::PlanTile(PopulationSeed,X,Y,New,Clear,&M,true,true,false,true);
            // PlanTile's final deterministic sort interleaves supplemental IDs
            // with canonical IDs; assert exact canonical subsequence, not a
            // prefix that never existed in the native registration order.
            std::vector<A::Placement> Retained;unsigned FieldCount=0;
            std::set<std::uint64_t> UniqueIds;
            for(const auto& Item:Q.Items){
                assert(UniqueIds.insert(Item.Id).second);
                if(Item.Group==A::Assembly::GrassField)++FieldCount;else Retained.push_back(Item);
            }
            const bool ExactCount=Q.Items.size()==Canonical.Items.size()+Q.HanamiFieldRoots&&FieldCount==Q.HanamiFieldRoots;
            const bool ExactCanonical=Retained==Canonical.Items&&Q.GrassSwardAccepted==Canonical.GrassSwardAccepted;
            if(!ExactCount||!ExactCanonical)std::fprintf(stderr,"NATURAL_CANONICAL_MISMATCH tile=%d,%d total=%zu canonical=%zu retained=%zu field=%u declared=%u old_sward=%u new_sward=%u count=%d exact=%d\n",X,Y,Q.Items.size(),Canonical.Items.size(),Retained.size(),FieldCount,Q.HanamiFieldRoots,Canonical.GrassSwardAccepted,Q.GrassSwardAccepted,int(ExactCount),int(ExactCanonical));
            assert(ExactCount&&ExactCanonical);
            for(const auto& P0:Q.Items)if(P0.Group==A::Assembly::GrassField){
                const auto H0=New(P0.X,P0.Y);assert(P0.Scale==1.&&B::Find(P0.Variant)&&!H0.Wet&&!H0.Channel&&H0.WaterDepthM<=.001&&Clear(P0));
                for(const auto& Existing:Q.Items)if(Existing.Id!=P0.Id){assert(!A::PhysicalConflict(P0,Existing));if(Existing.Kind==A::Role::Grass)assert(std::hypot(P0.X-Existing.X,P0.Y-Existing.Y)>=B::MinSeparationM-1.e-9);}
                NaturalRoots.push_back(P0);
            }
        };
        for(int Y=Y0-1;Y<=Y0+1;++Y)for(int X=X0-1;X<=X0+1;++X){
            const auto Q=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Natural,true,true,false,true);VerifyNatural(X,Y,Q);
            NR+=Q.HanamiFieldRoots;NN+=Q.HanamiFieldNearTriangles;NT+=Q.HanamiFieldTallTriangles;NP+=Q.HanamiFieldSourceProjectionM2;
        }
        Natural.HanamiFieldOuterLimits=B::RemainingOuter(NR,NN,NT);
        const auto Limits=Natural.HanamiFieldOuterLimits;
        for(int Y=Y0-2;Y<=Y0+2;++Y)for(int X=X0-2;X<=X0+2;++X)if(!B::PilotTile(X,Y,Walk.Meadow.X,Walk.Meadow.Y)){
            const auto Q=A::PlanTile(PopulationSeed,X,Y,New,Clear,&Natural,true,true,false,true);VerifyNatural(X,Y,Q);
            assert(Q.HanamiFieldRoots<=Limits.Roots&&Q.HanamiFieldNearTriangles<=Limits.Near&&Q.HanamiFieldTallTriangles<=Limits.Tall&&Q.HanamiFieldPatches<=Limits.Patches);
            OR+=Q.HanamiFieldRoots;NR+=Q.HanamiFieldRoots;NN+=Q.HanamiFieldNearTriangles;NT+=Q.HanamiFieldTallTriangles;NP+=Q.HanamiFieldSourceProjectionM2;
        }
        assert(NR<=B::TotalRoots&&NN<=B::TotalNear&&NT<=B::TotalTall);
        for(const auto& P0:NaturalRoots)for(const auto& P1:NaturalRoots)if(P0.Id!=P1.Id)assert(std::hypot(P0.X-P1.X,P0.Y-P1.Y)>=B::MinSeparationM-1.e-9);
        NaturalAdded+=NR;OuterAdded+=OR;NaturalProjection+=NP;
        std::printf("HANAMI_NATURAL_FIELD seed=%llu roots=%u outer=%u near=%u tall=%u projection=%.6f legacy_projection=%.6f native=0 optical=0\n",static_cast<unsigned long long>(Seed),NR,OR,NN,NT,NP,Projection);

    }
    assert(NaturalAdded>0&&OuterAdded>0&&NaturalProjection>=LegacyProjection);
    // Controlled source-size open field: force no canopy, valid dry humid
    // root soil and known parents. Verifies actual planner mechanics, not a
    // claim that the authored terrain has passed or is fully grass-covered.
    auto M=Metrics();M.HanamiBroadField=true;M.HanamiMeadowEcotone=true;M.HanamiMeadowV9=true;M.HanamiMeadowIrregular=true;M.CC0Production=true;M.HanamiBroadFieldX=0.;M.HanamiBroadFieldY=0.;
    A::Site Open;Open.Valid=true;Open.NormalZ=1.;Open.Moisture=.87;Open.Exposure=.85;Open.CanopyPotential=.05;Open.RockPotential=.1;Open.DrainageDistanceM=5.;Open.Biome.Active=true;Open.Biome.HanamiFloor=.95;Open.Biome.Grass=1.;
    A::TilePlan Base;for(unsigned I=0;I<16;++I){A::Placement Parent;Parent.Id=UINT64_C(0x341001)+I;Parent.Group=A::Assembly::GroundMass;Parent.Kind=A::Role::Grass;Parent.Interaction=A::Contact::Rooted;Parent.X=2.+4.*double(I%4);Parent.Y=2.+4.*double(I/4);Parent.HeelRadiusM=.09;Parent.GroundCanopyLight=.90;Base.Items.push_back(Parent);}
    const auto Sample=[&](double,double){return Open;};const auto Clear=[](const A::Placement&){return true;};const std::vector<A::Placement> NoCanopy;
    auto Candidate=Base;A::AppendHanamiBroadField(Candidate,UINT64_C(0x6052),Sample,Clear,M,NoCanopy,NoCanopy);
    assert(Candidate.HanamiFieldRoots>=B::PerPatchMinimum&&Candidate.Items.size()==Base.Items.size()+Candidate.HanamiFieldRoots&&std::equal(Base.Items.begin(),Base.Items.end(),Candidate.Items.begin()));
    assert(Candidate.HanamiFieldSourceProjectionM2>=B::MinProjectionRatio*Candidate.HanamiFieldEligibleM2&&Candidate.HanamiFieldNearTriangles<=B::NearTriangleCap&&Candidate.HanamiFieldTallTriangles<=B::TallTriangleCap);
    for(const auto& P:Candidate.Items)if(P.Group==A::Assembly::GrassField)for(const auto& Q:Candidate.Items)if(Q.Id!=P.Id)assert(std::hypot(P.X-Q.X,P.Y-Q.Y)>=B::MinSeparationM-1.e-9);
    const auto Shade=[&](double,double){auto H=Open;H.Exposure=.20;return H;};auto Shaded=Base;A::AppendHanamiBroadField(Shaded,UINT64_C(0x6052),Shade,Clear,M,NoCanopy,NoCanopy);assert(Shaded.Items==Base.Items);
    const auto Wet=[&](double,double){auto H=Open;H.Wet=true;H.WaterDepthM=.03;return H;};auto WetBed=Base;A::AppendHanamiBroadField(WetBed,UINT64_C(0x6052),Wet,Clear,M,NoCanopy,NoCanopy);assert(WetBed.Items==Base.Items);
    auto NaturalM=M;NaturalM.HanamiBroadNatural=true;auto NaturalOpen=Base;A::AppendHanamiBroadField(NaturalOpen,UINT64_C(0x6052),Sample,Clear,NaturalM,NoCanopy,NoCanopy);
    auto RepeatNatural=Base;A::AppendHanamiBroadField(RepeatNatural,UINT64_C(0x6052),Sample,Clear,NaturalM,NoCanopy,NoCanopy);
    assert(NaturalOpen.Items==RepeatNatural.Items&&NaturalOpen.HanamiFieldRoots>=B::PerPatchMinimum&&std::equal(Base.Items.begin(),Base.Items.end(),NaturalOpen.Items.begin()));
    unsigned Shifted=0;for(const auto& P0:NaturalOpen.Items)if(P0.Group==A::Assembly::GrassField){
        const double U=std::abs(std::remainder(P0.X-.1,.2)),V=std::abs(std::remainder(P0.Y-.1,.2));if(U>.02&&V>.02)++Shifted;
    }
    assert(Shifted>NaturalOpen.HanamiFieldRoots/2);
    auto NaturalShade=Base;A::AppendHanamiBroadField(NaturalShade,UINT64_C(0x6052),Shade,Clear,NaturalM,NoCanopy,NoCanopy);assert(NaturalShade.Items==Base.Items);
    auto NaturalWet=Base;A::AppendHanamiBroadField(NaturalWet,UINT64_C(0x6052),Wet,Clear,NaturalM,NoCanopy,NoCanopy);assert(NaturalWet.Items==Base.Items);
    std::printf("HANAMI_BROAD_FIELD synthetic_open_added=%u actual_field_plan_added=%u native=0 optical=0\n",Candidate.HanamiFieldRoots,PlannedAdded);
}
