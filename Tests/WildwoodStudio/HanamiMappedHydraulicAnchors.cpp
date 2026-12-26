#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiFirstWalk.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedHydraulicAnchors.h"
#include <cstdio>
#include <cstdlib>
using namespace WildwoodStudio;
namespace MH=MappedHydraulicAnchors;
static void Check(bool ok,const char* what){if(!ok){std::fprintf(stderr,"FAIL %s\n",what);std::exit(1);}}
static void Test(std::uint64_t seed){
 TerrainRecipe r;r.Seed=seed;r.Version=RosewaterTerrainVersion;r.HalfExtentM=256.;r.CellM=4.;r.ReliefM=84.;r.MicroReliefM=.42;r.FineReliefM=.055;
 TerrainField field;Check(field.Build(r),"actual signed Rosewater field");
 AdaptiveMesh mesh;AdaptivePlan plan;PhysicalGroundRelief::Stats macro;ForestHummocks::Stats signedGround;
 Check(BuildStudioAdaptive(field,mesh,plan,StudioAdaptiveTriangleBudget,&macro,nullptr,nullptr,&signedGround),"actual signed physical mesh");
 const auto sample=[&](double x,double y){return mesh.Query(x,y);};
 const auto& l=field.GetRosewaterLayout();
 const auto walk=Rosewater::FindWalk(l,[&](double x,double y){return field.SampleMesh(x,y,1.);});Check(walk.Found,"actual canonical source walk");
 const auto bank=MH::Bank(walk.Bank,sample,[](double,double){return true;});
 const auto shore=MH::Shore(l,sample);const auto outlet=MH::Outlet(l,sample);
 const auto namedWet=sample(l.OutletSill.X,l.OutletSill.Y);
 const auto namedBank=sample(walk.Bank.X,walk.Bank.Y);
 std::printf("MAPPED_HYDRAULIC_DIAG seed=%llx bank=%d shore=%d outlet=%d connected=%d named_bank_depth=%.6f named_bank_nz=%.6f named_outlet_wet=%d channel=%d depth=%.6f stage=%.6f\n",static_cast<unsigned long long>(seed),int(bank.has_value()),int(shore.has_value()),int(outlet.has_value()),int(MH::OutletConnected(l,sample)),namedBank.DepthM,namedBank.NZ,int(namedWet.Wet),int(namedWet.Channel),namedWet.DepthM,namedWet.WaterM);
 const auto sill=l.Local(l.OutletSill.X,l.OutletSill.Y);const unsigned steps=unsigned(std::ceil(-sill.Y/.5));double prev=0.;
 for(unsigned i=0;i<=steps;++i){const double y=sill.Y*double(i)/steps;const auto q=l.World(Rosewater::CenterX(l,y),y,0.);const auto a0=sample(q.X,q.Y);
  if(!a0.Valid||!a0.Wet||a0.DepthM<=.025||(i&&a0.WaterM>prev+.02))std::printf("MAPPED_OUTLET_PATH_REJECT index=%u y=%.6f valid=%d wet=%d depth=%.6f stage=%.6f prev_stage=%.6f\n",i,y,int(a0.Valid),int(a0.Wet),a0.DepthM,a0.WaterM,prev);
  prev=a0.WaterM;
 }
 std::fflush(stdout);
 Check(bank.has_value()&&shore.has_value()&&outlet.has_value(),"all mapped Bank, named lake Shore, connected outlet physical anchors");
 Check(MH::Dry(sample(walk.Approach.X,walk.Approach.Y)),"actual mapped arrival reference dry");
 Check(MH::OutletConnected(l,sample),"actual lake-to-outlet continuous shared wet stage");
 for(const auto& q:{*bank,*shore,*outlet})Check(MH::Dry(sample(q.P.X,q.P.Y))&&sample(q.Wet.X,q.Wet.Y).DepthM>.10,"actual dry seat and real wet target");
 Check(MH::LakeShoreWet(l,shore->Wet.X,shore->Wet.Y,sample(shore->Wet.X,shore->Wet.Y)),"genuine named inland lake shore");
 Check(std::hypot(shore->P.X-bank->P.X,shore->P.Y-bank->P.Y)>32.,"separate authored Bank and lake shoreline");
 Check(outlet->Wet.X==l.OutletSill.X&&outlet->Wet.Y==l.OutletSill.Y,"exact authored connected outlet target");
 std::printf("MAPPED_HYDRAULIC_SOURCE seed=%llx bank=%.6f,%.6f arrival=%.6f,%.6f shore=%.6f,%.6f outlet=%.6f,%.6f connected=1 native_seat_pending=1\n",static_cast<unsigned long long>(seed),bank->P.X,bank->P.Y,walk.Approach.X,walk.Approach.Y,shore->P.X,shore->P.Y,outlet->P.X,outlet->P.Y);
 // Remaining coverage source roles use same immutable actual mesh and original
 // generic habitat predicates. Do not claim native vegetation/capsule from
 // these terrain counts; actual regional seat/role gates remain mandatory.
 unsigned forest=0,raised=0,slope=0,offtrail=0;
 for(int y=-216;y<=216;y+=8)for(int x=-216;x<=216;x+=8){
  const auto q=sample(x,y);if(!MH::Dry(q,.83)||q.HeightM<1.5)continue;
  const double grade=std::hypot(q.NX,q.NY)/q.NZ;
  forest+=unsigned(q.Canopy>=.5&&q.Moisture>=.48&&q.Fern>=.42);
  raised+=unsigned(q.Moisture<=.60&&grade>=.05&&grade<=.60&&q.Canopy>=.35);
  slope+=unsigned(grade>=.16&&grade<=.65&&q.Exposure>=.5&&q.Canopy<=.52);
  offtrail+=1;
 }
 Check(forest>=4&&raised>=4&&slope>=4&&offtrail>=8,"actual source regional terrain opportunity counts");
 std::printf("MAPPED_HYDRAULIC_COVERAGE_SOURCE forest=%u raised=%u slope=%u offtrail=%u native_art_seat_pending=1\n",forest,raised,slope,offtrail);
}
int main(){Test(UINT64_C(0x48414e414d493031));Test(UINT64_C(0x48414e414d493032));return 0;}
