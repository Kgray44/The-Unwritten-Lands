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
 // Actual StudioWorld bound admits -16..15 on both signed axes.
 // Exhaustive all 1024 tile plans; no approximate habitat filter or changed ecology.
 std::set<std::pair<int,int>> Tiles;
 for(int TY=-16;TY<16;++TY)for(int TX=-16;TX<16;++TX)Tiles.emplace(TX,TY);
 assert(Tiles.size()==1024);
 auto Trial=M;Trial.YoshinoBC=true;unsigned BC=0,CC=0,OriginalA=0;
 struct Gates{unsigned Stock=0,Habitat=0,Dry=0,Flat=0,Moisture=0,Age=0,Peripheral=0,Exposure=0,Seat=0,Lottery=0,PhysicalOnly=0;};Gates BG,CG;
 const auto Inspect=[&](const A::Placement& P,Gates& G,bool IsB){
   ++G.Stock;const auto S=Sample(P.X,P.Y);
   // Independently quantify physically feasible roots BEFORE ecological masks,
   // without admitting any different root or weakening the actual rule.
   bool PhysicalSeat=A::Safe(S,.10,3.)&&!S.Wet&&!S.Channel&&S.WaterDepthM<=.001&&S.NormalZ>=.995&&Clear(P);
   for(unsigned Q=0;PhysicalSeat&&Q<8;++Q){const double Ang=Q*A::Pi/4.;const auto Rm=Sample(P.X+.35*std::cos(Ang),P.Y+.35*std::sin(Ang));PhysicalSeat=A::Safe(Rm,.10,3.)&&!Rm.Wet&&!Rm.Channel&&Rm.WaterDepthM<=.001&&Rm.NormalZ>=.995&&std::abs(Rm.HeightM-S.HeightM)<=.025;}
   if(PhysicalSeat){++G.PhysicalOnly;std::printf("BC_ACTUAL_PHYSICAL_ONLY role=%s id=%llu xy=%.6f,%.6f share=%.6f age=%.6f interior=%.6f core=%.6f exposure=%.6f moisture=%.6f rock=%.6f normal=%.9f\n",IsB?"B":"C",static_cast<unsigned long long>(P.Id),P.X,P.Y,S.Biome.YoshinoShare,S.Biome.Age,S.Biome.SignatureDistrictInterior,S.Biome.SignatureCore,S.Exposure,S.Moisture,S.RockPotential,S.NormalZ);}
   if(!S.Biome.Active||!Y::LineageHabitat(IsB?Y::B:Y::C,S.Biome.YoshinoShare,S.Biome.Age,S.Biome.SignatureDistrictInterior,S.Biome.SignatureCore))return;++G.Habitat;
   if(!A::Safe(S,.10,3.)||S.Wet||S.Channel||S.WaterDepthM>.001)return;++G.Dry;
   if(S.NormalZ<.995)return;++G.Flat;
   if(S.Moisture<.28||S.Moisture>.90||S.RockPotential>.52)return;++G.Moisture;
   if(S.Biome.Age>.72||(IsB&&S.Biome.Age<.20))return;++G.Age;
   if(IsB&&(S.Biome.SignatureDistrictInterior>=.50||S.Biome.SignatureCore>=.40)&&!Y::InteriorCohort(Y::B,S.Biome.YoshinoShare,S.Biome.Age,S.Biome.SignatureDistrictInterior,S.Biome.SignatureCore))return;++G.Peripheral;
   if(IsB&&(S.Exposure<.18||S.Exposure>.78))return;++G.Exposure;
   for(unsigned Q=0;Q<8;++Q){const double Ang=Q*A::Pi/4.;const auto Rm=Sample(P.X+.35*std::cos(Ang),P.Y+.35*std::sin(Ang));if(!A::Safe(Rm,.10,3.)||Rm.Wet||Rm.Channel||Rm.WaterDepthM>.001||Rm.NormalZ<.995||std::abs(Rm.HeightM-S.HeightM)>.025)return;}
   ++G.Seat;
   if(IsB?A::Unit(P.Id^UINT64_C(0x594f5348494e4f42))>=.32:A::Unit(P.AssemblyId^UINT64_C(0x594f5348494e4f43))>=.46)return;
   ++G.Lottery;std::printf("BC_ACTUAL_BASELINE_SEAT variant=%u id=%llu xy=%.6f,%.6f age=%.4f share=%.4f normal=%.6f\n",IsB?Y::B:Y::C,static_cast<unsigned long long>(P.Id),P.X,P.Y,S.Biome.Age,S.Biome.YoshinoShare,S.NormalZ);
 };
 const auto Print=[](const char* Name,const Gates& G){std::printf("BC_ACTUAL_GATE %s stock=%u share=%u safe=%u flat=%u moisture=%u age=%u cohort=%u exposure=%u seat=%u lottery=%u physical_only=%u\n",Name,G.Stock,G.Habitat,G.Dry,G.Flat,G.Moisture,G.Age,G.Peripheral,G.Exposure,G.Seat,G.Lottery,G.PhysicalOnly);};std::set<std::uint64_t> IDs;unsigned Processed=0;
 for(const auto& Tile:Tiles){const auto Before=A::PlanTile(Population.Seed(T.Seed),Tile.first,Tile.second,Sample,Clear,&M,true,true,true,true);const auto After=A::PlanTile(Population.Seed(T.Seed),Tile.first,Tile.second,Sample,Clear,&Trial,true,true,true,true);
  std::map<std::uint64_t,A::Placement> Old;for(const auto& P:Before.Items)if(P.Group==A::Assembly::Canopy||P.Group==A::Assembly::Midstory){Old.emplace(P.Id,P);if(P.Kind==A::Role::Yoshino&&P.Variant==0)Inspect(P,BG,true);else if(P.Kind==A::Role::AspenYoung)Inspect(P,CG,false);}
  unsigned Count=0;for(const auto& P:After.Items)if(P.Group==A::Assembly::Canopy||P.Group==A::Assembly::Midstory){++Count;assert(Old.contains(P.Id));const auto& Prior=Old.at(P.Id);assert(P.X==Prior.X&&P.Y==Prior.Y&&P.Yaw==Prior.Yaw&&P.Group==Prior.Group);if(P.Kind!=A::Role::Yoshino||!Y::Variant(P.Variant)){if(P.Kind==A::Role::Yoshino)++OriginalA;continue;}
   const auto S=Sample(P.X,P.Y);assert(S.Valid&&!S.Wet&&!S.Channel&&S.WaterDepthM<=.001&&S.NormalZ>=.995&&Clear(P)&&IDs.insert(P.Id).second);
   for(unsigned Q=0;Q<8;++Q){const double Ang=Q*A::Pi/4.;const auto Rm=Sample(P.X+.35*std::cos(Ang),P.Y+.35*std::sin(Ang));assert(Rm.Valid&&!Rm.Wet&&!Rm.Channel&&Rm.WaterDepthM<=.001&&Rm.NormalZ>=.995&&std::abs(Rm.HeightM-S.HeightM)<=.025);}
   assert(Y::Exact(P.Variant,{P.YoshinoProxyRadiusM,P.YoshinoProxyHalfHeightM,P.EmbedM,.35,P.YoshinoBCOffsetX,P.YoshinoBCOffsetY}));
   if(P.Variant==Y::B){assert(Prior.Kind==A::Role::Yoshino&&Prior.Variant==0);++BC;}else{assert(Prior.Kind==A::Role::AspenYoung);++CC;}
   std::printf("BC_ACTUAL_TERRAIN_CANDIDATE variant=%u tile=%d,%d id=%llu xy_m=%.6f,%.6f terrain_m=%.6f normal_z=%.9f age=%.6f\n",P.Variant,Tile.first,Tile.second,static_cast<unsigned long long>(P.Id),P.X,P.Y,S.HeightM,S.NormalZ,S.Biome.Age);
  }assert(Count==Old.size());Cache.clear();if(++Processed%128u==0)std::printf("BC_ACTUAL_SURVEY_PROGRESS %u/1024\n",Processed);
 }
 assert(Processed==1024);Print("B",BG);Print("C",CG);std::printf("BC_ACTUAL_TERRAIN tiles=%zu B=%u C=%u retained_A=%u native_render=0 native_collision=0\n",Tiles.size(),BC,CC,OriginalA);assert(BC>0&&CC>0&&OriginalA>BC);
}
