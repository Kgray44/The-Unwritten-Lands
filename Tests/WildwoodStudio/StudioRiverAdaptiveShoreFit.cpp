#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRiverDryPopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
namespace R=WildwoodStudio::RiverSuccession;
namespace W=WildwoodStudio;
static std::vector<R::QualifiedForm> Forms(const char* Raw){
 const double Info[3][6]={{1.4409217834472656,-21.843914031982422,.035495758056640625,242.7208480834961,209.04773712158203,6.468685150146484},{-16.19394302368164,-6.761497497558594,.15401053428649902,211.9677505493164,174.85079956054688,5.1239800453186035},{18.911468505859375,4.364036560058594,.731534481048584,295.78997802734375,240.96156311035156,9.69046688079834}};
 const unsigned Counts[3]={265,295,281};std::vector<R::QualifiedForm> Out;
 for(unsigned I=0;I<3;++I){
  R::QualifiedForm F;F.Id=I+1;F.Kind=R::Form::GravelSheet;const auto& B=Info[I];
  F.Envelope={B[3]*.01,B[4]*.01,B[5]*.01,true};
  F.MinX=(B[0]-.5*B[3])*.01;F.MaxX=(B[0]+.5*B[3])*.01;F.MinY=(B[1]-.5*B[4])*.01;F.MaxY=(B[1]+.5*B[4])*.01;F.MaxZ=(B[2]+.5*B[5])*.01;
  F.OwnerReview=F.OpticalReview=F.FullNativeGeometry=F.DrySupportReview=F.OpenSheetReview=true;
  std::ifstream In(std::string(Raw)+"/SM_gravel_00"+std::to_string(I+1)+"-columns.tsv");assert(In.good());std::string Header;std::getline(In,Header);R::OccupiedColumn C;
  while(In>>C.X>>C.Y>>C.Lower>>C.Upper)F.Columns.push_back(C);
  assert(F.Columns.size()==Counts[I]&&F.Valid());Out.push_back(F);
 }return Out;
}
int main(int argc,char** argv){
 assert(argc==3);const auto Models=Forms(argv[1]);const auto Clear=[](double,double){return true;};
 unsigned PlanePass=0,ScalePass=0;
 for(const auto& F:Models){
  const auto P=R::MarkNativeSheetRim(F.Columns,F.Envelope);
  const auto Flat=[](double,double){W::AdaptiveQuery Q;Q.Valid=true;Q.NZ=1.;Q.DrainageM=2.;return Q;};
  assert(R::SeatOpenGravel(F.Envelope,P,0.,0.,0.,Flat,Clear).Valid);
  // Controlled support-plane discrepancy: centre triangle tangent is flat
  // while real sampled surrounding heights fit a moderate slope. This is
  // not a native-world acceptance claim.
  const auto Plane=[](double X,double Y){W::AdaptiveQuery Q;Q.Valid=true;Q.NZ=1.;Q.DrainageM=2.;Q.HeightM=.13*X+.07*Y;return Q;};
  const auto Old=R::SeatOpenGravel(F.Envelope,P,0.,0.,0.,Plane,Clear,{1.,true,false});
  const auto New=R::SeatOpenGravel(F.Envelope,P,0.,0.,0.,Plane,Clear,{1.,true,true});
  if(!Old.Valid&&New.Valid)++PlanePass;
  const auto Scaled=R::SeatOpenGravel(F.Envelope,P,0.,0.,0.,Plane,Clear,{.75,true,true});
  if(Scaled.Valid)++ScalePass;
  assert(!R::SeatOpenGravel(F.Envelope,P,0.,0.,0.,Flat,Clear,{.74,true,true}).Valid);
  const auto Drain=[](double X,double){W::AdaptiveQuery Q;Q.Valid=true;Q.NZ=1.;Q.DrainageM=std::abs(X)>.45?.2:2.;return Q;};
  const auto Held=R::SeatOpenGravel(F.Envelope,P,0.,0.,0.,Drain,Clear,{1.,true,false});assert(!Held.Valid&&Held.Reject==R::ThinSheetReject::DryDrainage);
 }
 assert(PlanePass>0&&ScalePass>0);
 std::cout<<"SHORE_FIT_CONTROLLED_SOURCE plane_recover="<<PlanePass<<" native_scaled_fit="<<ScalePass<<" endpoint_drainage_fail_closed=1\n";
 std::ifstream Input(argv[2],std::ios::binary);assert(Input.good());std::vector<unsigned char> Bytes((std::istreambuf_iterator<char>(Input)),{});assert(Bytes.size()==4u*3u*128u*128u*2u);
 W::PhysicalMeso::Sources Src;const std::array<std::array<double,3>,3> Props{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};std::vector<std::uint16_t> Values(128*128);
 for(unsigned K=0;K<3;++K){std::size_t I=std::size_t(K)*3*128*128*2;for(auto& Q:Values){Q=std::uint16_t(Bytes[I])|(std::uint16_t(Bytes[I+1])<<8);I+=2;}assert(Src.Maps[K].Set(Props[K][0],Props[K][1],Props[K][2],Values.data()));}assert(Src.Valid());
 W::TerrainRecipe Recipe;Recipe.Seed=UINT64_C(0x48414e414d493031);Recipe.Version=W::RosewaterTerrainVersion;Recipe.HalfExtentM=256.;Recipe.CellM=4.;Recipe.ReliefM=84.;Recipe.MicroReliefM=.42;Recipe.FineReliefM=.055;
 W::TerrainField Historical,Field;assert(Historical.Build(Recipe));Recipe.ContinuousDryValley=true;Recipe.NaturalInletBanks=true;Recipe.NaturalDryLandforms=true;assert(Field.Build(Recipe));
 W::AdaptiveMesh Mesh;W::AdaptivePlan Plan;W::PhysicalGroundRelief::Stats G;W::ForestHummocks::Stats H;W::PhysicalMeso::Stats M;W::MesoHummockComposition::Stats Compose;
 assert(W::BuildStudioAdaptive(Field,Mesh,Plan,W::StudioAdaptiveTriangleBudget,&G,&Src,&M,&H,&Historical,true,&Compose,true));
 const auto Habitat=[&](double X,double Y){return R::Read(Field,Mesh,X,Y);};const auto Sample=[&](double X,double Y){return Mesh.Query(X,Y);};const auto Foot=[](const R::ShoreFootprint&){return true;};const auto PlanClear=[](double,double,double){return true;};
 unsigned Accepted=0,BankNeighborhood=0,Attempts=0,Scaled=0,Fitted=0,Support=0;
 // Native actual Bank focus (0,-6), current published layout/population seed.
 // This physical-only fixture deliberately has no plant/obstacle registration;
 // native clearance must still prove every chosen source instance.
 for(int Y=-8;Y<=-4;++Y)for(int X=-2;X<=2;++X){
  const auto P=R::PlanDryTile(UINT64_C(0x732c0925086de310),X,Y,Models,Habitat,Sample,PlanClear,true,Foot);
  assert(P.FitAttempts<=R::ShoreFitAttemptCap&&P.CandidateChecks<=R::ShoreCandidateCheckCap);
  Accepted+=unsigned(P.Seats.size());Attempts+=P.FitAttempts;Scaled+=P.ScaledAccepted;Fitted+=P.FittedPlaneAccepted;Support+=P.SupportRejected;
  if(std::abs(X)<=1&&std::abs(Y+6)<=1)BankNeighborhood+=unsigned(P.Seats.size());
  for(const auto& Q:P.Seats){assert(Q.Scale>=.75&&Q.Scale<=1.&&Q.MaxCrest<=.10&&Q.OpenSheet);}
 }
 std::cout<<"SHORE_ADAPTIVE_ACTUAL_GEOMETRY accepted="<<Accepted<<" bank_neighborhood="<<BankNeighborhood<<" scaled="<<Scaled<<" fitted="<<Fitted<<" attempts="<<Attempts<<" support_reject="<<Support<<" triangles="<<Plan.Triangles<<" live_art_clearance_pending=1 native=0\n";
 std::cout.flush();assert(Accepted>0&&BankNeighborhood>0);
 std::cout<<"SHORE_ADAPTIVE_FIT_SOURCE_PASS actual_native=0\n";
}
