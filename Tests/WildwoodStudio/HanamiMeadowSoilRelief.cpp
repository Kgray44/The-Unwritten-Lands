#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio;
static void Test(std::uint64_t seed)
{
 TerrainRecipe r;r.Seed=seed;r.Version=RosewaterTerrainVersion;r.HalfExtentM=256.;r.CellM=4.;r.ReliefM=84.;r.MicroReliefM=.42;r.FineReliefM=.055;
 TerrainField history,candidate;assert(history.Build(r));r.ContinuousDryValley=true;assert(candidate.Build(r));
 AdaptiveMesh oldMesh,newMesh;AdaptivePlan oldPlan,newPlan;PhysicalGroundRelief::Stats oldMacro,newMacro;ForestHummocks::Stats oldStats,newStats;
 assert(BuildStudioAdaptive(candidate,oldMesh,oldPlan,StudioAdaptiveTriangleBudget,&oldMacro,nullptr,nullptr,&oldStats,&history));
 assert(BuildStudioAdaptive(candidate,newMesh,newPlan,StudioAdaptiveTriangleBudget,&newMacro,nullptr,nullptr,&newStats,&history,true));
 assert(oldStats.MeadowFeatures==0&&newStats.MeadowFeatures>0&&oldPlan.Cell==newPlan.Cell&&oldPlan.Triangles==newPlan.Triangles&&oldMesh.Indices()==newMesh.Indices());
 assert(oldMacro.Raised==newMacro.Raised&&oldMacro.MaximumM==newMacro.MaximumM&&oldMacro.RmsM==newMacro.RmsM);
 const auto& a=oldMesh.Vertices();const auto& b=newMesh.Vertices();assert(a.size()==b.size());
 unsigned raised=0,lowered=0,changed=0;double maximum=0.,residual=0.;
 for(std::size_t i=0;i<a.size();++i){assert(a[i].X8==b[i].X8&&a[i].Y8==b[i].Y8&&a[i].WaterM==b[i].WaterM&&a[i].Channel==b[i].Channel);
   const double dz=double(b[i].HeightM)-a[i].HeightM; if(std::abs(dz)>.001){++changed;raised+=dz>0.;lowered+=dz<0.;maximum=std::max(maximum,std::abs(dz));}
   if(a[i].Channel||a[i].HeightM-a[i].WaterM<2.5||a[i].DrainageM<10.)assert(dz==0.);
 }
 const auto wa=BuildWaterMesh(oldMesh,true),wb=BuildWaterMesh(newMesh,true);assert(wa.Indices==wb.Indices&&wa.SourceFaces==wb.SourceFaces&&wa.Vertices.size()==wb.Vertices.size()&&wa.AreaM2==wb.AreaM2);
 for(std::size_t i=0;i<wa.Vertices.size();++i){const auto& p=wa.Vertices[i];const auto& q=wb.Vertices[i];assert(p.X==q.X&&p.Y==q.Y&&p.Z==q.Z&&p.Depth==q.Depth&&p.NX==q.NX&&p.NY==q.NY&&p.NZ==q.NZ);}
 const auto sample=[&](double x,double y){auto s=candidate.SurfaceSample(x,y);const auto q=newMesh.Query(x,y);s.Valid=q.Valid;s.HeightM=q.HeightM;s.WaterSurfaceM=q.WaterM;s.WaterDepthM=q.DepthM;s.Wet=q.Wet;s.Channel=q.Channel;s.NormalZ=q.NZ;s.Slope=std::hypot(q.NX,q.NY)/q.NZ;return s;};
 const auto walk=Rosewater::FindWalk(candidate.GetRosewaterLayout(),sample);assert(walk.Found&&walk.MeadowFound);
 double stationMin=1.e9,stationMax=-1.e9;unsigned dry=0,localChanged=0;for(int y=-12;y<=12;++y)for(int x=-12;x<=12;++x){const double px=walk.Meadow.X+x*.5,py=walk.Meadow.Y+y*.5;const auto old=oldMesh.Query(px,py),q=newMesh.Query(px,py);if(!old.Valid||!q.Valid||q.Wet||q.Channel||q.DepthM>.001)continue;++dry;stationMin=std::min(stationMin,q.HeightM);stationMax=std::max(stationMax,q.HeightM);const double delta=std::abs(q.HeightM-old.HeightM);residual=std::max(residual,delta);localChanged+=delta>.005;}
 assert(changed>100&&raised>10&&lowered>10&&maximum>.025&&maximum<=.18&&dry>100&&newStats.MaxAddedGrade<=ForestHummocks::MaxAddedFaceGrade+.0002&&newStats.MaxChangedFaceGrade<=ForestHummocks::MaxTraversableGrade+.0002);
 std::printf("HANAMI_MEADOW_SOIL_RELIEF seed=%llx features=%zu changed=%u raised=%u lowered=%u max_delta_m=%.6f meadow_dry_samples=%u meadow_local_changed=%u meadow_local_delta_m=%.6f meadow_height_span_m=%.6f water_faces=%u native=0 optical=0\n",static_cast<unsigned long long>(seed),newStats.MeadowFeatures,changed,raised,lowered,maximum,dry,localChanged,residual,stationMax-stationMin,wa.Faces);
 assert(localChanged>0&&residual>.01); // Named real meadow must actually change; no optical/native claim.
}
int main(){Test(UINT64_C(0x48414e414d493031));Test(UINT64_C(0x48414e414d493032));std::puts("ACTUAL_PORTABLE_MEADOW_SOIL_RELIEF_SOURCE_PASS");}
