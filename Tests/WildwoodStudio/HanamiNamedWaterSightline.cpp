#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiNamedWaterSightline.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Contract.h"
#include <cstdio>
#include <cstdlib>
using namespace WildwoodStudio;
namespace NW=HanamiNamedWater;
using namespace HanamiPreview02;
static_assert(NextGroupPhase(Transformation,GroupPhase::Field)==GroupPhase::Done);
static_assert(NextGroupPhase(Transformation,GroupPhase::Field,true)==GroupPhase::NamedWater);
static_assert(NextGroupPhase(Transformation,GroupPhase::NamedWater,true)==GroupPhase::Done);
static_assert(NextGroupPhase(TransformationControl,GroupPhase::Field,true)==GroupPhase::Done);
static void Check(bool ok,const char* what){if(!ok){std::fprintf(stderr,"FAIL %s\n",what);std::exit(1);}}
static void Test(std::uint64_t seed){
 TerrainRecipe r;r.Seed=seed;r.Version=RosewaterTerrainVersion;r.HalfExtentM=256.;r.CellM=4.;r.ReliefM=84.;r.MicroReliefM=.42;r.FineReliefM=.055;
 TerrainField field;Check(field.Build(r),"actual authored mapped seed");
 AdaptiveMesh mesh;AdaptivePlan plan;PhysicalGroundRelief::Stats macro;ForestHummocks::Stats signedGround;
 Check(BuildStudioAdaptive(field,mesh,plan,StudioAdaptiveTriangleBudget,&macro,nullptr,nullptr,&signedGround),"actual shared physical macro+signed terrain");
 const auto& layout=field.GetRosewaterLayout();
 const Rosewater::Point sites[]={layout.LakeCenter,layout.FallsTop,layout.FallsFoot,layout.OutletSill};
 const auto sample=[&](double x,double y){return mesh.Query(x,y);};
 unsigned total=0;
 for(unsigned i=0;i<4;++i){
  const NW::Point target{sites[i].X,sites[i].Y};
  const auto wet=sample(target.X,target.Y);Check(wet.Valid&&wet.Wet&&wet.DepthM>.025,"actual authored named wet point");
  const auto roster=NW::Survey(sample,target,i==0?48.:8.);Check(!roster.empty(),"actual dry named visibility roster");
  for(const auto& view:roster){
    Check(NW::Dry(sample,view.Start)&&NW::Dry(sample,view.Approach)&&view.Water.X==target.X&&view.Water.Y==target.Y&&view.WaterM==wet.WaterM,"actual source unchanged wet target and dry approach");
    Check(std::abs(std::hypot(view.Start.X-view.Approach.X,view.Start.Y-view.Approach.Y)-2.)<1.e-7,"two metre source approach");
    const auto f=sample(view.Approach.X,view.Approach.Y);Check(NW::Clear(sample,view.Approach,f.HeightM+1.6,target,wet.WaterM+.03),"actual terrain line of sight");
  }
  total+=unsigned(roster.size());
  std::printf("NAMED_WATER_SOURCE seed=%llx site=%u actual_candidates=%zu first_distance_m=%.3f exact_target=%.6f,%.6f native_collision_pending=1 native_raster_pending=1\n",static_cast<unsigned long long>(seed),i,roster.size(),roster.front().DistanceM,target.X,target.Y);
 }
 Check(total>=4,"each site real authored source");
}
int main(){Test(UINT64_C(0x48414e414d493031));Test(UINT64_C(0x48414e414d493032));return 0;}
