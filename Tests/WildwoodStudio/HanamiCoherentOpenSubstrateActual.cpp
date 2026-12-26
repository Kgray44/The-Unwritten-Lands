#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiTerrainGeomorphology.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiGroundMicroGeometry.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiArtOpenSubstrate.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
namespace W=WildwoodStudio;namespace H=Unwritten::Hanami;namespace O=W::HanamiArtOpenSubstrate;
static void Check(bool Ok,const char* M){if(!Ok){std::fprintf(stderr,"FAIL %s\n",M);std::exit(1);}}
static W::TerrainSample Physical(const W::AdaptiveMesh& Mesh,double X,double Y){
 const auto Q=Mesh.Query(X,Y);W::TerrainSample P;if(!Q.Valid)return P;
 P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;
}
static void Test(std::uint64_t Seed,const W::PhysicalMeso::Sources& Src){
 W::TerrainRecipe T;T.Seed=Seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.CellM=4.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
 W::TerrainField Historical,Field;Check(Historical.Build(T),"historical physical");T.ContinuousDryValley=T.NaturalInletBanks=T.NaturalDryLandforms=true;Check(Field.Build(T),"actual same V9 field");const auto& L=Field.GetRosewaterLayout();
 const auto Source=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};const auto Walk=W::Rosewater::FindWalk(L,Source);Check(Walk.Found&&Walk.MeadowFound,"actual authored route");
 const auto Pt=[](const W::Rosewater::Point& P){return H::Point{P.X,P.Y,P.Z};};H::RegionAnchors R;R.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
 R.IslandCrown=Pt(L.IslandCrown);R.Ridge=Pt(L.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));const auto Outlet=L.Local(L.OutletSill.X,L.OutletSill.Y);
 for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto Pnt=L.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(Pnt.X,Pnt.Y);if(H::Dry(Q)){R.OutletBank={Pnt.X,Pnt.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
 const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,L,Source);Check(Recipe&&Recipe->Name=="rosewater-hollow-v9-natural-landforms","exact named recipe");
 W::BiomePopulation::Frozen Biome;Check(Biome.Begin(*Recipe,T,H::YoshinoLineage,true,true),"exact mapped woodland arm");
 W::AdaptiveMesh M;W::AdaptivePlan MP;W::PhysicalGroundRelief::Stats Macro;W::ForestHummocks::Stats Hummocks;W::PhysicalMeso::Stats Meso;W::MesoHummockComposition::Stats Composition;
 Check(W::BuildStudioAdaptive(Field,M,MP,W::StudioAdaptiveTriangleBudget,&Macro,&Src,&Meso,&Hummocks,&Historical,true,&Composition,true),"exact deep physical baseline");
 const auto Route=W::HanamiTerrainGeomorphology::ProtectActualWalk(M,Field);W::HanamiTerrainGeomorphology::Stats Geo;Check(Route.Valid&&W::HanamiTerrainGeomorphology::Apply(M,Seed,Route,Geo),"actual deep geomorph");
 W::AdaptiveMesh::MicroStats Micro;Check(W::HanamiGroundMicroGeometry::Apply(M,Src,Seed,Micro),"actual deep micro geometry");
 Check(M.ClassifyHabitat([&](const W::AdaptiveVertex& V,W::AdaptiveHabitat& Q){W::TerrainSample P;P.Valid=true;P.HeightM=V.HeightM;P.WaterSurfaceM=V.WaterM;P.WaterDepthM=std::max(0.,P.WaterSurfaceM-P.HeightM);P.Wet=P.WaterDepthM>.025;P.Channel=V.Channel&&P.Wet;P.DrainageDistanceM=V.DrainageM;P.NormalX=V.NX;P.NormalY=V.NY;P.NormalZ=V.NZ;if(!Field.ClassifySurface(P,M.X(V),M.Y(V)))return false;Q.Moisture=float(P.Moisture);Q.Canopy=float(P.CanopyPotential);Q.Fern=float(P.FernPotential);Q.Rock=float(P.RockPotential);Q.Exposure=float(P.Exposure);return true;}),"same native habitat reclassification");
 unsigned Dry=0,Wet=0,Rock=0,DeepShade=0,Prior25=0,Prior50=0,New25=0,New50=0,DenseKept=0,OpenIncreased=0,BoundaryExcluded=0,BoundaryDryMesh=0,BoundaryDryMapped=0;double OldSum=0.,NewSum=0.,OldShade=0.,NewShade=0.,ContinuitySum=0.;unsigned QGain[4]{},ContinuityGain[4]{},Continuity25=0,Continuity50=0;
 for(int Y=-256;Y<=256;Y+=4)for(int X=-256;X<=256;X+=4){
  // Exact native StudioWorld::Query refuses |X| or |Y| >= StudioExtent.
  // The adaptive mesh alone admits some boundary vertices; report those
  // actual mesh points instead of silently changing the historical count.
  const auto P0=Physical(M,X,Y);const bool Outside=std::abs(X)>=256||std::abs(Y)>=256;
  if(Outside){++BoundaryExcluded;if(P0.Valid&&!P0.Wet&&!P0.Channel&&!P0.Pond&&P0.WaterDepthM<=.001){++BoundaryDryMesh;const auto B0=Biome.Sample(Field,X,Y,P0);const bool Mapped0=B0.Valid&&B0.Biome.Active;BoundaryDryMapped+=Mapped0;std::printf("ACTUAL_COHERENT_OPEN_NATIVE_BOUNDARY_EXCLUDED seed=%llx x_m=%d y_m=%d mesh_valid=1 mapped=%d native_query_valid=0 actual_height_m=%.6f actual_depth_m=%.6f\n",(unsigned long long)Seed,X,Y,int(Mapped0),P0.HeightM,P0.WaterDepthM);}}
  const auto P=Outside?W::TerrainSample{}:P0;const auto B=Biome.Sample(Field,X,Y,P);const bool IsDry=P.Valid&&!P.Wet&&!P.Channel&&!P.Pond&&P.WaterDepthM<=.001,Mapped=B.Valid&&B.Biome.Active;
  const W::HanamiTerrainSubstrate::Site S{IsDry,Mapped,P.Moisture,P.RockPotential,P.NormalZ,P.Slope,P.DrainageDistanceM,Mapped?B.CanopyPotential:P.CanopyPotential,Mapped?B.Biome.Grass:0.,Mapped?B.Biome.Litter:0.};
  const auto N=O::Coherent(S,Mapped?B.Biome.Density:0.,Mapped?B.Biome.Closure:0.);Check(N.Valid,"finite actual habitat");
  const auto C=O::ContinuousMeadow(S,Mapped?B.Biome.Density:0.,Mapped?B.Biome.Closure:0.);Check(C.Valid&&C.Canopy==N.Canopy&&C.Woodland==N.Woodland&&C.Meadow+1.e-12>=N.Meadow,"same mapped canopy/wood, no lost eligible meadow");
  if(!IsDry||!Mapped){Check(N.Meadow==0.&&N.Woodland==0.&&C.Meadow==0.,"wet/unmapped not recolored");++Wet;continue;}++Dry;
  if(S.Rock>=.72||S.Slope>=.85||S.NormalZ<=.74)Check(C.Meadow==0.,"same actual exposed/steep hard protection");
  if(N.Canopy>=.57)Check(C.Meadow==N.Meadow,"no new shade grass");
  ContinuitySum+=C.Meadow;Continuity25+=C.Meadow>=.25;Continuity50+=C.Meadow>=.5;if(C.Meadow>=N.Meadow+.1)++ContinuityGain[unsigned(X>=0)+2u*unsigned(Y>=0)];

  const double Old=O::Meadow(S);Prior25+=Old>=.25;Prior50+=Old>=.5;New25+=N.Meadow>=.25;New50+=N.Meadow>=.5;OldSum+=Old;NewSum+=N.Meadow;OldShade+=S.Canopy;NewShade+=N.Canopy;
  Check(N.Meadow+1.e-12>=Old,"prior eligible meadow retained");
  if(S.Rock>=.72||S.Slope>=.85||S.NormalZ<=.74){++Rock;Check(N.Meadow==0.,"true hard rock/steep protected");}
  if(S.Canopy>=.65&&B.Biome.Density>=.68&&B.Biome.Closure>=.65){++DeepShade;DenseKept+=N.Canopy>=.65-1.e-12;Check(N.Canopy>=.65-1.e-12,"dense woodland preserved");}
  if(N.Meadow>=Old+.15){++OpenIncreased;++QGain[unsigned(X>=0)+2u*unsigned(Y>=0)];}
 }
 std::printf("ACTUAL_COHERENT_OPEN_SUBSTRATE seed=%llx map=%llx vertices=%zu dry=%u wet_or_unmapped=%u hard_rock_steep=%u dense_wood=%u dense_kept=%u old25=%u new25=%u old50=%u new50=%u old_mean=%.8f new_mean=%.8f old_canopy_mean=%.8f new_canopy_mean=%.8f increased=%u quadrants=%u,%u,%u,%u native=0 optical=0\n",(unsigned long long)Seed,(unsigned long long)Biome.Fingerprint(),M.Vertices().size(),Dry,Wet,Rock,DeepShade,DenseKept,Prior25,New25,Prior50,New50,OldSum/Dry,NewSum/Dry,OldShade/Dry,NewShade/Dry,OpenIncreased,QGain[0],QGain[1],QGain[2],QGain[3]);std::fflush(stdout);
 std::printf("ACTUAL_LIVING_MEADOW_CONTINUITY seed=%llx previous25=%u current25=%u previous50=%u current50=%u previous_mean=%.8f current_mean=%.8f gain_quadrants=%u,%u,%u,%u physical_roots=0 native=0 optical=0\n",(unsigned long long)Seed,New25,Continuity25,New50,Continuity50,NewSum/Dry,ContinuitySum/Dry,ContinuityGain[0],ContinuityGain[1],ContinuityGain[2],ContinuityGain[3]);std::fflush(stdout);
 Check(Continuity25>=New25&&Continuity50>=New50&&ContinuitySum>NewSum*1.08&&*std::min_element(std::begin(ContinuityGain),std::end(ContinuityGain))>5,"material extent improvement across all actual map quadrants; no wet/rock/shade override");
 std::printf("ACTUAL_COHERENT_OPEN_NATIVE_DOMAIN seed=%llx excluded_boundary=%u dry_mesh_boundary=%u dry_mapped_boundary=%u native_dry=%u\n",(unsigned long long)Seed,BoundaryExcluded,BoundaryDryMesh,BoundaryDryMapped,Dry);std::fflush(stdout);
 Check(BoundaryExcluded==512,"exact 129x129 native signed boundary");
 if(Seed==UINT64_C(0x48414e414d493031))Check(BoundaryDryMapped==2&&Biome.Fingerprint()==UINT64_C(0xaf3be1684a3094dd)&&M.Vertices().size()==834682&&Dry==14581&&Prior25==1582&&Prior50==782,"exact actual 049a grid baseline map/mesh/role counts");
 Check(Dry>10000&&Rock>100&&Wet>100&&DeepShade>100&&New50>=Prior50+300&&NewSum>OldSum*1.3&&OpenIncreased>500&&*std::min_element(std::begin(QGain),std::end(QGain))>20,"material opportunity increases across world, dense/rock/wet retained");
}
int main(int argc,char** argv){
 Check(argc==2,"exact private source height");std::ifstream f(argv[1],std::ios::binary);Check(bool(f),"actual source file");std::vector<unsigned char> Bytes((std::istreambuf_iterator<char>(f)),{});Check(Bytes.size()==4u*3u*128u*128u*2u,"exact raw source bytes");
 W::PhysicalMeso::Sources Src;const std::array<std::array<double,3>,3> P{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};std::vector<std::uint16_t> V(128*128);
 for(unsigned K=0;K<3;++K){std::size_t i=std::size_t(K)*3*128*128*2;for(auto& Q:V){Q=std::uint16_t(Bytes[i])|(std::uint16_t(Bytes[i+1])<<8);i+=2;}Check(Src.Maps[K].Set(P[K][0],P[K][1],P[K][2],V.data()),"exact current source");}
 Check(Src.Valid(),"source closure");Test(UINT64_C(0x48414e414d493031),Src);Test(UINT64_C(0x48414e414d493032),Src);
 std::puts("ACTUAL_COHERENT_OPEN_SUBSTRATE_MAP_PASS_NO_NATIVE_OR_OPTICAL");
}
