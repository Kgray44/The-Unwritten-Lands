#include "../../Source/UnwrittenLands/WildwoodStudio/YoshinoCGapSurvey.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <set>
#include <map>
#include <unordered_map>
#include <bit>
#include <string>
namespace W=WildwoodStudio;namespace A=W::ForestArt;namespace H=Unwritten::Hanami;namespace Y=W::YoshinoBC;
int main(int argc,char** argv){
 std::setvbuf(stdout,nullptr,_IONBF,0);assert(argc==2);std::ifstream Stream(argv[1]);std::string Head;std::getline(Stream,Head);assert(Head=="role variant width_m depth_m height_m");
 A::CrownMetrics M{{10.050,10.137,7.001},{5.304,3.927,2.764}};unsigned RoleId=0,V=0,Rows=0;double Width=0.,Depth=0.,Height=0.;
 while(Stream>>RoleId>>V>>Width>>Depth>>Height){assert(RoleId<unsigned(A::Role::Count)&&V<17&&!M.Scans[RoleId][V].Valid());M.Scans[RoleId][V]={Width,Depth,Height};assert(M.Scans[RoleId][V].Valid());++Rows;}
 assert(Rows==78&&Stream.eof()&&M.Scan(A::Role::Yoshino,0)&&M.Scan(A::Role::AspenYoung,0)&&M.Scan(A::Role::ShrubMiddle,0));
 M.CC0Production=true;M.SpatialLayers=true;M.GeologicalLayers=true;M.Yoshino=true;M.YoshinoProxyRadiusM=.11;M.YoshinoProxyHalfHeightM=.18;M.YoshinoProxyEmbedM=.06;M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;
 M.Scans[unsigned(A::Role::Yoshino)][1]={9.69494018,9.00286988,7.31862915};M.Scans[unsigned(A::Role::Yoshino)][2]={3.93316498,4.19836120,3.82792664};
 W::TerrainRecipe T;T.Seed=0x48414e414d493031ull;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
 W::TerrainField F;assert(F.Build(T));const auto& L=F.GetRosewaterLayout();M.YoshinoLandmarkX=L.IslandCrown.X;M.YoshinoLandmarkY=L.IslandCrown.Y;
 const auto Source=[&](double X,double Z){return F.SampleMesh(X,Z,1.);};const auto Walk=W::Rosewater::FindWalk(L,Source);assert(Walk.Found&&Walk.MeadowFound);
 const auto Pt=[](const W::Rosewater::Point& P){return H::Point{P.X,P.Y,P.Z};};H::RegionAnchors R;R.First.Approach=Pt(Walk.Approach);R.First.Grove=Pt(Walk.Grove);R.First.Bank=Pt(Walk.Bank);R.First.WetReach=Pt(Walk.WetReach);R.First.Meadow=Pt(Walk.Meadow);R.First.Found=Walk.Found;R.First.MeadowFound=Walk.MeadowFound;
 R.IslandCrown=Pt(L.IslandCrown);R.Ridge=Pt(L.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));
 const auto Outlet=L.Local(L.OutletSill.X,L.OutletSill.Y);for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto P=L.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(P.X,P.Y);if(H::Dry(Q)){R.OutletBank={P.X,P.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
 const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,L,Source);assert(Recipe);W::BiomePopulation::Frozen Population;assert(Population.Begin(*Recipe,T,H::YoshinoLineage,true));
 W::AdaptiveMesh Mesh;W::AdaptivePlan MP;assert(W::BuildStudioAdaptive(F,Mesh,MP));
 const auto Physical=[&](double X,double Z){W::TerrainSample P;const auto Q=Mesh.Query(X,Z);if(!Q.Valid)return W::TerrainSample{};P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
 const auto Distance=[](double X,double Z,const H::Point& P,const H::Point& Q){const double DX=Q.X-P.X,DY=Q.Y-P.Y;const double U=std::clamp(((X-P.X)*DX+(Z-P.Y)*DY)/(DX*DX+DY*DY),0.,1.);return std::hypot(X-P.X-U*DX,Z-P.Y-U*DY);};
 const auto Clear=[&](const A::Placement& P){if(std::hypot(P.X-R.First.Approach.X,P.Y-R.First.Approach.Y)<=2.+P.HeelRadiusM)return false;return (P.Interaction!=A::Contact::Trunk&&P.Interaction!=A::Contact::Obstacle)||(Distance(P.X,P.Y,R.First.Approach,R.First.Grove)>=.9+P.HeelRadiusM&&Distance(P.X,P.Y,R.First.Grove,R.First.Bank)>=.9+P.HeelRadiusM);};
 struct Coord{std::uint64_t X,Z;bool operator==(const Coord&)const=default;};struct Hash{std::size_t operator()(Coord K)const{return std::size_t(A::Mix(K.X^A::Mix(K.Z)));}};std::unordered_map<Coord,A::Site,Hash> Cache;
 const auto Sample=[&](double X,double Z){const Coord K{std::bit_cast<std::uint64_t>(X),std::bit_cast<std::uint64_t>(Z)};if(const auto I=Cache.find(K);I!=Cache.end())return I->second;auto S=Population.Sample(F,X,Z,Physical(X,Z));Cache.emplace(K,S);return S;};

 // Exact current actual full signed world canonical far stock. Existing B
 // remains valid but C substitution is held; no old ID or role is changed.
 auto Trial=M;Trial.YoshinoBC=true;
 std::vector<A::Placement> Crowns,Midstory,Obstacles;std::set<std::uint64_t> Canonical;
 unsigned BC=0,CC=0,OriginalA=0;
 for(int TY=-16;TY<16;++TY)for(int TX=-16;TX<16;++TX){
  const auto P=A::PlanTile(Population.Seed(T.Seed),TX,TY,Sample,Clear,&Trial,true,true,true,true);
  for(const auto& Q:P.Items){
   assert(Canonical.insert(Q.Id).second);
   if(Q.Group==A::Assembly::Canopy){Crowns.push_back(Q);if(Q.Kind==A::Role::Yoshino){if(Q.Variant==Y::B)++BC;else if(Q.Variant==0)++OriginalA;}}
   else if(Q.Group==A::Assembly::Midstory){Midstory.push_back(Q);if(Q.Kind==A::Role::Yoshino&&Q.Variant==Y::C)++CC;}
   else if(Q.Interaction==A::Contact::Obstacle||Q.Interaction==A::Contact::Trunk)Obstacles.push_back(Q);
  }Cache.clear();
 }
 assert(BC==10&&CC==0&&OriginalA==343);
 std::printf("C_GAP_CANONICAL B=%u C=%u A=%u crowns=%zu midstory=%zu obstacles=%zu\n",BC,CC,OriginalA,Crowns.size(),Midstory.size(),Obstacles.size());
 // Only actual candidate tiles invoke full near stock; no candidate can
 // suppress or replace an existing rooted, obstacle, or trunk placement.
 std::map<std::pair<int,int>,std::vector<A::Placement>> NearCache;
 const auto NearClear=[&](const A::Placement& P){
  const int TX=int(std::floor(P.X/A::TileM)),TY=int(std::floor(P.Y/A::TileM));
  for(int Y0=std::max(-16,TY-1);Y0<=std::min(15,TY+1);++Y0)for(int X0=std::max(-16,TX-1);X0<=std::min(15,TX+1);++X0){
   const std::pair<int,int> K{X0,Y0};auto I=NearCache.find(K);
   if(I==NearCache.end()){auto T0=A::PlanTile(Population.Seed(T.Seed),X0,Y0,Sample,Clear,&Trial,true,true,false,true);I=NearCache.emplace(K,std::move(T0.Items)).first;Cache.clear();}
   for(const auto& Q:I->second)if(Q.Id==P.Id||A::PhysicalConflict(P,Q))return false;
  }
  return !Canonical.contains(P.Id);
 };
 const auto R0=W::YoshinoCGap::Propose(Population.Seed(T.Seed),Sample,Clear,NearClear,Trial,Crowns,Midstory,Obstacles,256.);
 const auto& G=R0.Counts;
 std::printf("C_GAP_SURVEY sampled=%u habitat=%u seat=%u canopy_light=%u ground_light=%u far_clear=%u near_clear=%u accepted=%u near_tiles=%zu native_render=0 native_collision=0 production=0\n",G.Sampled,G.Habitat,G.Seat,G.CanopyLight,G.GroundLight,G.FarClear,G.NearClear,G.Accepted,NearCache.size());
 std::set<std::uint64_t> IDs;std::map<std::pair<int,int>,unsigned> PerTile;
 for(const auto& Q:R0.Candidates){const auto& P=Q.Item;
  assert(P.Kind==A::Role::Yoshino&&P.Variant==Y::C&&P.OriginalVisualRole==A::Role::Count&&P.Scale==1.&&P.Interaction==A::Contact::Trunk&&P.Group==A::Assembly::Midstory&&IDs.insert(P.Id).second&&!Canonical.contains(P.Id));
  assert(Q.CanopyLight>=.23&&Q.GroundLight>=.23&&W::YoshinoCGap::Habitat(Sample(P.X,P.Y))&&Clear(P)&&NearClear(P));
  const auto K=std::pair{int(std::floor(P.X/A::TileM)),int(std::floor(P.Y/A::TileM))};assert(++PerTile[K]<=W::YoshinoCGap::PerTileCap);
  for(const auto& Other:R0.Candidates)if(Other.Item.Id!=P.Id)assert(!A::PhysicalConflict(P,Other.Item));
  std::printf("C_GAP_CANDIDATE id=%llu tile=%d,%d xy=%.9f,%.9f z=%.9f canopy=%.9f ground=%.9f native_scale=1 new_stock=1 canonical_replaced=0\n",static_cast<unsigned long long>(P.Id),K.first,K.second,P.X,P.Y,P.Z,Q.CanopyLight,Q.GroundLight);
 }
 assert(G.Accepted==R0.Candidates.size()&&G.Accepted>0);
}
