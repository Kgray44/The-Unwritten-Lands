#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedHydraulicAnchors.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
#include <array>
#include <cstdint>
using namespace WildwoodStudio;
struct Ray {unsigned X=0,Y=0;double Depth=0.,DX=0.,DY=0.,DZ=0.,PX=0.,PY=0.,PZ=0.,Rock=0.;};
static constexpr double EX=6.05960648,EY=-88.16896966,EZ=26.20474492;
static bool Soil(const AdaptiveQuery& Q){return Q.Valid&&!Q.Wet&&!Q.Channel&&Q.DepthM<=.001&&Q.NZ>.85&&std::hypot(Q.NX,Q.NY)/Q.NZ<.52&&Q.Rock<.66&&Q.Moisture>.12&&Q.DrainageM>1.9;}
static bool Rock(const AdaptiveQuery& Q){return Q.Valid&&!Q.Wet&&!Q.Channel&&(Q.NZ<.5||std::hypot(Q.NX,Q.NY)/Q.NZ>=.72||Q.Rock>=.75);}
static double FirstTerrain(const AdaptiveMesh& Mesh,const Ray& R){
 double Last=1.;
 for(double D=1.25;D<=400.;D+=.25){
  const auto Q=Mesh.Query(EX+D*R.DX,EY+D*R.DY);
  if(Q.Valid&&Q.HeightM>=EZ+D*R.DZ){
   double Hi=D,Lo=Last;for(unsigned I=0;I<20;++I){const double At=.5*(Hi+Lo);const auto P=Mesh.Query(EX+At*R.DX,EY+At*R.DY);if(P.Valid&&P.HeightM>=EZ+At*R.DZ)Hi=At;else Lo=At;}return Hi;
  }Last=D;
 }return -1.;
}
static void WriteGeometry(const AdaptiveMesh& M,const char* Name){
 std::ofstream O(Name,std::ios::binary|std::ios::trunc);assert(O);
 for(const auto& V:M.Vertices()){const std::array<double,3> P={M.X(V)*100.,M.Y(V)*100.,double(V.HeightM)*100.};O.write(reinterpret_cast<const char*>(P.data()),sizeof(P));}
 for(const auto I:M.Indices()){const auto N=std::int32_t(I);O.write(reinterpret_cast<const char*>(&N),sizeof(N));}O.flush();assert(O);
}
static void Test(std::uint64_t Seed,const std::vector<Ray>& Rays,const char* OldGeometry,const char* NewGeometry){
 TerrainRecipe R;R.Seed=Seed;R.Version=RosewaterTerrainVersion;R.HalfExtentM=256.;R.CellM=4.;R.ReliefM=84.;R.MicroReliefM=.42;R.FineReliefM=.055;
 TerrainField Historical,Old,New;assert(Historical.Build(R));R.ContinuousDryValley=true;R.NaturalInletBanks=true;assert(Old.Build(R));R.ForestHillShoulders=true;assert(New.Build(R));
 AdaptiveMesh A,B;AdaptivePlan AP,BP;PhysicalGroundRelief::Stats AM,BM;ForestHummocks::Stats AH,BH;
 assert(BuildStudioAdaptive(Old,A,AP,StudioAdaptiveTriangleBudget,&AM,nullptr,nullptr,&AH,&Historical,true));
 assert(BuildStudioAdaptive(New,B,BP,StudioAdaptiveTriangleBudget,&BM,nullptr,nullptr,&BH,&Historical,true));
 assert(A.Indices()==B.Indices()&&A.Vertices().size()==B.Vertices().size());
 const auto WA=BuildWaterMesh(A,true),WB=BuildWaterMesh(B,true);
 assert(WA.Indices==WB.Indices&&WA.SourceFaces==WB.SourceFaces&&WA.Faces==WB.Faces&&WA.Vertices.size()==WB.Vertices.size()&&WA.AreaM2==WB.AreaM2);
 for(std::size_t I=0;I<WA.Vertices.size();++I){const auto& X=WA.Vertices[I];const auto& Y=WB.Vertices[I];assert(X.X==Y.X&&X.Y==Y.Y&&X.Z==Y.Z&&X.Depth==Y.Depth&&X.NX==Y.NX&&X.NY==Y.NY&&X.NZ==Y.NZ);}
 const auto L=Old.GetRosewaterLayout();
 unsigned Before=0,After=0,OldRock=0,NewRock=0,Changed=0,Protected=0,ProtectedDiff=0,Total=0;
 double OldMax=-1.e9,NewMax=-1.e9;
 for(int Y=-256;Y<=256;Y+=4)for(int X=-256;X<=256;X+=4){
  const auto P=L.Local(X,Y);const double Radius=Rosewater::LakeRadius(L,P.X,P.Y);
  const auto XQ=A.Query(X,Y),YQ=B.Query(X,Y);
  if(!XQ.Valid||!YQ.Valid)continue;
  if(XQ.Wet||XQ.Channel||XQ.DrainageM<12.){if(XQ.HeightM!=YQ.HeightM||XQ.WaterM!=YQ.WaterM||XQ.DepthM!=YQ.DepthM){++ProtectedDiff;if(ProtectedDiff<=8)std::printf("HILL_PROTECTED_DIFF x=%d y=%d old=%.9f new=%.9f water=%.9f drainage=%.9f\n",X,Y,XQ.HeightM,YQ.HeightM,XQ.WaterM,XQ.DrainageM);}++Protected;continue;}
  if(Radius<1.42||Radius>3.6||XQ.DrainageM<32.)continue;
  ++Total;Before+=Soil(XQ);After+=Soil(YQ);OldRock+=Rock(XQ);NewRock+=Rock(YQ);Changed+=std::abs(XQ.HeightM-YQ.HeightM)>.50;
  OldMax=std::max(OldMax,XQ.HeightM);NewMax=std::max(NewMax,YQ.HeightM);
 }
 std::printf("HILL_PHYSICAL seed=%llx samples=%u soil_before=%u soil_after=%u strong_rock_before=%u strong_rock_after=%u changed=%u protected=%u protected_diff=%u peak_old=%.6f peak_new=%.6f water_faces=%u water_vertices=%zu\n",(unsigned long long)Seed,Total,Before,After,OldRock,NewRock,Changed,Protected,ProtectedDiff,OldMax,NewMax,WA.Faces,WA.Vertices.size());std::fflush(stdout);
 assert(Total>1000&&Changed>300&&After>Before+100&&NewRock>50&&NewMax>L.Stage+24.&&Protected>100&&ProtectedDiff==0);
 const auto Query=[&](double X,double Y){return B.Query(X,Y);};
 const auto Surface=[&](double X,double Y){auto S=New.SurfaceSample(X,Y);const auto Q=B.Query(X,Y);S.Valid=Q.Valid;S.HeightM=Q.HeightM;S.WaterSurfaceM=Q.WaterM;S.WaterDepthM=Q.DepthM;S.Wet=Q.Wet;S.Channel=Q.Channel;S.NormalZ=Q.NZ;S.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;return S;};
 const auto Walk=Rosewater::FindWalk(L,Surface);
 assert(Walk.Found&&Walk.MeadowFound&&MappedHydraulicAnchors::Dry(Query(Walk.Approach.X,Walk.Approach.Y))&&MappedHydraulicAnchors::Bank(Walk.Bank,Query,[](double,double){return true;})&&MappedHydraulicAnchors::Shore(L,Query)&&MappedHydraulicAnchors::Outlet(L,Query)&&MappedHydraulicAnchors::OutletConnected(L,Query));
 if(Seed!=UINT64_C(0x48414e414d493031))return;
 WriteGeometry(A,OldGeometry);WriteGeometry(B,NewGeometry);
 unsigned OldExact=0,NewSoil=0,NewStrong=0,NewHits=0;
 for(const auto& Q:Rays){const auto O=A.Query(Q.PX,Q.PY);const double OldHit=FirstTerrain(A,Q),NewHit=FirstTerrain(B,Q);
  const bool OldOK=OldHit>0.&&std::abs(OldHit-Q.Depth)<=.25&&std::abs(O.HeightM-Q.PZ)<=.30;OldExact+=OldOK;
  const auto N=B.Query(EX+NewHit*Q.DX,EY+NewHit*Q.DY);
  const bool Valid=NewHit>0.&&N.Valid&&!N.Wet&&!N.Channel&&std::abs(N.HeightM-(EZ+NewHit*Q.DZ))<=.01;
  NewHits+=Valid;NewSoil+=Valid&&Soil(N);NewStrong+=Valid&&Rock(N);
  std::printf("HILL_RAY pixel=%u,%u old_exact=%d old_depth=%.6f new_depth=%.6f source_new_valid=%d new_slope=%.6f new_rock=%.6f new_moisture=%.6f soil=%d strong_rock=%d native_candidate=0\n",Q.X,Q.Y,int(OldOK),OldHit,NewHit,int(Valid),std::hypot(N.NX,N.NY)/std::max(N.NZ,.00001),N.Rock,N.Moisture,int(Valid&&Soil(N)),int(Valid&&Rock(N)));
 }
 std::printf("HILL_RAY_TOTAL old_exact=%u new_hits=%u new_soil=%u new_strong=%u\n",OldExact,NewHits,NewSoil,NewStrong);std::fflush(stdout);
 assert(OldExact==41&&NewHits>=30&&NewSoil>=12&&NewStrong>=2);
}
int main(int argc,char** argv){
 assert(argc==4);std::ifstream In(argv[1]);std::string Header;std::getline(In,Header);assert(Header=="pixel_x pixel_y view_depth_m dir_x dir_y dir_z world_x world_y world_z raw_rock");std::vector<Ray> Rays;Ray R;
 while(In>>R.X>>R.Y>>R.Depth>>R.DX>>R.DY>>R.DZ>>R.PX>>R.PY>>R.PZ>>R.Rock)Rays.push_back(R);
 assert(In.eof()&&Rays.size()==41);
 Test(UINT64_C(0x48414e414d493031),Rays,argv[2],argv[3]);Test(UINT64_C(0x48414e414d493032),Rays,argv[2],argv[3]);
 std::puts("ACTUAL_PORTABLE_HANAMI_FOREST_HILL_SHOULDER_PASS");
}
