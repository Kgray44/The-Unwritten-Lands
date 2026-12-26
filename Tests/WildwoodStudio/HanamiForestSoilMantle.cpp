#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
using namespace WildwoodStudio;
static void Check(bool ok,const char* m){if(!ok){std::fprintf(stderr,"FAIL %s\n",m);std::exit(1);}}
static TerrainSample Sample(const AdaptiveMesh& Mesh,double X,double Y){const auto Q=Mesh.Query(X,Y);TerrainSample S;if(!Q.Valid)return S;S.Valid=true;S.HeightM=Q.HeightM;S.WaterSurfaceM=Q.WaterM;S.WaterDepthM=Q.DepthM;S.Wet=Q.Wet;S.Channel=Q.Channel;S.NormalX=Q.NX;S.NormalY=Q.NY;S.NormalZ=Q.NZ;S.Slope=Q.NZ>0.?std::hypot(Q.NX,Q.NY)/Q.NZ:1.e9;S.DrainageDistanceM=Q.DrainageM;return S;}
static void Test(std::uint64_t Seed,const PhysicalMeso::Sources& Src){
 TerrainRecipe R;R.Seed=Seed;R.Version=RosewaterTerrainVersion;R.HalfExtentM=256.;R.CellM=4.;R.ReliefM=84.;R.MicroReliefM=.42;R.FineReliefM=.055;
 TerrainField Historical,Field;Check(Historical.Build(R),"exact historical field");R.ContinuousDryValley=true;R.NaturalInletBanks=true;Check(Field.Build(R),"exact current inlet field");
 AdaptiveMesh Raw,Old,New;AdaptivePlan RP,OP,NP;PhysicalGroundRelief::Stats RM,OM,NM;ForestHummocks::Stats OH,NH;PhysicalMeso::Stats OMes,NMes;MesoHummockComposition::Stats OC,NC;
 Check(BuildStudioAdaptive(Field,Raw,RP,StudioAdaptiveTriangleBudget,&RM,nullptr,nullptr,nullptr,&Historical,false),"exact same underlying shared physical source without soil landforms");
 Check(BuildStudioAdaptive(Field,Old,OP,StudioAdaptiveTriangleBudget,&OM,&Src,&OMes,&OH,&Historical,true,&OC),"current art exact shared terrain");
 Check(BuildStudioAdaptive(Field,New,NP,StudioAdaptiveTriangleBudget,&NM,&Src,&NMes,&NH,&Historical,true,&NC,true),"alternate dense soil mantle plus authentic source-relative meso");
 Check(Raw.Indices()==Old.Indices()&&Old.Indices()==New.Indices()&&RP.Cell==OP.Cell&&OP.Cell==NP.Cell,"identical adaptive topology, no LOD/popping or new collision owner");
 Check(NH.MantleFeatures>OH.Features&&NH.MeadowFeatures==OH.MeadowFeatures&&NH.MeadowGlobal.Admitted==OH.MeadowGlobal.Admitted&&NH.MeadowNamed.Admitted==OH.MeadowNamed.Admitted,"denser alternate forest soil body roster and original authored meadow sources");
 Check(NH.MaxAddedGrade<=.3402&&NH.MaxChangedFaceGrade<=.5502&&NH.MaxRiseM<=.32002&&NH.MaxCutM<=.18002&&NC.MaxTotalAddedGrade<=.5202&&NC.MaxFinalGrade<=.5502,"exact bounded walkable actual source triangle gradients");
 const auto &A=Raw.Vertices(),&B=Old.Vertices(),&C=New.Vertices();Check(A.size()==B.size()&&B.size()==C.size(),"exact vertex roster");
 std::size_t changed=0,protectedFaces=0;for(std::size_t K=0;K<A.size();++K){const auto& X=A[K];const auto& Y=B[K];const auto& Z=C[K];Check(X.X8==Y.X8&&Y.X8==Z.X8&&X.Y8==Y.Y8&&Y.Y8==Z.Y8&&X.WaterM==Y.WaterM&&Y.WaterM==Z.WaterM&&X.DrainageM==Y.DrainageM&&Y.DrainageM==Z.DrainageM&&X.Channel==Y.Channel&&Y.Channel==Z.Channel,"identical physical signed XY/water/drainage identity");changed+=std::abs(double(Y.HeightM)-Z.HeightM)>.001;}
 const auto& ids=Raw.Indices();for(std::size_t k=0;k<ids.size();k+=3){bool protect=false;for(unsigned j=0;j<3;++j){const auto& v=A[ids[k+j]];protect|=v.Channel||double(v.HeightM)-v.WaterM<2.5||v.DrainageM<10.f;}if(protect){++protectedFaces;for(unsigned j=0;j<3;++j)Check(A[ids[k+j]].HeightM==B[ids[k+j]].HeightM&&B[ids[k+j]].HeightM==C[ids[k+j]].HeightM,"actual protected wet and dry water margin vertices unchanged");}}
 const auto WA=BuildWaterMesh(Old,true),WB=BuildWaterMesh(New,true);Check(WA.Indices==WB.Indices&&WA.SourceFaces==WB.SourceFaces&&WA.Faces==WB.Faces&&WA.AreaM2==WB.AreaM2&&WA.Vertices.size()==WB.Vertices.size(),"exact physical connected water roster");
 for(std::size_t i=0;i<WA.Vertices.size();++i){const auto& X=WA.Vertices[i];const auto& Y=WB.Vertices[i];Check(X.X==Y.X&&X.Y==Y.Y&&X.Z==Y.Z&&X.Depth==Y.Depth&&X.NX==Y.NX&&X.NY==Y.NY&&X.NZ==Y.NZ,"exact actual water vertex payload");}
 // Independent whole-domain physical dry, sheltered soil census. Fixed metre-scale
 // signed samples compare to the same physical macro/relief mesh, not rendered texture.
 std::size_t eligible=0,old10=0,new10=0,oldRange=0,newRange=0;double oldRms=0.,newRms=0.;std::array<std::size_t,4> quadrants{};
 for(int Y=-254;Y<=254;Y+=2)for(int X=-254;X<=254;X+=2){const auto q=Raw.Query(X+.37,Y+.61);if(!ForestHummocks::Dry(q))continue;auto h=Sample(Raw,X+.37,Y+.61);if(!Field.ClassifySurface(h,X+.37,Y+.61)||h.CanopyPotential<.34||h.Exposure>.7||h.RockPotential>.65||h.Moisture<.15)continue;const auto a=Old.Query(X+.37,Y+.61),b=New.Query(X+.37,Y+.61);Check(a.Valid&&b.Valid,"actual underlying candidate sample");++eligible;const double oldZ=a.HeightM-q.HeightM,newZ=b.HeightM-q.HeightM;old10+=std::abs(oldZ)>=.10;new10+=std::abs(newZ)>=.10;oldRms+=oldZ*oldZ;newRms+=newZ*newZ;if(std::abs(newZ)>=.10)++quadrants[unsigned(X>=0)+2u*unsigned(Y>=0)];
  // Local **relative** relief over 2m, separate from broad hillside grade.
  double minOld=oldZ,maxOld=oldZ,minNew=newZ,maxNew=newZ;for(const auto& d:std::array<std::array<double,2>,4>{{{{1.,0.}},{{-1.,0.}},{{0.,1.}},{{0.,-1.}}}}){const double px=X+.37+d[0],py=Y+.61+d[1];const auto r=Raw.Query(px,py),o=Old.Query(px,py),n=New.Query(px,py);if(!r.Valid||!o.Valid||!n.Valid)continue;minOld=std::min(minOld,o.HeightM-r.HeightM);maxOld=std::max(maxOld,o.HeightM-r.HeightM);minNew=std::min(minNew,n.HeightM-r.HeightM);maxNew=std::max(maxNew,n.HeightM-r.HeightM);}oldRange+=maxOld-minOld>=.10;newRange+=maxNew-minNew>=.10;
 }
 const auto Source=[&](double X,double Y){return Sample(New,X,Y);};const auto walk=Rosewater::FindWalk(Field.GetRosewaterLayout(),Source);Check(walk.Found&&walk.MeadowFound,"real physically traversable candidate approach/grove/bank and meadow still exist");
 std::printf("FOREST_SOIL_MANTLE seed=%llx old_features=%zu mantle_features=%zu meadow_features=%zu eligible=%zu old10=%zu new10=%zu old_span10=%zu new_span10=%zu old_rms=%.6f new_rms=%.6f changed_vertices=%zu protected_faces=%zu quadrant_positive=%zu,%zu,%zu,%zu water_faces=%u max_slope=%.6f source_only=1\n",(unsigned long long)Seed,OH.Features,NH.MantleFeatures,NH.MeadowFeatures,eligible,old10,new10,oldRange,newRange,std::sqrt(oldRms/double(std::max<std::size_t>(1,eligible))),std::sqrt(newRms/double(std::max<std::size_t>(1,eligible))),changed,protectedFaces,quadrants[0],quadrants[1],quadrants[2],quadrants[3],WA.Faces,NC.MaxFinalGrade);std::fflush(stdout);
 Check(eligible>=1000&&new10>=old10+eligible/20&&newRange>=oldRange+eligible/20&&changed>=10000&&protectedFaces>0&&std::count_if(quadrants.begin(),quadrants.end(),[](std::size_t q){return q>0;})>=3,"meaningful distributed 10cm actual geometry improvement over current art, not just density count");
}
int main(int argc,char** argv){
 Check(argc==2,"exact prior private raw height");std::ifstream f(argv[1],std::ios::binary);Check(bool(f),"raw height opened");std::vector<unsigned char> Bytes((std::istreambuf_iterator<char>(f)),{});Check(Bytes.size()==4u*3u*128u*128u*2u,"exact source sidecar size");
 PhysicalMeso::Sources Src;const std::array<std::array<double,3>,3> P{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};
 std::vector<std::uint16_t> V(128*128);for(unsigned K=0;K<3;++K){std::size_t i=std::size_t(K)*3*128*128*2;for(auto& Q:V){Q=std::uint16_t(Bytes[i])|(std::uint16_t(Bytes[i+1])<<8);i+=2;}Check(Src.Maps[K].Set(P[K][0],P[K][1],P[K][2],V.data()),"same actual filtered field");}
 Check(Src.Valid(),"exact raw source closure");Test(UINT64_C(0x48414e414d493031),Src);Test(UINT64_C(0x48414e414d493032),Src);std::puts("ACTUAL_FOREST_SOIL_MANTLE_PASS_NO_NATIVE");
}
