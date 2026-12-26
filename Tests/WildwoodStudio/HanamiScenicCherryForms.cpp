#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <map>
#include <unordered_map>
#include <bit>
#include <string>
namespace W=WildwoodStudio;namespace A=W::ForestArt;namespace H=Unwritten::Hanami;namespace Y=W::YoshinoBC;
static void Test(std::uint64_t Seed,const char* metrics,const W::PhysicalMeso::Sources& Meso){std::ifstream Stream(metrics);std::string Head;std::getline(Stream,Head);assert(Head=="role variant width_m depth_m height_m");
 A::CrownMetrics M{{10.050,10.137,7.001},{5.304,3.927,2.764}};unsigned RoleId=0,V=0,Rows=0;double Width=0.,Depth=0.,Height=0.;
 while(Stream>>RoleId>>V>>Width>>Depth>>Height){assert(RoleId<unsigned(A::Role::Count)&&V<17&&!M.Scans[RoleId][V].Valid());M.Scans[RoleId][V]={Width,Depth,Height};assert(M.Scans[RoleId][V].Valid());++Rows;}
 assert(Rows==78&&Stream.eof()&&M.Scan(A::Role::Yoshino,0)&&M.Scan(A::Role::AspenYoung,0)&&M.Scan(A::Role::ShrubMiddle,0));
 M.CC0Production=true;M.SpatialLayers=true;M.GeologicalLayers=true;M.Yoshino=true;M.YoshinoProxyRadiusM=.11;M.YoshinoProxyHalfHeightM=.18;M.YoshinoProxyEmbedM=.06;M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;M.HanamiWoodlandExpansion=true;M.HanamiSpringCarpetArt=true;
 M.Scans[unsigned(A::Role::Yoshino)][1]={9.69494018,9.00286988,7.31862915};M.Scans[unsigned(A::Role::Yoshino)][2]={3.93316498,4.19836120,3.82792664};
 W::TerrainRecipe T;T.Seed=Seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;T.CellM=4.;
 W::TerrainField Historical,F;assert(Historical.Build(T));T.ContinuousDryValley=true;T.NaturalInletBanks=true;assert(F.Build(T));const auto& L=F.GetRosewaterLayout();M.YoshinoLandmarkX=L.IslandCrown.X;M.YoshinoLandmarkY=L.IslandCrown.Y;
 const auto Source=[&](double X,double Z){return F.SampleMesh(X,Z,1.);};const auto Walk=W::Rosewater::FindWalk(L,Source);assert(Walk.Found&&Walk.MeadowFound);
 const auto Pt=[](const W::Rosewater::Point& P){return H::Point{P.X,P.Y,P.Z};};H::RegionAnchors R;R.First.Approach=Pt(Walk.Approach);R.First.Grove=Pt(Walk.Grove);R.First.Bank=Pt(Walk.Bank);R.First.WetReach=Pt(Walk.WetReach);R.First.Meadow=Pt(Walk.Meadow);R.First.Found=Walk.Found;R.First.MeadowFound=Walk.MeadowFound;
 R.IslandCrown=Pt(L.IslandCrown);R.Ridge=Pt(L.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));
 const auto Outlet=L.Local(L.OutletSill.X,L.OutletSill.Y);for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto P=L.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(P.X,P.Y);if(H::Dry(Q)){R.OutletBank={P.X,P.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
 const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,L,Source);assert(Recipe);W::BiomePopulation::Frozen Population;assert(Population.Begin(*Recipe,T,H::YoshinoLineage,true,true));
 W::AdaptiveMesh Mesh;W::AdaptivePlan MP;W::PhysicalGroundRelief::Stats Macro;W::ForestHummocks::Stats Hummocks;W::PhysicalMeso::Stats MesoStats;W::MesoHummockComposition::Stats Composition;assert(W::BuildStudioAdaptive(F,Mesh,MP,W::StudioAdaptiveTriangleBudget,&Macro,&Meso,&MesoStats,&Hummocks,&Historical,true,&Composition));
 const auto Physical=[&](double X,double Z){W::TerrainSample P;const auto Q=Mesh.Query(X,Z);if(!Q.Valid)return W::TerrainSample{};P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
 const auto Distance=[](double X,double Z,const H::Point& P,const H::Point& Q){const double DX=Q.X-P.X,DY=Q.Y-P.Y;const double U=std::clamp(((X-P.X)*DX+(Z-P.Y)*DY)/(DX*DX+DY*DY),0.,1.);return std::hypot(X-P.X-U*DX,Z-P.Y-U*DY);};
 const auto Clear=[&](const A::Placement& P){if(std::hypot(P.X-R.First.Approach.X,P.Y-R.First.Approach.Y)<=2.+P.HeelRadiusM)return false;return (P.Interaction!=A::Contact::Trunk&&P.Interaction!=A::Contact::Obstacle)||(Distance(P.X,P.Y,R.First.Approach,R.First.Grove)>=.9+P.HeelRadiusM&&Distance(P.X,P.Y,R.First.Grove,R.First.Bank)>=.9+P.HeelRadiusM);};
 struct Coord{std::uint64_t X,Z;bool operator==(const Coord&)const=default;};struct Hash{std::size_t operator()(Coord K)const{return std::size_t(A::Mix(K.X^A::Mix(K.Z)));}};std::unordered_map<Coord,A::Site,Hash> Cache;
 const auto Sample=[&](double X,double Z){const Coord K{std::bit_cast<std::uint64_t>(X),std::bit_cast<std::uint64_t>(Z)};if(const auto I=Cache.find(K);I!=Cache.end())return I->second;auto S=Population.Sample(F,X,Z,Physical(X,Z),true);Cache.emplace(K,S);return S;};
 std::set<std::pair<int,int>> Tiles;for(const auto& P:{R.First.Approach,R.First.Grove,R.First.Bank,R.First.Meadow,R.IslandCrown,R.Ridge}){const int TX=int(std::floor(P.X/A::TileM)),TY=int(std::floor(P.Y/A::TileM));for(int DY=-2;DY<=2;++DY)for(int DX=-2;DX<=2;++DX)if(std::abs(TX+DX)<16&&std::abs(TY+DY)<16)Tiles.emplace(TX+DX,TY+DY);}
 auto Trial=M;Trial.YoshinoBC=true;Trial.YoshinoCGapStock=true;Trial.HanamiScenicForms=true;
 const auto XY=[](const H::Point& p){return W::HanamiScenicCherry::XY{p.X,p.Y};};
 // Shoulder is the actual existing planned grove-bank approach midpoint;
 // it is a spatial study proxy, not a claim of an observed rock reveal.
 Trial.ScenicAnchors={true,XY(R.First.Approach),XY(R.First.Grove),{(R.First.Grove.X+R.First.Bank.X)*.5,(R.First.Grove.Y+R.First.Bank.Y)*.5},XY(R.First.Bank),XY(R.IslandCrown),XY(R.First.Meadow),XY(R.Ridge)};
 assert(Trial.ScenicAnchors.Valid());
 unsigned BC=0,OriginalA=0,LandmarkA=0;std::array<unsigned,8> SceneA{},SceneB{},Mixed{};
 std::set<std::uint64_t> IDs;
 for(const auto& Tile:Tiles){
  const auto Before=A::PlanTile(Population.Seed(T.Seed),Tile.first,Tile.second,Sample,Clear,&M,true,true,true,true);
  const auto After=A::PlanTile(Population.Seed(T.Seed),Tile.first,Tile.second,Sample,Clear,&Trial,true,true,true,true);
  std::map<std::uint64_t,A::Placement> Old;
  for(const auto& P:Before.Items)if(P.Group==A::Assembly::Canopy||P.Group==A::Assembly::Midstory)Old.emplace(P.Id,P);
  unsigned Count=0;for(const auto& P:After.Items)if(P.Group==A::Assembly::Canopy||P.Group==A::Assembly::Midstory){
   ++Count;assert(Old.contains(P.Id));const auto& Prior=Old.at(P.Id);assert(P.X==Prior.X&&P.Y==Prior.Y&&P.Yaw==Prior.Yaw&&P.Group==Prior.Group);
   const auto scene=W::HanamiScenicCherry::At(Trial.ScenicAnchors,P.X,P.Y);const auto sceneId=unsigned(scene);
   if(P.Kind!=A::Role::Yoshino){assert(P==Prior);Mixed[sceneId]+=unsigned(A::Mature(P.Kind));continue;}
   if(P.Variant==0){++OriginalA;++SceneA[sceneId];assert(P==Prior);if(P.Id==A::Mix(A::Mix(Population.Seed(T.Seed)^UINT64_C(0x35e827a8b6c0db21))))++LandmarkA;continue;}
   assert(P.Variant==Y::B&&Prior.Kind==A::Role::Yoshino&&Prior.Variant==0&&P.Scale==1.&&P.HeelRadiusM>=Prior.HeelRadiusM);
   assert(scene!=W::HanamiScenicCherry::Relationship::Island&&scene!=W::HanamiScenicCherry::Relationship::MixedApproach&&scene!=W::HanamiScenicCherry::Relationship::Meadow);
   const auto S=Sample(P.X,P.Y);assert(S.Valid&&!S.Wet&&!S.Channel&&S.WaterDepthM<=.001&&S.NormalZ>=.995&&Clear(P)&&IDs.insert(P.Id).second);
   for(unsigned Q=0;Q<8;++Q){const double Ang=Q*A::Pi/4.;const auto Rm=Sample(P.X+.35*std::cos(Ang),P.Y+.35*std::sin(Ang));assert(Rm.Valid&&!Rm.Wet&&!Rm.Channel&&Rm.WaterDepthM<=.001&&Rm.NormalZ>=.995&&std::abs(Rm.HeightM-S.HeightM)<=.025);}
   assert(Y::Exact(P.Variant,{P.YoshinoProxyRadiusM,P.YoshinoProxyHalfHeightM,P.EmbedM,.35,P.YoshinoBCOffsetX,P.YoshinoBCOffsetY}));
   ++BC;++SceneB[sceneId];
  }assert(Count==Old.size());Cache.clear();
 }
 const auto Lake=Physical(L.LakeCenter.X,L.LakeCenter.Y),Island=Physical(L.IslandCrown.X,L.IslandCrown.Y);
 assert(Lake.Valid&&Lake.Wet&&Lake.WaterDepthM>.08&&Island.Valid&&!Island.Wet&&!Island.Channel);
 for(unsigned I=0;I<8;++I)std::fprintf(stderr,"HANAMI_SCENIC_BAND seed=%llu band=%u matureA=%u secondaryB=%u mixed=%u source_only=1\n",static_cast<unsigned long long>(Seed),I,SceneA[I],SceneB[I],Mixed[I]);
 std::fprintf(stderr,"HANAMI_SCENIC_FORMS seed=%llu tiles=%zu B=%u retained_A=%u landmark_A=%u actual_white=0 native=0 optical=0\n",static_cast<unsigned long long>(Seed),Tiles.size(),BC,OriginalA,LandmarkA);
 assert(BC>0&&OriginalA>BC&&LandmarkA==1);
}
int main(int argc,char** argv){
 assert(argc==3);std::ifstream f(argv[2],std::ios::binary);assert(f);
 std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)),{});assert(bytes.size()==4u*3u*128u*128u*2u);
 W::PhysicalMeso::Sources meso;const std::array<std::array<double,3>,3> P{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};
 std::vector<std::uint16_t> data(128*128);for(unsigned K=0;K<3;++K){std::size_t i=std::size_t(K)*3*128*128*2;for(auto& Q:data){Q=std::uint16_t(bytes[i])|(std::uint16_t(bytes[i+1])<<8);i+=2;}assert(meso.Maps[K].Set(P[K][0],P[K][1],P[K][2],data.data()));}
 assert(meso.Valid());Test(UINT64_C(0x48414e414d493031),argv[1],meso);Test(UINT64_C(0x48414e414d493032),argv[1],meso);
}
