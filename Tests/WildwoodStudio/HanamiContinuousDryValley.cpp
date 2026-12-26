#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedHydraulicAnchors.h"
#include <cstdio>
#include <cstdlib>
using namespace WildwoodStudio;
namespace MH=MappedHydraulicAnchors;
static void Check(bool ok,const char* what){if(!ok){std::fprintf(stderr,"FAIL %s\n",what);std::exit(1);}}
static void Test(std::uint64_t seed){
 TerrainRecipe r;r.Seed=seed;r.Version=RosewaterTerrainVersion;r.HalfExtentM=256.;r.CellM=4.;r.ReliefM=84.;r.MicroReliefM=.42;r.FineReliefM=.055;
 TerrainField oldField,newField;Check(oldField.Build(r),"actual historical Rosewater field");
 r.ContinuousDryValley=true;Check(newField.Build(r),"actual candidate Rosewater field");
 const auto& l=oldField.GetRosewaterLayout();unsigned changed=0,wet=0,apronChanged=0;double dryMax=0.,oldStep=0.,newStep=0.,oldBank=0.,newBank=0.,oldApronGrade=0.,newApronGrade=0.;
 for(int y=-256;y<=256;++y)for(int x=-256;x<=256;++x){
   const auto a=Rosewater::Evaluate(l,x,y,r.MicroReliefM,false),b=Rosewater::Evaluate(l,x,y,r.MicroReliefM,true);
   Check(a.Kind==b.Kind&&a.MeshStage==b.MeshStage&&a.WaterStage==b.WaterStage&&a.StageDX==b.StageDX&&a.StageDY==b.StageDY&&a.ChannelSupport==b.ChannelSupport&&a.LakeSupport==b.LakeSupport,"authored hydraulic support and stage exactly retained");
   if(a.Kind!=Rosewater::WetKind::Dry){++wet;Check(a.Terrain==b.Terrain,"exact historical wet source bathymetry");}
   const double d=std::abs(a.Terrain-b.Terrain);if(d>.05){++changed;dryMax=std::max(dryMax,d);}
   const auto q=l.Local(x,y);if(q.Y<=-.25*l.E&&q.Y>=-.82*l.E&&std::abs(q.X-Rosewater::CenterX(l,q.Y))>Rosewater::ChannelHalfWidth(l,q.Y)+4.5&&d>.05){++apronChanged;Check(b.Terrain<=a.Terrain+1.e-8,"outer outlet dry apron never fills");}
 }
 for(double y=-.35*l.E;y>=-.72*l.E;y-=2.)for(int side:{-1,1}){
   const double center=Rosewater::CenterX(l,y),width=Rosewater::ChannelHalfWidth(l,y);
   for(double d=width+2.;d<width+19.;d+=.25){
     const auto a=l.World(center+side*d,y),b=l.World(center+side*(d+.25),y);
     const auto grade=[&](bool mode){return std::abs(Rosewater::Evaluate(l,b.X,b.Y,r.MicroReliefM,mode).Terrain-Rosewater::Evaluate(l,a.X,a.Y,r.MicroReliefM,mode).Terrain)/.25;};
     oldApronGrade=std::max(oldApronGrade,grade(false));newApronGrade=std::max(newApronGrade,grade(true));
   }
 }
 for(int degree=0;degree<360;++degree){
   const double a=double(degree)*3.14159265358979323846/180.,cx=std::cos(a)*l.RX,cy=std::sin(a)*l.RY;
   auto near=[&](double threshold){
     double lo=.8,hi=1.3;for(unsigned i=0;i<40;++i){const double mid=(lo+hi)*.5;if(Rosewater::LakeRadius(l,l.LakeX+cx*mid,cy*mid)<threshold)lo=mid;else hi=mid;}
     const auto before=l.World(l.LakeX+cx*(lo-.0001),cy*(lo-.0001)),after=l.World(l.LakeX+cx*(hi+.0001),cy*(hi+.0001));
     if(Rosewater::Evaluate(l,before.X,before.Y).ChannelSupport||Rosewater::Evaluate(l,after.X,after.Y).ChannelSupport)return std::pair<double,double>{0.,0.};
     const auto jump=[&](bool mode){return std::abs(Rosewater::Evaluate(l,before.X,before.Y,r.MicroReliefM,mode).Terrain-Rosewater::Evaluate(l,after.X,after.Y,r.MicroReliefM,mode).Terrain);};
     return std::pair<double,double>{jump(false),jump(true)};
   };
   const auto m=near(1.06),b=near(1.);oldStep=std::max(oldStep,m.first);newStep=std::max(newStep,m.second);oldBank=std::max(oldBank,b.first);newBank=std::max(newBank,b.second);
 }
 std::printf("CONTINUOUS_DRY_VALLEY_SOURCE seed=%llx dry_changed=%u wet=%u outlet_apron=%u max_delta_m=%.6f meadow_old_step=%.6f meadow_new_step=%.6f bank_old_step=%.6f bank_new_step=%.6f outlet_old_max_grade=%.6f outlet_new_max_grade=%.6f\n",static_cast<unsigned long long>(seed),changed,wet,apronChanged,dryMax,oldStep,newStep,oldBank,newBank,oldApronGrade,newApronGrade);std::fflush(stdout);
 Check(changed>100&&wet>1000&&apronChanged>10&&dryMax>.5&&oldStep>1.&&newStep<.08&&oldBank>.1&&newBank<.08&&dryMax<96.&&newApronGrade<2.5&&newApronGrade<oldApronGrade*.30,"real continuous meadow/bank and bounded valley-side grade");
 AdaptiveMesh oldMesh,newMesh;AdaptivePlan oldPlan,newPlan;PhysicalGroundRelief::Stats oldMacro,newMacro;ForestHummocks::Stats oldHummock,newHummock;
 Check(BuildStudioAdaptive(oldField,oldMesh,oldPlan,StudioAdaptiveTriangleBudget,&oldMacro,nullptr,nullptr,&oldHummock),"actual historical signed topology");
 Check(BuildStudioAdaptive(newField,newMesh,newPlan,StudioAdaptiveTriangleBudget,&newMacro,nullptr,nullptr,&newHummock,&oldField),"actual candidate signed topology");
 Check(oldPlan.Cell==newPlan.Cell&&oldMesh.Indices()==newMesh.Indices()&&oldMesh.Vertices().size()==newMesh.Vertices().size(),"identical adaptive XY/index topology");
 unsigned meshChanged=0;double minDryGradient=1000.,maxDryGradient=0.;
 for(std::size_t i=0;i<oldMesh.Vertices().size();++i){const auto& a=oldMesh.Vertices()[i];const auto& b=newMesh.Vertices()[i];Check(a.X8==b.X8&&a.Y8==b.Y8&&a.WaterM==b.WaterM&&a.Channel==b.Channel,"exact physical coordinates and water stages");if(a.HeightM<=a.WaterM)Check(a.HeightM==b.HeightM,"exact original wet terrain vertices");if(std::abs(a.HeightM-b.HeightM)>.05){++meshChanged;const double grade=std::hypot(double(b.NX),double(b.NY))/b.NZ;minDryGradient=std::min(minDryGradient,grade);maxDryGradient=std::max(maxDryGradient,grade);}}
 const auto wa=BuildWaterMesh(oldMesh,true),wb=BuildWaterMesh(newMesh,true);
 Check(wa.Indices==wb.Indices&&wa.SourceFaces==wb.SourceFaces&&wa.Vertices.size()==wb.Vertices.size()&&wa.Faces==wb.Faces&&wa.AreaM2==wb.AreaM2,"exact original native-water source topology and area");
 for(std::size_t i=0;i<wa.Vertices.size();++i){const auto& a=wa.Vertices[i];const auto& b=wb.Vertices[i];Check(a.X==b.X&&a.Y==b.Y&&a.Z==b.Z&&a.Depth==b.Depth&&a.NX==b.NX&&a.NY==b.NY&&a.NZ==b.NZ,"exact clipped native-water source vertices, stage and normals");}
 Check(meshChanged>100&&minDryGradient<.3&&maxDryGradient>.2,"actual varied physical dry grade and morphology");
 const auto sample=[&](double x,double y){return newMesh.Query(x,y);};
 const auto walk=Rosewater::FindWalk(l,[&](double x,double y){return newField.SampleMesh(x,y,1.);});
 Check(walk.Found&&MH::Dry(sample(walk.Approach.X,walk.Approach.Y))&&MH::Bank(walk.Bank,sample,[](double,double){return true;}).has_value()&&MH::Shore(l,sample).has_value()&&MH::Outlet(l,sample).has_value()&&MH::OutletConnected(l,sample),"actual mapped bank, shore, outlet, connected source remains");
 std::printf("CONTINUOUS_DRY_VALLEY_MESH seed=%llx mesh_changed=%u dry_gradient_min=%.6f dry_gradient_max=%.6f exact_water_faces=%u exact_water_vertices=%zu actual_native=0 visual=0\n",static_cast<unsigned long long>(seed),meshChanged,minDryGradient,maxDryGradient,wa.Faces,wa.Vertices.size());
}
int main(){Test(UINT64_C(0x48414e414d493031));Test(UINT64_C(0x48414e414d493032));return 0;}
