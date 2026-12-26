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
#include <fstream>
#include <iterator>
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
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);assert(bool(f));
    std::vector<unsigned char> Bytes((std::istreambuf_iterator<char>(f)),{});assert(Bytes.size()==4u*3u*128u*128u*2u);
    W::PhysicalMeso::Sources Src;const std::array<std::array<double,3>,3> Pm{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};std::vector<std::uint16_t> Values(128*128);
    for(unsigned K=0;K<3;++K){std::size_t I=std::size_t(K)*3*128*128*2;for(auto& Q:Values){Q=std::uint16_t(Bytes[I])|(std::uint16_t(Bytes[I+1])<<8);I+=2;}assert(Src.Maps[K].Set(Pm[K][0],Pm[K][1],Pm[K][2],Values.data()));}assert(Src.Valid());
    namespace WM=W::HanamiWoodlandMap;namespace QW=W::HanamiMappedWoodland;
    A::Site raw;raw.Valid=true;raw.Moisture=.58;raw.Exposure=.22;raw.RockPotential=.08;raw.Slope=.12;raw.NormalZ=.99;raw.DrainageDistanceM=10.;raw.CanopyPotential=.85;
    auto old=raw;old.Biome.Active=true;old.Biome.Conifer=.20;old.Biome.Hardwood=.47;old.Biome.Pioneer=.18;old.Biome.Wetwood=.15;old.Biome.Grass=.83;old.Biome.Fern=.12;old.Biome.Closure=.15;old.Biome.Density=.16;old.Biome.YoshinoShare=.05;old.CanopyPotential=.06;
    const auto trial=WM::Respond(old,raw,0.,0.,.75,.4,.8);assert(trial.Biome.WoodlandMapStrength>.95&&trial.Biome.Closure>.8&&trial.CanopyPotential>.5&&trial.Biome.Grass<old.Biome.Grass&&trial.Biome.Fern>old.Biome.Fern&&trial.Biome.YoshinoShare==old.Biome.YoshinoShare&&std::abs(trial.Biome.Conifer+trial.Biome.Pioneer+trial.Biome.Hardwood+trial.Biome.Wetwood-1.)<1.e-9);
    assert(WM::Respond(old,raw,.9,0.,.75,.4,.8).Biome.WoodlandMapStrength==0.&&WM::Respond(old,raw,0.,.9,.75,.4,.8).Biome.WoodlandMapStrength==0.);
    raw.Wet=true;assert(WM::Respond(old,raw,0.,0.,.75,.4,.8).Biome.WoodlandMapStrength==0.);raw.Wet=false;raw.Slope=.7;assert(WM::Respond(old,raw,0.,0.,.75,.4,.8).Biome.WoodlandMapStrength==0.);raw.Slope=.12;
    const double Open=WM::Strength(raw,0.,0.,.75,.95),Woods=WM::Strength(raw,0.,0.,.75,.4);assert(Open<Woods*.2&&Woods>.95);
    for(std::uint64_t Seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)}){
        W::TerrainRecipe T;T.Seed=Seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
        W::TerrainField Historical,Field;assert(Historical.Build(T));T.ContinuousDryValley=true;T.NaturalInletBanks=true;T.NaturalDryLandforms=true;assert(Field.Build(T));const auto& Layout=Field.GetRosewaterLayout();
        const auto Source=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};const auto Walk=W::Rosewater::FindWalk(Layout,Source);assert(Walk.Found&&Walk.MeadowFound);
        const auto Pt=[](const W::Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};H::RegionAnchors R;R.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
        R.IslandCrown=Pt(Layout.IslandCrown);R.Ridge=Pt(Layout.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));const auto Outlet=Layout.Local(Layout.OutletSill.X,Layout.OutletSill.Y);
        for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto Pnt=Layout.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(Pnt.X,Pnt.Y);if(H::Dry(Q)){R.OutletBank={Pnt.X,Pnt.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
        const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,Layout,Source);assert(Recipe&&Recipe->Name=="rosewater-hollow-v9-natural-landforms");auto OldNamed=*Recipe;OldNamed.Name="rosewater-hollow-v7";auto OldTerrain=T;OldTerrain.NaturalDryLandforms=false;W::BiomePopulation::Frozen Negative1,Negative2;assert(!Negative1.Begin(OldNamed,T,H::YoshinoLineage,true,true)&&!Negative2.Begin(*Recipe,OldTerrain,H::YoshinoLineage,true,true));assert(OldNamed.Fingerprint(OldTerrain)!=Recipe->Fingerprint(T));W::BiomePopulation::Frozen Base,New,Repeat;assert(Base.Begin(*Recipe,T,H::YoshinoLineage,true)&&New.Begin(*Recipe,T,H::YoshinoLineage,true,true)&&Repeat.Begin(*Recipe,T,H::YoshinoLineage,true,true));assert(Base.Fingerprint()!=New.Fingerprint()&&Base.Seed(T.Seed)!=New.Seed(T.Seed)&&Repeat.Fingerprint()==New.Fingerprint()&&Repeat.Seed(T.Seed)==New.Seed(T.Seed));
        W::AdaptiveMesh Mesh;W::AdaptivePlan MP;W::PhysicalGroundRelief::Stats Macro;W::ForestHummocks::Stats Hummocks;W::PhysicalMeso::Stats Meso;W::MesoHummockComposition::Stats Composition;assert(W::BuildStudioAdaptive(Field,Mesh,MP,W::StudioAdaptiveTriangleBudget,&Macro,&Src,&Meso,&Hummocks,&Historical,true,&Composition,true));
        const auto Physical=[&](double X,double Y){W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
        const auto Old=[&](double X,double Y){return Base.Sample(Field,X,Y,Physical(X,Y),true);};const auto Candidate=[&](double X,double Y){return New.Sample(Field,X,Y,Physical(X,Y),true);};
        unsigned BaseEligible=0,NewEligible=0,Changed=0,Core=0,Dry=0,Wet=0,Protected=0,PhysicalRootEnvelope=0,BaseMappedWoodlandArea=0,NewMappedWoodlandArea=0,PotentialStandArea=0;std::map<std::pair<int,int>,double> Tiles;
        for(int Y=-216;Y<=216;Y+=8)for(int X=-216;X<=216;X+=8){const auto P=Physical(X,Y);const auto Raw=A::FromTerrain(P);const auto B=Old(X,Y),C=Candidate(X,Y);assert(B.HeightM==C.HeightM&&B.WaterDepthM==C.WaterDepthM&&B.Wet==C.Wet&&B.Channel==C.Channel&&B.NormalX==C.NormalX&&B.NormalY==C.NormalY&&B.NormalZ==C.NormalZ&&B.RockPotential==C.RockPotential&&B.Moisture==C.Moisture&&B.Exposure==C.Exposure);if(!Raw.Valid)continue;if(Raw.Wet||Raw.Channel||Raw.WaterDepthM>.001){++Wet;assert(C.Biome.WoodlandMapStrength==0.);continue;}++Dry;
         BaseEligible+=QW::Eligible(Raw,B);NewEligible+=QW::Eligible(Raw,C);PhysicalRootEnvelope+=A::Safe(Raw,.56,1.9);PotentialStandArea+=WM::Strength(Raw,0.,0.,1.,0.)>=.55;const auto MappedArea=[](const A::Site& H0){return H0.Biome.Active&&H0.Biome.Closure>=.53&&H0.Biome.Density>=.34&&H0.CanopyPotential>=.35;};BaseMappedWoodlandArea+=MappedArea(B);NewMappedWoodlandArea+=MappedArea(C);if(C.Biome.WoodlandMapStrength>0.){++Changed;assert(C.Biome.YoshinoShare==B.Biome.YoshinoShare&&std::abs(C.Biome.Conifer+C.Biome.Pioneer+C.Biome.Hardwood+C.Biome.Wetwood-1.)<1.e-5);if(C.Biome.WoodlandMapStrength>=.55&&QW::Eligible(Raw,C)){++Core;const auto K=std::pair{int(std::floor(double(X)/16.)),int(std::floor(double(Y)/16.))};Tiles[K]=std::max(Tiles[K],C.Biome.WoodlandMapStrength);}}
         if(B.Biome.SignatureDistrictInterior>.42||B.Biome.SignatureGroveIntent>.35||B.Biome.SignatureCore>.18||std::hypot(X-Walk.Meadow.X,Y-Walk.Meadow.Y)<6.){++Protected;assert(C.Biome.WoodlandMapStrength==0.&&C.CanopyPotential==B.CanopyPotential&&C.Biome.Grass==B.Biome.Grass&&C.Biome.Closure==B.Biome.Closure);}}
        std::printf("NATURAL_WOODLAND_MAP seed=%llu dry=%u wet=%u protected=%u changed=%u strong_core=%u old_eligible=%u new_eligible=%u eligible_tiles=%zu native=0\n",static_cast<unsigned long long>(Seed),Dry,Wet,Protected,Changed,Core,BaseEligible,NewEligible,Tiles.size());std::printf("NATURAL_WOODLAND_MAP geographic_area seed=%llu sample_area_m2=64 physical_dry_root_envelope=%u potential_stand_area=%u old_mapped_area=%u new_mapped_area=%u old_dry_fraction=%.6f new_dry_fraction=%.6f changed_dry_fraction=%.6f native_cover_claim=0\n",static_cast<unsigned long long>(Seed),PhysicalRootEnvelope,PotentialStandArea,BaseMappedWoodlandArea,NewMappedWoodlandArea,double(BaseMappedWoodlandArea)/Dry,double(NewMappedWoodlandArea)/Dry,double(Changed)/Dry);std::fflush(stdout);
        assert(NewEligible>=BaseEligible+100&&NewEligible*100>=BaseEligible*115&&Core>=40&&Tiles.size()>=20&&Protected>0&&Wet>0);
        auto M=Metrics();M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;M.YoshinoLandmarkX=Layout.IslandCrown.X;M.YoshinoLandmarkY=Layout.IslandCrown.Y;M.HanamiCoherentGeology=true;auto V=M;V.HanamiWoodlandExpansion=true;
        const auto Clear=[&](const A::Placement& P){if(P.Interaction!=A::Contact::Trunk&&P.Interaction!=A::Contact::Obstacle)return true;const auto Segment=[&](const W::Rosewater::Point& U,const W::Rosewater::Point& Z){const double Dx=P.X-U.X,Dy=P.Y-U.Y,Sx=Z.X-U.X,Sy=Z.Y-U.Y,L=Sx*Sx+Sy*Sy;if(L<=0.)return true;const double Wt=std::clamp((Dx*Sx+Dy*Sy)/L,0.,1.),Rad=.90+P.HeelRadiusM;return (Dx-Wt*Sx)*(Dx-Wt*Sx)+(Dy-Wt*Sy)*(Dy-Wt*Sy)<Rad*Rad;};return !Segment(Walk.Approach,Walk.Grove)&&!Segment(Walk.Grove,Walk.Bank)&&std::hypot(P.X-Walk.Approach.X,P.Y-Walk.Approach.Y)>2.+P.HeelRadiusM;};
        std::vector<std::pair<std::pair<int,int>,double>> Ordered(Tiles.begin(),Tiles.end());std::sort(Ordered.begin(),Ordered.end(),[](const auto& L,const auto& RR){return L.second!=RR.second?L.second>RR.second:L.first<RR.first;});std::vector<std::pair<int,int>> Chosen;std::set<std::uint64_t> Ids;unsigned BaseRoots=0,NewRoots=0,Spruce=0,Aspen=0,Large=0;
        for(const auto& Row:Ordered){const auto [X,Y]=Row.first;if(Chosen.size()>=20)break;bool Separate=true;for(const auto& Q:Chosen)if(std::max(std::abs(Q.first-X),std::abs(Q.second-Y))<2){Separate=false;break;}if(!Separate)continue;Chosen.push_back(Row.first);const auto OldTile=A::PlanTile(Base.Seed(T.Seed),X,Y,Old,Clear,&M,false,true,true,true);const auto NewTile=A::PlanTile(New.Seed(T.Seed),X,Y,Candidate,Clear,&V,false,true,true,true);for(const auto& P:OldTile.Items)if(A::Mature(P.Kind))++BaseRoots;for(const auto& P:NewTile.Items)if(A::Mature(P.Kind)){assert(A::Owns(P,X,Y)&&Ids.insert(P.Id).second&&Clear(P));const auto H0=Candidate(P.X,P.Y);assert(!H0.Wet&&H0.WaterDepthM<=.001);if(P.BankSeat.Valid){assert(!A::Safe(H0,.60,1.9)&&A::BiomeAdmits(H0,P)&&(P.Kind==A::Role::Aspen||P.Kind==A::Role::Spruce));const auto* D=V.Scan(P.Kind,P.Variant);assert(D);const auto Recheck=W::HanamiBankTreeSeats::Admit(P.X,P.Y,H0,P.Kind==A::Role::Aspen?W::HanamiBankTreeSeats::Species::Aspen:W::HanamiBankTreeSeats::Species::Spruce,P.HeelRadiusM,P.Scale,D->WidthM,D->DepthM,D->HeightM,Candidate);assert(P.BankSeat==Recheck);}else assert(A::Safe(H0,.60,1.9));++NewRoots;Spruce+=P.Kind==A::Role::Spruce;Aspen+=P.Kind==A::Role::Aspen;Large+=(P.Kind==A::Role::Spruce||P.Kind==A::Role::Aspen)&&P.Variant<2;}}
        std::printf("NATURAL_WOODLAND_MAP actual_source_roots seed=%llu tiles=%zu old=%u new=%u spruce=%u aspen=%u large=%u new_identity=1 native=0\n",static_cast<unsigned long long>(Seed),Chosen.size(),BaseRoots,NewRoots,Spruce,Aspen,Large);std::fflush(stdout);assert(Chosen.size()>=8&&NewRoots>=BaseRoots+20&&NewRoots*100>=BaseRoots*115&&Spruce>0&&Aspen>0&&Large>0);
    }
    std::puts("ACTUAL_NATURAL_WOODLAND_SOURCE_ROSTER_PASS_NO_NATIVE");
}
