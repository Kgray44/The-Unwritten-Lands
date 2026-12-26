#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedHydraulicAnchors.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
#include <array>
#include <cstdint>
#include <type_traits>
using namespace WildwoodStudio;
struct Ray {unsigned X=0,Y=0;double Depth=0.,DX=0.,DY=0.,DZ=0.,PX=0.,PY=0.,PZ=0.,AbsNZ=0.;};
static constexpr double EX=106.74944245425504,EY=38.281957675497661,EZ=45.117926843084942;
// Native first-person/third-person view depth is measured along the
// actual main view's forward axis, not Euclidean ray length. The supplied
// DX,DY,DZ are exact view-plane directions from the native depth receipt.
static double FirstTerrain(const AdaptiveMesh& Mesh,const Ray& R){
 double Last=1.;
 for(double D=1.25;D<=300.;D+=.25){
  const auto Q=Mesh.Query(EX+D*R.DX,EY+D*R.DY);
  if(Q.Valid&&Q.HeightM>=EZ+D*R.DZ){
   double Hi=D,Lo=Last;for(unsigned I=0;I<20;++I){const double At=.5*(Hi+Lo);const auto P=Mesh.Query(EX+At*R.DX,EY+At*R.DY);if(P.Valid&&P.HeightM>=EZ+At*R.DZ)Hi=At;else Lo=At;}
   return Hi;
  }
  Last=D;
 }
 return -1.;
}
int main(int argc,char** argv){
 assert(argc==3);std::ifstream In(argv[1]);std::string Header;std::getline(In,Header);assert(Header=="pixel_x pixel_y view_depth_m dir_x dir_y dir_z world_x world_y world_z abs_geom_nz");
 std::vector<Ray> Rays;Ray R;while(In>>R.X>>R.Y>>R.Depth>>R.DX>>R.DY>>R.DZ>>R.PX>>R.PY>>R.PZ>>R.AbsNZ)Rays.push_back(R);assert(In.eof()&&Rays.size()==12);
 TerrainRecipe T;T.Seed=UINT64_C(0x48414e414d493031);T.Version=RosewaterTerrainVersion;T.HalfExtentM=256.;T.CellM=4.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
 TerrainField Historical,Old,New;assert(Historical.Build(T));T.ContinuousDryValley=true;assert(Old.Build(T));T.NaturalInletBanks=true;assert(New.Build(T));
 AdaptiveMesh OM,NM;AdaptivePlan OP,NP;PhysicalGroundRelief::Stats OR,NR;ForestHummocks::Stats OH,NH;
 assert(BuildStudioAdaptive(Old,OM,OP,StudioAdaptiveTriangleBudget,&OR,nullptr,nullptr,&OH,&Historical));
 assert(BuildStudioAdaptive(New,NM,NP,StudioAdaptiveTriangleBudget,&NR,nullptr,nullptr,&NH,&Historical));
 assert(OP.Cell==NP.Cell&&OM.Indices()==NM.Indices()&&OM.Vertices().size()==NM.Vertices().size());
 // Independent native geometry identity: UE 5.9 FVector is three doubles;
 // native owner hashes this exact position array (cm), then int32 indices.
 // Emit source-measured original bytes for an independent SHA1 in runner.
 assert(OM.Vertices().size()==751025&&OM.Indices().size()==4500000&&OH.Features==1484&&OH.Raised==38897&&OH.Lowered==13878&&OR.Raised==349268);
 static_assert(sizeof(double)==8&&sizeof(std::int32_t)==4);
 std::ofstream Geometry(argv[2],std::ios::binary|std::ios::trunc);
 assert(Geometry);
 for(const auto& V:OM.Vertices()){
  const std::array<double,3> Position={OM.X(V)*100.,OM.Y(V)*100.,double(V.HeightM)*100.};
  Geometry.write(reinterpret_cast<const char*>(Position.data()),sizeof(Position));
 }
 for(const auto Index:OM.Indices()){
  const std::int32_t NativeIndex=std::int32_t(Index);
  Geometry.write(reinterpret_cast<const char*>(&NativeIndex),sizeof(NativeIndex));
 }
 Geometry.flush();assert(Geometry);Geometry.close();
 std::printf("INLET_EXACT_SOURCE_COUNTS vertices=%zu triangles=%zu hummock_features=%zu raised=%zu lowered=%zu macro_raised=%zu meadow=%zu native_digest_expected=4b8e24dc\n",OM.Vertices().size(),OM.Indices().size()/3,OH.Features,OH.Raised,OH.Lowered,OR.Raised,OH.MeadowFeatures);std::fflush(stdout);
 assert(OH.MeadowFeatures==0);

 const auto WA=BuildWaterMesh(OM,true),WB=BuildWaterMesh(NM,true);
 assert(WA.Faces==66511&&WA.Vertices.size()==38028);
 assert(WA.Indices==WB.Indices&&WA.SourceFaces==WB.SourceFaces&&WA.Vertices.size()==WB.Vertices.size()&&WA.Faces==WB.Faces&&WA.AreaM2==WB.AreaM2);
 for(std::size_t I=0;I<WA.Vertices.size();++I){const auto& A=WA.Vertices[I];const auto& B=WB.Vertices[I];assert(A.X==B.X&&A.Y==B.Y&&A.Z==B.Z&&A.Depth==B.Depth&&A.NX==B.NX&&A.NY==B.NY&&A.NZ==B.NZ);}
 const auto& Layout=Old.GetRosewaterLayout();unsigned Exact=0,Improved=0;bool Valid=true;
 for(const auto& P:Rays){
  assert((P.X==1225||P.X==1240||P.X==1255)&&(P.Y==245||P.Y==270||P.Y==295||P.Y==320)&&P.Depth>120.&&P.Depth<250.&&P.AbsNZ<.20);
  assert(std::abs(P.PX-(EX+P.Depth*P.DX))<1.e-5&&std::abs(P.PY-(EY+P.Depth*P.DY))<1.e-5&&std::abs(P.PZ-(EZ+P.Depth*P.DZ))<1.e-5);
  const auto A=OM.Query(P.PX,P.PY),B=NM.Query(P.PX,P.PY);const auto Local=Layout.Local(P.PX,P.PY);
  const double OldHit=FirstTerrain(OM,P),NewHit=FirstTerrain(NM,P),OldError=std::abs(A.HeightM-P.PZ),Lower=A.HeightM-B.HeightM;
  const bool Correspondence=A.Valid&&!A.Wet&&!A.Channel&&OldHit>0.&&std::abs(OldHit-P.Depth)<=.25&&OldError<=.30&&A.NZ<.35;
  const bool Improvement=B.Valid&&!B.Wet&&!B.Channel&&Lower>=3.&&B.NZ>=.65&&(NewHit<0.||NewHit>OldHit+.5);
  Exact+=Correspondence;Improved+=Improvement;Valid&=Correspondence&&Improvement&&Local.Y>=.19*Layout.E&&Local.Y<=.82*Layout.E&&A.WaterM==B.WaterM;
  std::printf("INLET_ACTUAL_RAY pixel=%u,%u native_depth_m=%.6f old_hit_m=%.6f new_hit_m=%.6f old_z_error_m=%.6f old_nz=%.6f new_nz=%.6f native_geom_abs_nz=%.6f lower_m=%.6f local_xy_m=%.6f,%.6f exact_source=%d physical_improvement=%d native_candidate=0\n",P.X,P.Y,P.Depth,OldHit,NewHit,OldError,A.NZ,B.NZ,P.AbsNZ,Lower,Local.X,Local.Y,int(Correspondence),int(Improvement));std::fflush(stdout);
 }
 const auto Walk=Rosewater::FindWalk(Layout,[&](double X,double Y){return New.SampleMesh(X,Y,1.);});
 const auto Read=[&](double X,double Y){return NM.Query(X,Y);};
 assert(Walk.Found&&MappedHydraulicAnchors::Dry(Read(Walk.Approach.X,Walk.Approach.Y))&&MappedHydraulicAnchors::Bank(Walk.Bank,Read,[](double,double){return true;})&&MappedHydraulicAnchors::Shore(Layout,Read)&&MappedHydraulicAnchors::Outlet(Layout,Read)&&MappedHydraulicAnchors::OutletConnected(Layout,Read));
 std::printf("INLET_ACTUAL_RAY_TOTAL exact=%u improved=%u samples=%zu exact_water_faces=%u exact_water_vertices=%zu native_candidate=0 optical_claim=0\n",Exact,Improved,Rays.size(),WB.Faces,WB.Vertices.size());std::fflush(stdout);
 assert(Valid&&Exact==Rays.size()&&Improved==Rays.size());
}
