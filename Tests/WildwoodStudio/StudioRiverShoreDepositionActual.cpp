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
 assert(argc==3);const auto Models=Forms(argv[1]);
 const auto Flat=[](double X,double Y){W::AdaptiveQuery Q;Q.Valid=true;Q.NZ=1.;(void)X;Q.Wet=Y>0.;Q.DepthM=Q.Wet?.25:0.;Q.DrainageM=Q.Wet?0.:2.;return Q;};
 const auto Parent=[](double X,double Y){return std::hypot(X-8.,Y+3.)<3.?1.:0.;};
 const auto Candidates=R::BuildShoreBandCandidates(31,0,-1,Flat,Parent);
 const auto Again=R::BuildShoreBandCandidates(31,0,-1,Flat,Parent);
 assert(!Candidates.empty()&&Candidates.size()==Again.size()&&Candidates.size()<=R::ShoreBandCenterCap);
 unsigned ParentCandidates=0;for(std::size_t I=0;I<Candidates.size();++I){const auto& C=Candidates[I];assert(C.Y<0.&&C.Distance<=6.&&C.Slot==Again[I].Slot&&C.X==Again[I].X&&C.Rank==Again[I].Rank);ParentCandidates+=unsigned(C.Parent>0.);}
 assert(ParentCandidates>0);
 assert(std::abs(R::ShoreBandNoise(8.-1.e-6,2.,8.,31)-R::ShoreBandNoise(8.+1.e-6,2.,8.,31))<1.e-6);
 const auto Wet=[](double,double){W::AdaptiveQuery Q;Q.Valid=true;Q.Wet=true;Q.DepthM=.25;Q.NZ=1.;return Q;};assert(R::BuildShoreBandCandidates(31,0,-1,Wet).empty());
 std::cout<<"SHORE_BANDS_CONTROL candidates="<<Candidates.size()<<" parent_candidates="<<ParentCandidates<<" stable=1 wet_only_hold=1 continuous=1\n";
 std::ifstream Input(argv[2],std::ios::binary);assert(Input.good());std::vector<unsigned char> Bytes((std::istreambuf_iterator<char>(Input)),{});assert(Bytes.size()==4u*3u*128u*128u*2u);
 W::PhysicalMeso::Sources Src;const std::array<std::array<double,3>,3> Props{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};std::vector<std::uint16_t> Values(128*128);
 for(unsigned K=0;K<3;++K){std::size_t I=std::size_t(K)*3*128*128*2;for(auto& Q:Values){Q=std::uint16_t(Bytes[I])|(std::uint16_t(Bytes[I+1])<<8);I+=2;}assert(Src.Maps[K].Set(Props[K][0],Props[K][1],Props[K][2],Values.data()));}assert(Src.Valid());
 W::TerrainRecipe Recipe;Recipe.Seed=UINT64_C(0x48414e414d493031);Recipe.Version=W::RosewaterTerrainVersion;Recipe.HalfExtentM=256.;Recipe.CellM=4.;Recipe.ReliefM=84.;Recipe.MicroReliefM=.42;Recipe.FineReliefM=.055;
 W::TerrainField Historical,Field;assert(Historical.Build(Recipe));Recipe.ContinuousDryValley=true;Recipe.NaturalInletBanks=true;Recipe.NaturalDryLandforms=true;assert(Field.Build(Recipe));
 W::AdaptiveMesh Mesh;W::AdaptivePlan Plan;W::PhysicalGroundRelief::Stats G;W::ForestHummocks::Stats H;W::PhysicalMeso::Stats M;W::MesoHummockComposition::Stats Compose;
 assert(W::BuildStudioAdaptive(Field,Mesh,Plan,W::StudioAdaptiveTriangleBudget,&G,&Src,&M,&H,&Historical,true,&Compose,true));
 const auto Habitat=[&](double X,double Y){return R::Read(Field,Mesh,X,Y);};const auto Sample=[&](double X,double Y){return Mesh.Query(X,Y);};const auto Foot=[](const R::ShoreFootprint&){return true;};const auto PlanClear=[](double,double,double){return true;};

 unsigned Old=0,New=0,OldBank=0,NewBank=0,OldTiles=0,NewTiles=0;double Proxy=0.;std::array<unsigned,3> Variants{};
 for(int Y=-8;Y<=-4;++Y)for(int X=-2;X<=2;++X){
  const auto A=R::PlanDryTile(UINT64_C(0x732c0925086de310),X,Y,Models,Habitat,Sample,PlanClear,true,Foot);
  const auto B=R::PlanDryTile(UINT64_C(0x732c0925086de310),X,Y,Models,Habitat,Sample,PlanClear,true,Foot,true);
  const auto B2=R::PlanDryTile(UINT64_C(0x732c0925086de310),X,Y,Models,Habitat,Sample,PlanClear,true,Foot,true);
  assert(B.FitAttempts<=R::ShoreFitAttemptCap&&B.CandidateChecks<=R::ShoreCandidateCheckCap&&B.BandCandidates<=R::ShoreBandCenterCap&&B2.Seats.size()==B.Seats.size());
  for(std::size_t I=0;I<B.Seats.size();++I){const auto& Q=B.Seats[I];assert(Q.Id==B2.Seats[I].Id&&Q.X==B2.Seats[I].X&&Q.Y==B2.Seats[I].Y&&Q.Z==B2.Seats[I].Z&&Q.Scale==B2.Seats[I].Scale&&Q.Scale>=.75&&Q.Scale<=1.&&Q.MaxCrest<=.10&&Q.OpenSheet&&Q.FormId>=1&&Q.FormId<=3);++Variants[Q.FormId-1];}
  Old+=unsigned(A.Seats.size());New+=unsigned(B.Seats.size());OldTiles+=unsigned(!A.Seats.empty());NewTiles+=unsigned(!B.Seats.empty());Proxy+=B.BandOccupiedGridAreaProxyM2;
  if(std::abs(X)<=1&&std::abs(Y+6)<=1){OldBank+=unsigned(A.Seats.size());NewBank+=unsigned(B.Seats.size());}
  std::cout<<"SHORE_BANDS_ACTUAL_TILE tile="<<X<<","<<Y<<" old="<<A.Seats.size()<<" new="<<B.Seats.size()<<" candidate="<<B.BandCandidates<<" fit="<<B.FitAttempts<<" proxy="<<B.BandOccupiedGridAreaProxyM2<<"\n";
 }
 std::cout<<"SHORE_BANDS_ACTUAL_SUM old="<<Old<<" new="<<New<<" old_bank="<<OldBank<<" new_bank="<<NewBank<<" old_tiles="<<OldTiles<<" new_tiles="<<NewTiles<<" variants="<<Variants[0]<<","<<Variants[1]<<","<<Variants[2]<<" area_proxy_m2="<<Proxy<<" triangles="<<Plan.Triangles<<" physical_only=1 native=0\n";std::cout.flush();
 assert(Old>0&&OldBank>0&&New>Old&&NewBank>OldBank&&NewTiles>=OldTiles&&Proxy>0.);
 std::cout<<"SHORE_BANDS_ACTUAL_SOURCE_PASS native=0 live_clearance_pending=1\n";
}
