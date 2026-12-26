#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedHydraulicAnchors.h"
#include <cstdio>
#include <cstdlib>
using namespace WildwoodStudio;
static void Check(bool Ok,const char* What){if(!Ok){std::fprintf(stderr,"FAIL %s\n",What);std::exit(1);}}
static void Test(std::uint64_t Seed){
 TerrainRecipe R;R.Seed=Seed;R.Version=RosewaterTerrainVersion;R.HalfExtentM=256.;R.CellM=4.;R.ReliefM=84.;R.MicroReliefM=.42;R.FineReliefM=.055;
 TerrainField Baseline,Old,New;Check(Baseline.Build(R),"historical source");R.ContinuousDryValley=true;Check(Old.Build(R),"exact current valley");R.NaturalInletBanks=true;Check(New.Build(R),"candidate physical source");
 const auto& L=Old.GetRosewaterLayout();unsigned Changed=0,Wet=0;double MaxDelta=0.;
 const auto Evaluate=[&](double X,double Y,bool Natural){return Rosewater::Evaluate(L,X,Y,R.MicroReliefM,true,Natural);};
 for(int Y=-256;Y<=256;++Y)for(int X=-256;X<=256;++X){const auto A=Evaluate(X,Y,false),B=Evaluate(X,Y,true);
    Check(A.Kind==B.Kind&&A.MeshStage==B.MeshStage&&A.WaterStage==B.WaterStage&&A.StageDX==B.StageDX&&A.StageDY==B.StageDY&&A.ChannelSupport==B.ChannelSupport&&A.LakeSupport==B.LakeSupport,"exact hydraulic stage/source support");
    if(A.Kind!=Rosewater::WetKind::Dry||A.Terrain<=A.MeshStage+.025){++Wet;Check(A.Terrain==B.Terrain,"wet and adjacent source retained");}
    if(std::abs(A.Terrain-B.Terrain)>.05){++Changed;MaxDelta=std::max(MaxDelta,A.Terrain-B.Terrain);const auto Local=L.Local(X,Y);Check(Local.Y>=.19*L.E&&Local.Y<=.82*L.E&&B.Terrain<=A.Terrain+1.e-8,"only dry inlet lowering");}
 }
 double OldNear=0.,NewNear=0.;unsigned Improved=0;
 for(double Y=.33*L.E;Y<.70*L.E;Y+=2.)for(int Side:{-1,1}){
    const double C=Rosewater::CenterX(L,Y),W=Rosewater::ChannelHalfWidth(L,Y);double OldGrade=0.,NewGrade=0.;
    for(double D=W+2.;D<W+22.;D+=.25){const auto A=L.World(C+Side*D,Y),B=L.World(C+Side*(D+.25),Y);
      OldGrade=std::max(OldGrade,std::abs(Evaluate(A.X,A.Y,false).Terrain-Evaluate(B.X,B.Y,false).Terrain)/.25);
      NewGrade=std::max(NewGrade,std::abs(Evaluate(A.X,A.Y,true).Terrain-Evaluate(B.X,B.Y,true).Terrain)/.25);}
    OldNear=std::max(OldNear,OldGrade);NewNear=std::max(NewNear,NewGrade);Improved+=unsigned(NewGrade<OldGrade*.65);
 }
 std::printf("HANAMI_INLET_SOURCE seed=%llx changed=%u wet_protected=%u max_lower_m=%.6f old_grade=%.6f new_grade=%.6f improved_sections=%u\n",static_cast<unsigned long long>(Seed),Changed,Wet,MaxDelta,OldNear,NewNear,Improved);std::fflush(stdout);
 Check(Changed>100&&Wet>1000&&MaxDelta>.5&&MaxDelta<96.&&Improved>10&&NewNear<OldNear*.70,"broad dry gorge slope improvement");
 AdaptiveMesh OM,NM;AdaptivePlan OP,NP;PhysicalGroundRelief::Stats OR,NR;ForestHummocks::Stats OH,NH;
 Check(BuildStudioAdaptive(Old,OM,OP,StudioAdaptiveTriangleBudget,&OR,nullptr,nullptr,&OH,&Baseline),"actual current signed terrain");
 Check(BuildStudioAdaptive(New,NM,NP,StudioAdaptiveTriangleBudget,&NR,nullptr,nullptr,&NH,&Baseline),"actual candidate signed terrain");
 Check(OP.Cell==NP.Cell&&OM.Indices()==NM.Indices()&&OM.Vertices().size()==NM.Vertices().size(),"same actual mesh topology");
 const auto WA=BuildWaterMesh(OM,true),WB=BuildWaterMesh(NM,true);
 Check(WA.Indices==WB.Indices&&WA.SourceFaces==WB.SourceFaces&&WA.Vertices.size()==WB.Vertices.size()&&WA.Faces==WB.Faces&&WA.AreaM2==WB.AreaM2,"same exact water faces and area");
 for(std::size_t I=0;I<WA.Vertices.size();++I){const auto& A=WA.Vertices[I];const auto& B=WB.Vertices[I];Check(A.X==B.X&&A.Y==B.Y&&A.Z==B.Z&&A.Depth==B.Depth&&A.NX==B.NX&&A.NY==B.NY&&A.NZ==B.NZ,"same exact water position/depth/normal");}
 // Actual d533 OfftrailWide camera (106.74944,38.28196,45.11793)m yaw148.
 // Its screen-right azimuth points toward mapped west/inlet falls, not
 // the map boundary. Report physical intersections, not a pixel claim.
 if(Seed==0x48414e414d493031ull){
   for(double Yaw:{148.,170.,190.}){
     const double A=Yaw*3.141592653589793/180.;double OHit=0.,NHit=0.;
     for(double D=5.;D<300.;D+=.5){const double X=106.74944+D*std::cos(A),Y=38.28196+D*std::sin(A);const auto O=OM.Query(X,Y),N=NM.Query(X,Y);const double Z=45.11793+D*std::tan(-4.*3.141592653589793/180.);
       if(OHit==0.&&O.Valid&&O.HeightM>=Z)OHit=D;if(NHit==0.&&N.Valid&&N.HeightM>=Z)NHit=D;}
     std::printf("HANAMI_INLET_VIEW_RAY yaw=%.1f old_hit_m=%.3f new_hit_m=%.3f native=0\n",Yaw,OHit,NHit);}
 }
 const auto Walk=Rosewater::FindWalk(L,[&](double X,double Y){return New.SampleMesh(X,Y,1.);});
 const auto Read=[&](double X,double Y){return NM.Query(X,Y);};
 Check(Walk.Found&&MappedHydraulicAnchors::Dry(Read(Walk.Approach.X,Walk.Approach.Y))&&MappedHydraulicAnchors::Bank(Walk.Bank,Read,[](double,double){return true;})&&MappedHydraulicAnchors::Shore(L,Read)&&MappedHydraulicAnchors::Outlet(L,Read)&&MappedHydraulicAnchors::OutletConnected(L,Read),"actual mapped bank shore outlet topology remains");
 std::printf("HANAMI_INLET_MESH seed=%llx exact_water_faces=%u exact_water_vertices=%zu native=0 visual=0\n",static_cast<unsigned long long>(Seed),WB.Faces,WB.Vertices.size());
}
int main(){Test(0x48414e414d493031ull);Test(0x48414e414d493032ull);}
