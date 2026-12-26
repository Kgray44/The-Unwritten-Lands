#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedHydraulicAnchors.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio;
static void Test(const std::uint64_t Seed){
 TerrainRecipe Recipe;Recipe.Seed=Seed;Recipe.Version=RosewaterTerrainVersion;Recipe.HalfExtentM=256.;Recipe.CellM=4.;Recipe.ReliefM=84.;Recipe.MicroReliefM=.42;Recipe.FineReliefM=.055;
 TerrainField Historical,Valley,Inlet;assert(Historical.Build(Recipe));Recipe.ContinuousDryValley=true;assert(Valley.Build(Recipe));Recipe.NaturalInletBanks=true;assert(Inlet.Build(Recipe));
 AdaptiveMesh Old,InletOnly,Combined;AdaptivePlan OldPlan,InletPlan,CombinedPlan;PhysicalGroundRelief::Stats MacroOld,MacroInlet,MacroCombined;ForestHummocks::Stats HOld,HInlet,HCombined;
 assert(BuildStudioAdaptive(Valley,Old,OldPlan,StudioAdaptiveTriangleBudget,&MacroOld,nullptr,nullptr,&HOld,&Historical));
 assert(BuildStudioAdaptive(Inlet,InletOnly,InletPlan,StudioAdaptiveTriangleBudget,&MacroInlet,nullptr,nullptr,&HInlet,&Historical));
 assert(BuildStudioAdaptive(Inlet,Combined,CombinedPlan,StudioAdaptiveTriangleBudget,&MacroCombined,nullptr,nullptr,&HCombined,&Historical,true));
 assert(OldPlan.Cell==InletPlan.Cell&&InletPlan.Cell==CombinedPlan.Cell&&Old.Indices()==InletOnly.Indices()&&InletOnly.Indices()==Combined.Indices());
 const auto WA=BuildWaterMesh(Old,true),WB=BuildWaterMesh(Combined,true);
 assert(WA.Indices==WB.Indices&&WA.SourceFaces==WB.SourceFaces&&WA.Faces==WB.Faces&&WA.Vertices.size()==WB.Vertices.size()&&WA.AreaM2==WB.AreaM2);
 for(std::size_t I=0;I<WA.Vertices.size();++I){const auto& A=WA.Vertices[I];const auto& B=WB.Vertices[I];assert(A.X==B.X&&A.Y==B.Y&&A.Z==B.Z&&A.Depth==B.Depth&&A.NX==B.NX&&A.NY==B.NY&&A.NZ==B.NZ);}
 const auto& Layout=Inlet.GetRosewaterLayout();unsigned InletDry=0;double MaximumGrade=0.;
 for(double Section:{.40,.52,.64}){const double Y=Section*Layout.E,Center=Rosewater::CenterX(Layout,Y),Width=Rosewater::ChannelHalfWidth(Layout,Y);
  for(int Side:{-1,1})for(int Offset=2;Offset<=22;Offset+=2){const auto Site=Layout.World(Center+Side*(Width+Offset),Y);const auto Sample=Combined.Query(Site.X,Site.Y);
   assert(Sample.Valid&&!Sample.Wet&&!Sample.Channel&&Sample.DepthM<=.001&&Sample.NZ>0.);++InletDry;MaximumGrade=std::max(MaximumGrade,std::hypot(Sample.NX,Sample.NY)/Sample.NZ);}}
 assert(InletDry==66);
 const auto Surface=[&](double X,double Y){auto S=Inlet.SurfaceSample(X,Y);const auto Q=Combined.Query(X,Y);S.Valid=Q.Valid;S.HeightM=Q.HeightM;S.WaterSurfaceM=Q.WaterM;S.WaterDepthM=Q.DepthM;S.Wet=Q.Wet;S.Channel=Q.Channel;S.NormalZ=Q.NZ;S.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;return S;};
 const auto Walk=Rosewater::FindWalk(Layout,Surface);const auto Query=[&](double X,double Y){return Combined.Query(X,Y);};
 assert(Walk.Found&&Walk.MeadowFound&&MappedHydraulicAnchors::Dry(Query(Walk.Approach.X,Walk.Approach.Y))&&MappedHydraulicAnchors::Bank(Walk.Bank,Query,[](double,double){return true;})&&MappedHydraulicAnchors::Shore(Layout,Query)&&MappedHydraulicAnchors::Outlet(Layout,Query)&&MappedHydraulicAnchors::OutletConnected(Layout,Query));
 assert(HInlet.MeadowFeatures==0&&HCombined.MeadowFeatures>0&&HCombined.MeadowNamed.Admitted>0&&HCombined.MeadowGlobal.Admitted==HCombined.MeadowFeatures);
 unsigned MeadowDry=0,MeadowChanged=0;double MeadowDelta=0.;
 for(int Y=-12;Y<=12;++Y)for(int X=-12;X<=12;++X){const double PX=Walk.Meadow.X+X*.5,PY=Walk.Meadow.Y+Y*.5;const auto A=InletOnly.Query(PX,PY),B=Combined.Query(PX,PY);if(!A.Valid||!B.Valid||B.Wet||B.Channel||B.DepthM>.001)continue;++MeadowDry;const double Delta=std::abs(A.HeightM-B.HeightM);MeadowDelta=std::max(MeadowDelta,Delta);MeadowChanged+=unsigned(Delta>.005);}
 assert(MeadowDry>100&&MeadowChanged>0&&MeadowDelta>.01&&HCombined.MaxAddedGrade<=ForestHummocks::MaxAddedFaceGrade+.0002&&HCombined.MaxChangedFaceGrade<=ForestHummocks::MaxTraversableGrade+.0002);
 std::printf("HANAMI_INLET_MEADOW_COMBINED seed=%llx inlet_dry=%u inlet_max_grade=%.6f meadow_features=%zu named=%zu meadow_dry=%u meadow_changed=%u meadow_delta_m=%.6f exact_water_faces=%u exact_water_vertices=%zu native=0 optical=0\n",static_cast<unsigned long long>(Seed),InletDry,MaximumGrade,HCombined.MeadowFeatures,HCombined.MeadowNamed.Admitted,MeadowDry,MeadowChanged,MeadowDelta,WB.Faces,WB.Vertices.size());std::fflush(stdout);
}
int main(){Test(UINT64_C(0x48414e414d493031));Test(UINT64_C(0x48414e414d493032));std::puts("ACTUAL_PORTABLE_HANAMI_INLET_MEADOW_COMBINED_PASS");}
