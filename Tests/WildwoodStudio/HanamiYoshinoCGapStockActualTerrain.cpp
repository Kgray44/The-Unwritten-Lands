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

 auto Trial=M;Trial.YoshinoBC=true;
 const auto Frozen=W::YoshinoCGap::PrepareStock(Population.Seed(T.Seed),Sample,Clear,Trial);
 assert(Frozen.Valid&&Frozen.Counts.Accepted==17);
 unsigned Accepted=0;std::set<std::uint64_t> Seen;
 for(const auto& [K,Rows]:Frozen.ByTile){
   const auto Original=A::PlanTile(Population.Seed(T.Seed),K.first,K.second,Sample,Clear,&Trial,true,true,true,true);
   auto Added=Original;assert(W::YoshinoCGap::AppendStock(Added,Frozen,true));assert(Added.Items.size()==Original.Items.size()+Rows.size());
   auto Near=Original;assert(W::YoshinoCGap::AppendStock(Near,Frozen,false));assert(Near.Items.size()==Original.Items.size());
   for(const auto& P:Original.Items){const auto I=std::find_if(Added.Items.begin(),Added.Items.end(),[&](const auto& Q){return Q.Id==P.Id;});assert(I!=Added.Items.end()&&I->Kind==P.Kind&&I->Variant==P.Variant&&I->X==P.X&&I->Y==P.Y&&I->Z==P.Z&&I->Scale==P.Scale);}
   for(const auto& Row:Rows){const auto& P=Row.Item;assert(P.OriginalVisualRole==A::Role::Count&&P.Variant==Y::C&&P.Scale==1.&&Row.CanopyLight>=.23&&Row.GroundLight>=.23&&Seen.insert(P.Id).second);++Accepted;}
   Cache.clear();
 }
 assert(Accepted+Frozen.BudgetRejected==Frozen.Counts.Accepted&&Accepted>0);
 std::printf("C_GAP_FROZEN_STOCK accepted=%u budget_rejected=%u proposed=%u tiles=%zu canonical_parity=1 source_only=1\n",Accepted,Frozen.BudgetRejected,Frozen.Counts.Accepted,Frozen.ByTile.size());
}
