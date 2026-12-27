#include "../../Source/UnwrittenLands/WildwoodStudio/StudioHanamiBedrockLedges.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBankAssemblyPlan.h"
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
namespace W=WildwoodStudio;
namespace L=W::HanamiBedrockLedges;
namespace Bedrock=W::BedrockTriangleSeat;
static std::vector<L::Model> Forms(const char* Path){
 std::vector<L::Model> Out;unsigned Id=0;
 for(const char* Name:{"SM_midRock_007","SM_midRock_008"}){
  ++Id;std::ifstream F(std::string(Path)+"/"+Name+"-source-geometry.bin",std::ios::binary);assert(F.good());
  char Magic[4];std::uint32_t V=0,T=0;F.read(Magic,4);F.read(reinterpret_cast<char*>(&V),4);F.read(reinterpret_cast<char*>(&T),4);
  const std::array<unsigned,2> Expected{{9727,5324}};
  assert(F.good()&&std::string(Magic,4)=="RRS1"&&V>=3&&V<=60000&&T==Expected[Id-1]);
  L::Model M;M.Id=Id;M.Geometry.Points.resize(V);M.Geometry.Triangles.resize(T);
  for(auto& P:M.Geometry.Points){F.read(reinterpret_cast<char*>(&P.X),8);F.read(reinterpret_cast<char*>(&P.Y),8);F.read(reinterpret_cast<char*>(&P.Z),8);assert(F.good()&&Bedrock::Finite(P));}
  for(auto& A:M.Geometry.Triangles){for(auto& X:A){F.read(reinterpret_cast<char*>(&X),4);assert(F.good()&&X<V);}}
  char Trailing=0;assert(!F.get(Trailing)&&F.eof());M.Rim=Bedrock::Boundary(M.Geometry);
  std::cout<<"BEDROCK_NATIVE_SOURCE form="<<Id<<" name="<<Name<<" triangles="<<T<<" rim_edges="<<M.Rim.Edges.size()<<" open_manifold="<<M.Rim.Valid<<" native_scale=1 actual_contact=0\n";
  // A source that lacks exact qualifying topology cannot enter terrain fit,
  // but retain its actual metrics and continue independently for other forms.
  if(M.Rim.Valid)Out.push_back(std::move(M));
 }
 assert(Out.size()==2);return Out;
}
int main(int argc,char** argv){assert(argc==6);const std::string Mode(argv[4]);assert(Mode=="CONTROL_CURRENT"||Mode=="HUMAN_FROZEN_FIELD_POST_MACRO_PRE_CUTBANK_MICRO"||Mode=="HUMAN_FROZEN_FIELD_SOIL_POST_MACRO_PRE_CUTBANK_MICRO");const bool Soil=Mode=="HUMAN_FROZEN_FIELD_SOIL_POST_MACRO_PRE_CUTBANK_MICRO";const bool Human=Soil||Mode=="HUMAN_FROZEN_FIELD_POST_MACRO_PRE_CUTBANK_MICRO";const auto Models=Forms(argv[1]);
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
 // Refuse an unreviewed terrain before any physical source fitting. Wrapper
 // also verifies the exact reviewed binary digest and geometry receipt.
 {std::ifstream Actual(argv[3],std::ios::binary),Reviewed(argv[5],std::ios::binary);assert(Actual.good()&&Reviewed.good());
  std::array<char,65536> A0{},B0{};std::size_t Compared=0;
  for(;;){Actual.read(A0.data(),std::streamsize(A0.size()));Reviewed.read(B0.data(),std::streamsize(B0.size()));const auto N=Actual.gcount();assert(N==Reviewed.gcount()&&std::equal(A0.data(),A0.data()+N,B0.data()));Compared+=std::size_t(N);if(N==0)break;}
  assert(Actual.eof()&&Reviewed.eof()&&Compared==Mesh.Vertices().size()*24+Mesh.Indices().size()*4);
  std::cout<<"BEDROCK_TERRAIN_EXACT_REVIEWED_BYTES "<<Compared<<"\n";
 }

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


 L::Facets FaceIndex;assert(FaceIndex.Build(Mesh)&&FaceIndex.FaceCount==Mesh.Indices().size()/3);
 const auto Visit=[&](const Bedrock::Box& Box,const auto& Fn){return FaceIndex.Visit(Box,Fn);};
 namespace Bank=W::BankAssembly;
 const auto Landing=W::MappedHydraulicAnchors::Shore(Layout,Sample);const auto OutletAnchor=W::MappedHydraulicAnchors::Outlet(Layout,Sample);assert(Landing&&OutletAnchor);
 // Exact source-only region clearance. Every intersecting adaptive facet of
 // each expanded AABB is checked for complete dry drainage coverage, not just
 // a center sample. Real native roots/props/capsule path remain independent HOLD.
 const auto Clear=[&](const Bedrock::Box& Box){
  if(!Bank::ValidBox(Box))return false;
  const W::HanamiTerrainGeomorphology::XY C{.5*(Box.X0+Box.X1),.5*(Box.Y0+Box.Y1)};
  const double Radius=.5*std::hypot(Box.X1-Box.X0,Box.Y1-Box.Y0);
  for(const auto& Strip:Route.Strips)if(W::HanamiTerrainGeomorphology::Distance(C,Strip.A,Strip.B)<=Strip.Radius+Radius+2.8)return false;
  namespace HF=W::HanamiHumanLandforms;
  if(W::HanamiTerrainGeomorphology::Distance(C,HF::FrozenFieldStart,HF::FrozenFieldOpen)<=Radius+12.)return false;
  for(const auto& A:{Landing->P,Landing->Wet,OutletAnchor->P,OutletAnchor->Wet,PhysicalWalk.Approach,PhysicalWalk.Bank,ActualBank->P,ActualBank->Wet})
   if(std::hypot(C.X-A.X,C.Y-A.Y)<=Radius+6.)return false;
  const Bedrock::P A{Box.X0,Box.Y0,0},B{Box.X1,Box.Y0,0},D{Box.X0,Box.Y1,0},F{Box.X1,Box.Y1,0};
  double Area=0.;const double Want=(Box.X1-Box.X0)*(Box.Y1-Box.Y0);
  for(const Bedrock::Triangle& T:{Bedrock::Triangle{A,B,D},Bedrock::Triangle{B,F,D}}){
   if(!Visit(Box,[&](const Bedrock::Facet& Face){
      const auto Over=Bedrock::Overlap(T,Face);if(!Over.Valid)return false;
      const double Hit=Bedrock::Area(Over);if(Hit<=1.e-12)return true;
      for(unsigned J=0;J<Over.Count;++J){double Height=0.;if(!Bedrock::FacetValue(Over.V[J],Face,Height))return false;}
      Area+=Hit;return true;
   }))return false;
  }
  return std::abs(Area-Want)<=std::max(1.e-8,Want*1.e-6);
 };
 const auto Query=[&](double X,double Y,bool WetExpected){const auto Q=Sample(X,Y);return Q.Valid&&(WetExpected?(Q.Wet&&!Q.Channel&&Q.DepthM>.025):(!Q.Wet&&!Q.Channel&&Q.DepthM<=.001&&Q.DrainageM>=3.&&Q.NZ>=.70));};
 // Source geometry digest strings are verified by the root-only wrapper prior
 // to execution. Copy exact typed octets into the pure gate.
 const auto Hex=[](const std::string& V,auto& Dig){assert(V.size()==2*Dig.size());for(std::size_t I=0;I<Dig.size();++I){const auto X=std::stoul(V.substr(I*2,2),nullptr,16);assert(X<=255);Dig[I]=std::uint8_t(X);}};
 std::array<std::uint8_t,20> TerrainDigest{};Hex("a529a4f1b6a67be3a3349a4695fb8b9b9f4121ba",TerrainDigest);
 Bank::ExactSource Primary,Secondary;Primary.Mesh=&Models[0].Geometry;Primary.Rim=&Models[0].Rim;Primary.NativeSourceReceipt=true;Hex("335d08c64a53b8f4c79f8ba582d13ad5da98aab176af25e861e2469ff7a4f4fe",Primary.SourceGeometryDigest);Primary.ReviewedGeometryDigest=Primary.SourceGeometryDigest;
 Secondary.Mesh=&Models[1].Geometry;Secondary.Rim=&Models[1].Rim;Secondary.NativeSourceReceipt=true;Hex("921df52ae14458eccc516761db1ff22b31224d5ae9a7bf3494478833384c6cb8",Secondary.SourceGeometryDigest);Secondary.ReviewedGeometryDigest=Secondary.SourceGeometryDigest;
 struct Nomination{Bank::Reach Reach;double Score=0.;};std::vector<Nomination> Nominations;
 const auto Seed=Mapped.Seed(Recipe.Seed);
 for(int Y=-128;Y<=128;++Y)for(int X=-128;X<=128;++X){
  const double Dist=std::hypot(double(X)-ActualBank->P.X,double(Y)-ActualBank->P.Y);if(Dist<8.||Dist>85.)continue;
  if(!Query(double(X),double(Y),true))continue;
  for(const auto& Axis:std::array<std::array<int,2>,4>{{{{1,0}},{{0,1}},{{-1,0}},{{0,-1}}}}){
   const double DX=Axis[0],DY=Axis[1],AX=X+.5*DX,AY=Y+.5*DY;
   if(!Query(AX+4*DX,AY+4*DY,false))continue;
   const auto Q=Sample(AX+4*DX,AY+4*DY);const auto WetQ=Sample(X,Y);
   const auto Local=Layout.Local(double(X),double(Y));if(W::Rosewater::LakeRadius(Layout,Local.X,Local.Y)>1.05)continue;
   if(std::abs(WetQ.WaterM-Layout.Stage)>.05)continue;
   Bank::Reach Reach;Reach.Id=Bank::StableId(Seed^Bank::StableId(std::uint64_t(std::int64_t(X)))^Bank::StableId(std::uint64_t(std::int64_t(Y))+0x9e3779b97f4a7c15ull)^Bank::StableId(std::uint64_t((Axis[0]+1)*3+Axis[1]+1)));
   Reach.Anchor={AX,AY,WetQ.WaterM};Reach.DryX=DX;Reach.DryY=DY;Reach.TerrainDigest=TerrainDigest;Reach.WetEdge=true;Reach.DryShoulder=true;
   Reach.Outlet=std::hypot(AX-OutletAnchor->P.X,AY-OutletAnchor->P.Y)<12.;Reach.Landing=std::hypot(AX-Landing->P.X,AY-Landing->P.Y)<12.||std::hypot(AX-ActualBank->P.X,AY-ActualBank->P.Y)<12.;
   if(!Bank::ValidReach(Reach))continue;
   const double Grade=std::hypot(Q.NX,Q.NY)/Q.NZ;
   Nominations.push_back({Reach,Q.Rock*.5+Q.Exposure*.25+.25*(1.-std::min(1.,Grade))-.002*Dist});
  }
 }
 std::sort(Nominations.begin(),Nominations.end(),[](const auto& A,const auto& B){return A.Score!=B.Score?A.Score>B.Score:A.Reach.Id<B.Reach.Id;});
 std::vector<Bank::Reach> Chosen;unsigned Attempts=0;
 for(const auto& N:Nominations){
  if(Chosen.size()>=24)break;
  if(std::any_of(Chosen.begin(),Chosen.end(),[&](const auto& A){return std::hypot(A.Anchor.X-N.Reach.Anchor.X,A.Anchor.Y-N.Reach.Anchor.Y)<5.;}))continue;
  Chosen.push_back(N.Reach);
  const auto P=Bank::PlanReach(N.Reach,TerrainDigest,Primary,Secondary,Query,Visit,Clear);Attempts+=P.Attempts;
  std::cout<<std::setprecision(12)<<"S07_REACH id="<<N.Reach.Id<<" shore_x="<<N.Reach.Anchor.X<<" shore_y="<<N.Reach.Anchor.Y<<" dry_dx="<<N.Reach.DryX<<" dry_dy="<<N.Reach.DryY<<" attempts="<<P.Attempts<<" valid_pair="<<P.Valid<<" live_clear=0 release=0\n"<<std::flush;
  if(!P.Valid)continue;
  assert(P.Count==2&&P.ScouredGapM>=Bank::MinimumGapM&&P.ScouredGapM<=Bank::MaximumGapM);
  for(const auto& Seat:{P.Parent,P.Follower})std::cout<<"S07_SEAT form="<<unsigned(Seat.Role)<<" id="<<Seat.Id<<" x="<<Seat.Pose.X<<" y="<<Seat.Pose.Y<<" z="<<Seat.Support.Z<<" yaw="<<Seat.Pose.Yaw<<" box="<<Seat.Footprint.X0<<","<<Seat.Footprint.Y0<<","<<Seat.Footprint.X1<<","<<Seat.Footprint.Y1<<" rim="<<Seat.Support.MinRimBurial<<","<<Seat.Support.MaxRimBurial<<" crest="<<Seat.Support.Crest<<" area="<<Seat.Support.VisibleSurfaceM2<<" native_scale=1 source_terrain_fit=1 actual_live_clear=0\n";
  std::cout<<"S07_GAP distance="<<P.ScouredGapM<<" box="<<P.ScouredGap.X0<<","<<P.ScouredGap.Y0<<","<<P.ScouredGap.X1<<","<<P.ScouredGap.Y1<<" source_dry_clear=1 actual_live_clear=0\n";
  std::cout<<"S07_SURVEY nominations="<<Nominations.size()<<" tried="<<Chosen.size()<<" attempts="<<Attempts<<" final_faces="<<FaceIndex.FaceCount<<" valid_pair=1 exact_wet=1 protected_routes=1 live_clear=0 release=0\n";
  std::puts("S07_ACTUAL_SOURCE_PAIR_PENDING_NATIVE_LIVE_CLEARANCE");return 0;
 }
 std::cout<<"S07_SURVEY nominations="<<Nominations.size()<<" tried="<<Chosen.size()<<" attempts="<<Attempts<<" final_faces="<<FaceIndex.FaceCount<<" valid_pair=0 exact_wet=1 protected_routes=1 live_clear=0 release=0\n";
 std::puts("S07_HOLD_NO_VALID_SOURCE_PAIR");return 2;
}
