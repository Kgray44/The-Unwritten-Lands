#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRiverSedimentFragments.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiTerrainGeomorphology.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiForestSoilMicrorelief.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedHydraulicAnchors.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiBankCutbanks.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiGroundMicroGeometry.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include <cassert>
#include <iomanip>
#include <set>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
namespace R=WildwoodStudio::RiverSuccession;
namespace W=WildwoodStudio;
namespace Sed=R::SedimentFragments;
static std::vector<Sed::Form> Forms(const char* Path){
 std::vector<Sed::Form> Out;
 for(unsigned I=1;I<=6;++I){const auto Tail=std::string("/fragment-0")+std::to_string(I)+".tsv";std::ifstream F(std::string(Path)+Tail);assert(F.good());Sed::Form M;unsigned N=0;
  F>>M.Id>>M.MinX>>M.MaxX>>M.MinY>>M.MaxY>>M.MinZ>>M.MaxZ>>M.Area>>N;
  for(unsigned K=0;K<N;++K){unsigned Rim=0;R::ThinSheetPoint P;F>>Rim>>P.Surface.X>>P.Surface.Y>>P.Surface.Lower>>P.Surface.Upper;assert(F.good()&&Rim<=1);P.Rim=Rim==1;M.Points.push_back(P);}
  std::ifstream Edges(std::string(Path)+std::string("/fragment-0")+std::to_string(I)+"-edges.tsv");assert(Edges.good());unsigned NE=0;Edges>>NE;for(unsigned K=0;K<NE;++K){std::array<R::ThinSheetAxis,2> E;for(auto& V:E)Edges>>V.X>>V.Y>>V.Z;assert(Edges.good());M.Edges.push_back(E);}
  assert(M.Id==I&&M.Points.size()==N&&M.Valid());
  double TopRim=-1.e9;unsigned Inside=0,Visible=0;for(const auto& P:M.Points)if(P.Rim)TopRim=std::max(TopRim,P.Surface.Upper);else ++Inside;
  double Buried=0.,Crest=0.;for(const auto& P:M.Points){Buried=std::max(Buried,TopRim-P.Surface.Lower);Crest=std::max(Crest,P.Surface.Upper-TopRim);if(!P.Rim)Visible+=unsigned(P.Surface.Upper-TopRim>=.003);}
  assert(Visible*2>=Inside&&Buried<=.03&&Crest<=.10);
  std::cout<<"SEDIMENT_CONTOUR_SOURCE_FLAT_VISIBILITY variant="<<I<<" visible="<<Visible<<" interior="<<Inside<<" burial="<<Buried<<" crest="<<Crest<<" unit_scale=1 actual_terrain_pending=1\n";
  Out.push_back(M);
 }return Out;
}
int main(int argc,char** argv){assert(argc==5);const std::string Mode(argv[4]);assert(Mode=="CONTROL_CURRENT"||Mode=="HUMAN_FROZEN_FIELD_POST_MACRO_PRE_CUTBANK_MICRO"||Mode=="HUMAN_FROZEN_FIELD_SOIL_POST_MACRO_PRE_CUTBANK_MICRO");const bool Soil=Mode=="HUMAN_FROZEN_FIELD_SOIL_POST_MACRO_PRE_CUTBANK_MICRO";const bool Human=Soil||Mode=="HUMAN_FROZEN_FIELD_POST_MACRO_PRE_CUTBANK_MICRO";const auto Models=Forms(argv[1]);
 std::ifstream Input(argv[2],std::ios::binary);assert(Input.good());std::vector<unsigned char> Bytes((std::istreambuf_iterator<char>(Input)),{});assert(Bytes.size()==4u*3u*128u*128u*2u);
 W::PhysicalMeso::Sources Src;const std::array<std::array<double,3>,3> Props{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};std::vector<std::uint16_t> Values(128*128);
 for(unsigned K=0;K<3;++K){std::size_t I=std::size_t(K)*3*128*128*2;for(auto& Q:Values){Q=std::uint16_t(Bytes[I])|(std::uint16_t(Bytes[I+1])<<8);I+=2;}assert(Src.Maps[K].Set(Props[K][0],Props[K][1],Props[K][2],Values.data()));}assert(Src.Valid());
 W::TerrainRecipe Recipe;Recipe.Seed=UINT64_C(0x48414e414d493031);Recipe.Version=W::RosewaterTerrainVersion;Recipe.HalfExtentM=256.;Recipe.CellM=4.;Recipe.ReliefM=84.;Recipe.MicroReliefM=.42;Recipe.FineReliefM=.055;
 W::TerrainField Historical,Field;assert(Historical.Build(Recipe));Recipe.ContinuousDryValley=true;Recipe.NaturalInletBanks=true;Recipe.NaturalDryLandforms=true;assert(Field.Build(Recipe));
 W::AdaptiveMesh Mesh;W::AdaptivePlan Plan;W::PhysicalGroundRelief::Stats G;W::ForestHummocks::Stats H;W::PhysicalMeso::Stats M;W::MesoHummockComposition::Stats Compose;
 assert(W::BuildStudioAdaptive(Field,Mesh,Plan,W::StudioAdaptiveTriangleBudget,&G,&Src,&M,&H,&Historical,true,&Compose,true));

 // Exact current 4e24 source, including signed geomorphology + cutbanks +
 // source-filtered real micro faces. No portable older V9 substitute.
 const auto Wet=W::BuildWaterMesh(Mesh,true);const auto Route=W::HanamiTerrainGeomorphology::ProtectActualWalk(Mesh,Field);assert(Route.Valid);
 W::HanamiTerrainGeomorphology::Stats Geom;assert(W::HanamiTerrainGeomorphology::Apply(Mesh,Recipe.Seed,Route,Geom));
 // Exact 978b order: source-conditioned dry curvature only AFTER the old
 // signed macro pass, BEFORE current independent bank cutbacks and micro.
 W::HanamiTerrainGeomorphology::Stats HumanStats;
 if(Human){const auto Before=Mesh.Indices();const auto BeforeWet=W::BuildWaterMesh(Mesh,true);const auto Design=W::HanamiHumanLandforms::Prepare(Mesh,Route,Recipe.Seed);assert(Design.PreserveFrozenField);const auto BeforeHuman=Mesh;
  assert(W::HanamiHumanLandforms::Apply(Mesh,Recipe.Seed,Design,HumanStats)&&Mesh.Indices()==Before&&W::ShoreBankMorphology::SameWet(BeforeWet,W::BuildWaterMesh(Mesh,true)));
  assert(HumanStats.Raised+HumanStats.Lowered>0);
   namespace HF=W::HanamiHumanLandforms;
   unsigned FrozenSamples=0;
   for(int I=0;I<=32;++I)for(double Side:{-.65,0.,.65}){
    const double Along=.5*I,X=HF::FrozenFieldStart.X+Along*HF::FrozenFieldDX-Side*HF::FrozenFieldDY,Y=HF::FrozenFieldStart.Y+Along*HF::FrozenFieldDY+Side*HF::FrozenFieldDX;
    const auto A=BeforeHuman.Query(X,Y),B=Mesh.Query(X,Y);
    assert(A.Valid&&B.Valid&&!A.Wet&&!B.Wet&&!A.Channel&&!B.Channel&&A.HeightM==B.HeightM&&A.WaterM==B.WaterM&&A.NX==B.NX&&A.NY==B.NY&&A.NZ==B.NZ);++FrozenSamples;
   }
   assert(FrozenSamples==99);std::cout<<"SEDIMENT_FROZEN_FIELD_SOURCE samples=99 exact_height_normal_wet=1\n";

 }
 if(Soil){
  namespace FSoil=W::HanamiForestSoilMicrorelief;
  const auto Before=Mesh.Indices();const auto Water=W::BuildWaterMesh(Mesh,true);std::vector<float> Heights;Heights.reserve(Mesh.Vertices().size());for(const auto& V:Mesh.Vertices())Heights.push_back(V.HeightM);
  const auto Design=FSoil::Prepare(Mesh,Route,Recipe.Seed);W::HanamiTerrainGeomorphology::Stats SoilStats;
  assert(FSoil::Apply(Mesh,Recipe.Seed,Design,SoilStats)&&Mesh.Indices()==Before&&W::ShoreBankMorphology::SameWet(Water,W::BuildWaterMesh(Mesh,true)));
  unsigned Above=0,Changed=0;for(std::size_t I=0;I<Mesh.Vertices().size();++I){const double Dz=double(Mesh.Vertices()[I].HeightM)-Heights[I];Above+=unsigned(std::abs(Dz)>=.05);Changed+=unsigned(std::abs(Dz)>.001);}
  assert(Design.Admitted==2622&&Changed==34127&&Above==1123); // actual bc9b seed1 evidence, not a guessed future value
  std::cout<<"SEDIMENT_FOREST_SOIL_SOURCE features="<<Design.Admitted<<" changed="<<Changed<<" above5cm="<<Above<<" exact_wet=1 same_topology=1\n";
 }
 W::HanamiBankCutbanks::Stats Cut;assert(W::HanamiBankCutbanks::Apply(Mesh,Field,Recipe.Seed,Cut));
 W::AdaptiveMesh::MicroStats Micro;assert(W::HanamiGroundMicroGeometry::Apply(Mesh,Src,Recipe.Seed,Micro));
 const auto Reclassify=[&](const W::AdaptiveVertex& V,W::AdaptiveHabitat& H0){
  W::TerrainSample Q;Q.Valid=true;Q.HeightM=V.HeightM;Q.WaterSurfaceM=V.WaterM;Q.WaterDepthM=std::max(0.,Q.WaterSurfaceM-Q.HeightM);Q.Wet=Q.WaterDepthM>.025;Q.Channel=V.Channel&&Q.Wet;
  Q.DrainageDistanceM=V.DrainageM;Q.NormalX=V.NX;Q.NormalY=V.NY;Q.NormalZ=V.NZ;
  if(!Field.ClassifySurface(Q,Mesh.X(V),Mesh.Y(V)))return false;
  H0.Moisture=float(Q.Moisture);H0.Canopy=float(Q.CanopyPotential);H0.Fern=float(Q.FernPotential);H0.Rock=float(Q.RockPotential);H0.Exposure=float(Q.Exposure);return true;
 };
 assert(Mesh.ClassifyHabitat(Reclassify)&&W::ShoreBankMorphology::SameWet(Wet,W::BuildWaterMesh(Mesh,true)));
 if(Human){namespace HF=W::HanamiHumanLandforms;unsigned Valid=0;
  for(int I=0;I<=16;++I)for(double Side:{-.65,0.,.65}){
   const double Along=double(I),X=HF::FrozenFieldStart.X+Along*HF::FrozenFieldDX-Side*HF::FrozenFieldDY,Y=HF::FrozenFieldStart.Y+Along*HF::FrozenFieldDY+Side*HF::FrozenFieldDX;
   const auto Q=Mesh.Query(X,Y);assert(Q.Valid&&!Q.Wet&&!Q.Channel&&Q.DepthM<=.001&&Q.DrainageM>=1.2&&Q.NZ>.5&&std::hypot(Q.NX,Q.NY)/Q.NZ<=.32&&Q.Rock<.70);++Valid;
  }
  assert(Valid==51);std::cout<<"SEDIMENT_FROZEN_FIELD_FINAL samples=51 actual_dry_width=1\n";
 }

 if(!Human)assert(Mesh.Vertices().size()==834682&&Mesh.Indices().size()/3==1667314&&Micro.Refined==83657&&Geom.Raised==408601&&Geom.Lowered==144193&&Cut.Positive==30131&&Cut.Negative==10052);
 assert(Micro.Refined>=2000&&Micro.Above2mm>=300&&Micro.PositiveTiles>=50);
 std::cout<<"SEDIMENT_TERRAIN_REPLAY recipe="<<Mode<<" vertices="<<Mesh.Vertices().size()<<" indices="<<Mesh.Indices().size()<<" human_raise="<<HumanStats.Raised<<" human_cut="<<HumanStats.Lowered<<" micro_refined="<<Micro.Refined<<" bank_raise="<<Cut.Positive<<" bank_cut="<<Cut.Negative<<" exact_wet=1\n"<<std::flush;
 std::ofstream Geo(argv[3],std::ios::binary);assert(Geo.good());
 for(const auto& V:Mesh.Vertices()){const std::array<double,3> P{{Mesh.X(V)*100.,Mesh.Y(V)*100.,double(V.HeightM)*100.}};Geo.write(reinterpret_cast<const char*>(P.data()),std::streamsize(sizeof(P)));}
 for(const auto I:Mesh.Indices()){const std::int32_t P=std::int32_t(I);Geo.write(reinterpret_cast<const char*>(&P),std::streamsize(sizeof(P)));}Geo.close();assert(Geo.good());
 namespace HanamiMap=Unwritten::Hanami;const auto& Layout=Field.GetRosewaterLayout();const auto TerrainSource=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};
 const auto Walk=W::Rosewater::FindWalk(Layout,TerrainSource);assert(Walk.Found&&Walk.MeadowFound);
 const auto Pt=[](const W::Rosewater::Point& p){return HanamiMap::Point{p.X,p.Y,p.Z};};HanamiMap::RegionAnchors Anchors;Anchors.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
 Anchors.IslandCrown=Pt(Layout.IslandCrown);Anchors.Ridge=Pt(Layout.Ridge);Anchors.ActualIslandDry=HanamiMap::Dry(TerrainSource(Anchors.IslandCrown.X,Anchors.IslandCrown.Y));Anchors.ActualRidgeDry=HanamiMap::Dry(TerrainSource(Anchors.Ridge.X,Anchors.Ridge.Y));
 const auto Outlet=Layout.Local(Layout.OutletSill.X,Layout.OutletSill.Y);for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto P=Layout.World(Outlet.X+Offset,Outlet.Y);const auto Q=TerrainSource(P.X,P.Y);if(HanamiMap::Dry(Q)){Anchors.OutletBank={P.X,P.Y,Q.HeightM};Anchors.ActualOutletDry=true;break;}}
 const auto Biome=HanamiMap::AuthorRosewaterInteriorCohorts(Recipe,Anchors,Layout,TerrainSource);assert(Biome);
 W::BiomePopulation::Frozen Mapped;assert(Mapped.Begin(*Biome,Recipe,HanamiMap::YoshinoLineage,true,true));
 assert(Mapped.Fingerprint()==UINT64_C(0xaf3be1684a3094dd)&&Mapped.Seed(Recipe.Seed)==UINT64_C(0x732c0925086de310));
 const auto Physical=[&](double X,double Y){W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};

 const auto Sample=[&](double X,double Y){return Mesh.Query(X,Y);};
 // Independent actual current surface route after *all* geometric operations.
 // No authored height-field substitute for the final human candidate.
 // FindWalk specifically requires an actual wet pond, not just a wet
 // triangle. The art/population sampler deliberately has no Pond owner;
 // use exactly the separate 978b actual-physical route reconstruction.
 const auto RoutePhysical=[&](double X,double Y){auto Q=Physical(X,Y);if(!Q.Valid)return Q;const auto Authored=TerrainSource(X,Y);Q.Pond=Authored.Valid&&Authored.Pond&&Q.Wet;if(!Field.ClassifySurface(Q,X,Y))return W::TerrainSample{};return Q;};
 const auto PhysicalWalk=W::Rosewater::FindWalk(Layout,RoutePhysical);
 const auto ActualBank=W::MappedHydraulicAnchors::Bank(Walk.Bank,Sample,[](double,double){return true;});
 const bool Arrival=W::MappedHydraulicAnchors::Dry(Sample(Walk.Approach.X,Walk.Approach.Y)),Shore=bool(W::MappedHydraulicAnchors::Shore(Layout,Sample)),OutletReady=bool(W::MappedHydraulicAnchors::Outlet(Layout,Sample)),Connected=W::MappedHydraulicAnchors::OutletConnected(Layout,Sample);
 std::cout<<"SEDIMENT_TERRAIN_FINAL_ROUTE actual_walk="<<PhysicalWalk.Found<<" meadow="<<PhysicalWalk.MeadowFound<<" bank="<<bool(ActualBank)<<" arrival="<<Arrival<<" shore="<<Shore<<" outlet="<<OutletReady<<" wet_connected="<<Connected<<"\n"<<std::flush;
 assert(PhysicalWalk.Found&&PhysicalWalk.MeadowFound&&ActualBank&&Arrival&&Shore&&OutletReady&&Connected);

 const double Yaw=std::atan2(Walk.Grove.Y-Walk.Approach.Y,Walk.Grove.X-Walk.Approach.X);
 const auto Clear=[&](double X,double Y,double Radius){const double DX=X-Walk.Approach.X,DY=Y-Walk.Approach.Y;const double Along=DX*std::cos(Yaw)+DY*std::sin(Yaw),Across=std::abs(DX*std::sin(Yaw)-DY*std::cos(Yaw));return DX*DX+DY*DY>=(3.+Radius)*(3.+Radius)&&!(Along>-Radius&&Along<16.+Radius&&Across<1.2+Radius);};
 unsigned Total=0,Bank=0,Tiles=0,BankTiles=0;std::array<unsigned,6> Variant{};std::set<std::uint64_t> IDs;double Area=0.,BankArea=0.,MaxRim=0.;
 const auto Seed=Mapped.Seed(Recipe.Seed);
 std::cout<<"SEDIMENT_TERRAIN_ID map="<<std::hex<<Mapped.Fingerprint()<<" seed="<<Seed<<std::dec<<"\n";
 for(int Y=-8;Y<=-3;++Y)for(int X=-4;X<=2;++X){
  const auto SedimentPlan=Sed::Build(Seed,X,Y,Models,Mesh,Sample,Clear);const auto Repeat=Sed::Build(Seed,X,Y,Models,Mesh,Sample,Clear);assert(Repeat.Seats.size()==SedimentPlan.Seats.size()&&Repeat.Candidates==SedimentPlan.Candidates&&Repeat.Fits==SedimentPlan.Fits&&Repeat.Area==SedimentPlan.Area&&Repeat.ProbePairs==SedimentPlan.ProbePairs&&Repeat.ProbePositive==SedimentPlan.ProbePositive&&Repeat.ProbeQueries==SedimentPlan.ProbeQueries&&SedimentPlan.Seats.size()<=Sed::TileCap&&SedimentPlan.Fits<=Sed::FitCap&&SedimentPlan.Checks<=Sed::CheckCap&&SedimentPlan.ProbePairs<=2u*Sed::GridSide*Sed::GridSide*6u&&SedimentPlan.ProbeQueries<=SedimentPlan.ProbePairs*57u);
  const bool InBank=std::abs(X)<=1&&std::abs(Y+6)<=1;Total+=unsigned(SedimentPlan.Seats.size());Area+=SedimentPlan.Area;Tiles+=unsigned(!SedimentPlan.Seats.empty());if(InBank){Bank+=unsigned(SedimentPlan.Seats.size());BankArea+=SedimentPlan.Area;BankTiles+=unsigned(!SedimentPlan.Seats.empty());}
  for(std::size_t I=0;I<SedimentPlan.Seats.size();++I){const auto& P=SedimentPlan.Seats[I];const auto& A=Repeat.Seats[I];assert(A.Id==P.Id&&A.X==P.X&&A.Y==P.Y&&A.Fit.Z==P.Fit.Z&&A.FormId==P.FormId&&IDs.insert(P.Id).second&&P.FormId>0&&P.FormId<=6&&P.Fit.Valid&&P.Fit.MaxRimGap<=1.e-8&&P.Fit.MaxBurial<=.03000001&&P.Crest<=.10&&P.Fit.VisibleInterior*2>=P.Fit.Interior&&Sed::InsideTile(P.Foot,X,Y));
   for(std::size_t J=0;J<I;++J){const auto& Q=SedimentPlan.Seats[J];assert(Sed::Separated(P.Foot,Q.Foot));}
   const auto Q=Mapped.Sample(Field,P.X,P.Y,Physical(P.X,P.Y),true);assert(Q.Valid&&Q.Biome.Active&&!Q.Wet&&!Q.Channel&&Q.WaterDepthM<=.001);++Variant[P.FormId-1];MaxRim=std::max(MaxRim,P.Fit.MaxRimGap);
   std::cout<<std::setprecision(12)<<"SEDIMENT_FRAGMENT_SEAT tile="<<X<<","<<Y<<" id="<<P.Id<<" source="<<P.FormId<<" x="<<P.X<<" y="<<P.Y<<" z="<<P.Fit.Z<<" rim="<<P.Fit.Rim<<" max_rim_m="<<P.Fit.MaxRimGap<<" burial_m="<<P.Fit.MaxBurial<<" crest_m="<<P.Crest<<" area_m2="<<P.Area<<" mapped_grass="<<Q.Biome.Grass<<" mapped_fern="<<Q.Biome.Fern<<" native_scale=1 no_collision=1 actual_registered=0\n";
  }
  std::cout<<"SEDIMENT_FRAGMENT_TILE tile="<<X<<","<<Y<<" candidates="<<SedimentPlan.Candidates<<" probe_pairs="<<SedimentPlan.ProbePairs<<" probe_positive="<<SedimentPlan.ProbePositive<<" probe_queries="<<SedimentPlan.ProbeQueries<<" checks="<<SedimentPlan.Checks<<" fits="<<SedimentPlan.Fits<<" reject_dry="<<SedimentPlan.Rejects[3]<<" reject_slope="<<SedimentPlan.Rejects[4]<<" reject_clear="<<SedimentPlan.Rejects[5]<<" reject_interval="<<SedimentPlan.Rejects[6]<<" reject_visible="<<SedimentPlan.Rejects[7]<<" rectangle_dry="<<SedimentPlan.RectangleDryRejected<<" rectangle_crest="<<SedimentPlan.RectangleCrestRejected<<" accepted="<<SedimentPlan.Seats.size()<<" area_m2="<<SedimentPlan.Area<<" source_only=1\n";
 }
 std::cout<<"SEDIMENT_FRAGMENT_SUM accepted="<<Total<<" bank="<<Bank<<" tiles="<<Tiles<<" bank_tiles="<<BankTiles<<" area_m2="<<Area<<" bank_area_m2="<<BankArea<<" native_scale=1 exact_continuous_triangle_edge_interval=1 exact_projected_prism_no_overlap=1 margin_each_m=.12 max_rim_m="<<MaxRim<<" variants="<<Variant[0]<<","<<Variant[1]<<","<<Variant[2]<<","<<Variant[3]<<","<<Variant[4]<<","<<Variant[5]<<" native_contact_pending=1\n";std::cout.flush();
 assert(Total>=20&&Bank>=8&&Tiles>=4&&BankTiles>=2&&Area>=3.&&BankArea>=1.&&std::count_if(Variant.begin(),Variant.end(),[](unsigned N){return N>0;})>=3);
 std::cout<<"SEDIMENT_FRAGMENT_REVIEWED_TERRAIN_PASS source_only=1 native_authored_uv_pending=1 release=0\n";
}
