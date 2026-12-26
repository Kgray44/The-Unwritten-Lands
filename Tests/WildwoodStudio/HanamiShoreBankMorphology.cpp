#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiShoreBankMorphology.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedHydraulicAnchors.h"
#include <cassert>
#include <iostream>
using namespace WildwoodStudio;
int main(){
 using namespace ShoreBankMorphology;
 const Segment e{{0.,0.,1.},{10.,0.,1.}};
 const auto n=ToSegment({5.,3.,2.},e);assert(n.Valid&&n.Distance==3.&&n.Stage==1.);
 assert(Shape(0.,.8,.2,.5,.8)==0.&&Shape(6.,.8,.2,.5,.8)==0.);
 assert(Shape(2.2,.8,.2,.5,.8)>.10&&Shape(4.25,.8,.2,.5,-.5)<-.025);
 assert(Shape(2.2,0.,.2,.5,.8)==0.&&Shape(2.2,1.8,.2,.5,.8)==0.);
 for(int i=0;i<600;++i){const double x=Shape(i*.01,.8,.2,.5,.8);assert(x>=-Cut&&x<=Rise);}
 WaterMesh a,b;a.Vertices.push_back({0.,0.,1.,0.,0.,0.,1.});b=a;assert(SameWet(a,b));b.Vertices[0].Z+=.001;assert(!SameWet(a,b));
 std::cout<<"SHORE_BANK_SHAPE_PASS analytic_only=1 actual_native=0\n";
 for(const auto Seed:{0x48414e414d493031ull,0x48414e414d493032ull}){
  TerrainRecipe R;R.Seed=Seed;R.Version=RosewaterTerrainVersion;R.HalfExtentM=256.;R.CellM=4.;R.ReliefM=84.;R.MicroReliefM=.42;R.FineReliefM=.055;
  TerrainField Historical,Current;assert(Historical.Build(R));R.ContinuousDryValley=true;R.NaturalInletBanks=true;assert(Current.Build(R));
  AdaptiveMesh Mesh;AdaptivePlan Plan;PhysicalGroundRelief::Stats Ground;ForestHummocks::Stats Hummocks;
  assert(BuildStudioAdaptive(Current,Mesh,Plan,StudioAdaptiveTriangleBudget,&Ground,nullptr,nullptr,&Hummocks,&Historical,true));
  const auto Water=BuildWaterMesh(Mesh,true);const auto Indices=Mesh.Indices();const auto VertexCount=Mesh.Vertices().size();
  Stats Q;assert(Apply(Mesh,Seed,Q));assert(Q.Raised>0&&Q.Lowered>0&&Q.MaxRise<=Rise+.00002&&Q.MaxCut<=Cut+.00002);
  assert(Mesh.Indices()==Indices&&Mesh.Vertices().size()==VertexCount&&SameWet(Water,BuildWaterMesh(Mesh,true)));
  const auto& L=Current.GetRosewaterLayout();const auto Read=[&](double X,double Y){return Mesh.Query(X,Y);};
  const auto Walk=Rosewater::FindWalk(L,[&](double X,double Y){return Current.SampleMesh(X,Y,1.);});
  assert(Walk.Found&&MappedHydraulicAnchors::Dry(Read(Walk.Approach.X,Walk.Approach.Y))&&MappedHydraulicAnchors::Bank(Walk.Bank,Read,[](double,double){return true;})&&MappedHydraulicAnchors::Shore(L,Read)&&MappedHydraulicAnchors::Outlet(L,Read)&&MappedHydraulicAnchors::OutletConnected(L,Read));
  std::cout<<"SHORE_BANK_ACTUAL_SOURCE seed="<<Seed<<" segments="<<Q.ShoreSegments<<" raised="<<Q.Raised<<" lowered="<<Q.Lowered<<" max_rise_m="<<Q.MaxRise<<" max_cut_m="<<Q.MaxCut<<" water_faces="<<Water.Faces<<" actual_native=0\n";
 }

}
