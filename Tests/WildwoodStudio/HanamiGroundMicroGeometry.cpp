#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiGroundMicroGeometry.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiShoreBankMorphology.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedHydraulicAnchors.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
using namespace WildwoodStudio;
static void Check(bool ok,const char* msg){if(!ok){std::fprintf(stderr,"FAIL %s\n",msg);std::exit(1);}}
static TerrainSample Physical(const AdaptiveMesh& M,const TerrainField& F,double X,double Y){
 const auto q=M.Query(X,Y);TerrainSample s;if(!q.Valid)return s;auto f=F.SampleMesh(X,Y,1.);
 s.Valid=true;s.HeightM=q.HeightM;s.WaterSurfaceM=q.WaterM;s.WaterDepthM=q.DepthM;s.Wet=q.Wet;s.Channel=q.Channel;s.Pond=f.Valid&&f.Pond&&q.Wet;
 s.NormalX=q.NX;s.NormalY=q.NY;s.NormalZ=q.NZ;s.Slope=q.NZ>0.?std::hypot(q.NX,q.NY)/q.NZ:1.e9;s.DrainageDistanceM=q.DrainageM;
 Check(F.ClassifySurface(s,X,Y),"actual canonical source habitat");return s;
}
static void Test(std::uint64_t Seed,const PhysicalMeso::Sources& Src){
 TerrainRecipe R;R.Seed=Seed;R.Version=RosewaterTerrainVersion;R.HalfExtentM=256.;R.CellM=4.;R.ReliefM=84.;R.MicroReliefM=.42;R.FineReliefM=.055;
 TerrainField historical,field;Check(historical.Build(R),"historical terrain");R.ContinuousDryValley=R.NaturalInletBanks=R.NaturalDryLandforms=true;Check(field.Build(R),"exact V9 field");
 AdaptiveMesh m;AdaptivePlan p;PhysicalGroundRelief::Stats relief;PhysicalMeso::Stats meso;ForestHummocks::Stats hummock;MesoHummockComposition::Stats composed;
 Check(BuildStudioAdaptive(field,m,p,StudioAdaptiveTriangleBudget,&relief,&Src,&meso,&hummock,&historical,true,&composed,true),"exact V9 Art physical terrain baseline");
 const auto old=m;const auto oldCount=old.Vertices().size(),oldFaces=old.Indices().size()/3;const auto wet=BuildWaterMesh(old,true);
 AdaptiveMesh::MicroStats stats;Check(HanamiGroundMicroGeometry::Apply(m,Src,Seed,stats),"source signed microgeometry actual application");
 const auto after=BuildWaterMesh(m,true);
 Check(ShoreBankMorphology::SameWet(wet,after),"exact wet vertex/depth/normal/index AND original source face identities");
 Check(m.Vertices().size()==oldCount+stats.Refined&&m.Indices().size()/3==oldFaces+2*stats.Refined,"one inserted interior vertex and exactly two additional faces each");
 Check(m.Vertices().size()<=1200000&&m.Indices().size()/3<=2300000,"shared canonical mesh absolute cap");
 std::size_t originalEdges=0;
 for(std::size_t k=0;k<oldCount;++k){auto a=old.Vertices()[k];const auto& b=m.Vertices()[k];
  Check(a.X8==b.X8&&a.Y8==b.Y8&&a.HeightM==b.HeightM&&a.WaterM==b.WaterM,"all original physical vertices and boundary edge heights immutable");}
 for(std::size_t k=0;k<oldFaces;++k){
  const auto* a=old.Indices().data()+3*k;const auto* b=m.Indices().data()+3*k;
  Check(a[0]==b[0]&&a[1]==b[1]&&(a[2]==b[2]||b[2]>=oldCount),"old source face index and first exact edge retained");
  originalEdges+=a[2]!=b[2];
 }
 Check(originalEdges==stats.Refined,"every changed parent face traceable");
 // Directly prove both appended sibling collision-query faces exist. Test
 // full old edge heights, actual inserted points, and final face normals.
 std::size_t extraContacts=0,newPointContacts=0;double maximumEdgeError=0.;
 for(std::size_t k=oldCount;k<m.Vertices().size();++k){
  const auto& v=m.Vertices()[k];const auto q=m.Query(m.X(v),m.Y(v));double cap;
  Check(q.Valid&&!q.Wet&&std::abs(q.HeightM-v.HeightM)<=.00002&&m.SurfaceCellCeiling(m.X(v),m.Y(v),cap)&&cap+.00001>=v.HeightM,"actual refined vertex query and conservative ceiling");
  ++newPointContacts;
 }
 for(std::size_t k=oldFaces*3;k<m.Indices().size();k+=3){
  const auto& a=m.Vertices()[m.Indices()[k]],&b=m.Vertices()[m.Indices()[k+1]],&c=m.Vertices()[m.Indices()[k+2]];
  const double x=(m.X(a)+m.X(b)+m.X(c))/3.,y=(m.Y(a)+m.Y(b)+m.Y(c))/3.,z=(double(a.HeightM)+b.HeightM+c.HeightM)/3.;
  const auto q=m.Query(x,y);Check(q.Valid&&q.Face==k/3&&!q.Wet&&std::abs(q.HeightM-z)<.00002&&std::hypot(q.NX,q.NY)/q.NZ<=.5502,"actual appended physical triangle query/grade");
  ++extraContacts;
  const double ex=.5*(m.X(a)+m.X(b)),ey=.5*(m.Y(a)+m.Y(b));
  const auto O=old.Query(ex,ey),N=m.Query(ex,ey);Check(O.Valid&&N.Valid,"original edge query");maximumEdgeError=std::max(maximumEdgeError,std::abs(O.HeightM-N.HeightM));
 }
 const auto read=[&](double x,double y){return m.Query(x,y);};
 const auto walk=Rosewater::FindWalk(field.GetRosewaterLayout(),[&](double x,double y){return Physical(m,field,x,y);});
 const auto base=Rosewater::FindWalk(field.GetRosewaterLayout(),[&](double x,double y){return Physical(old,field,x,y);});
 const bool route=walk.Found&&walk.MeadowFound&&base.Found&&base.MeadowFound&&MappedHydraulicAnchors::OutletConnected(field.GetRosewaterLayout(),read)&&MappedHydraulicAnchors::Shore(field.GetRosewaterLayout(),read)&&MappedHydraulicAnchors::Outlet(field.GetRosewaterLayout(),read);
 std::printf("ACTUAL_GROUND_MICRO_SOURCE seed=%llx candidates=%zu refined=%zu risen=%zu cut=%zu above2mm=%zu above5mm=%zu area_m2=%.6f max_relief_m=%.6f rms_m=%.6f added_grade=%.6f final_grade=%.6f positive_tiles=%zu quadrants=%zu,%zu,%zu,%zu extra_face_contacts=%zu new_point_contacts=%zu old_edge_error_m=%.9f route=%d wet_exact=1 source_faces_exact=1 native=0\n",(unsigned long long)Seed,stats.Candidates,stats.Refined,stats.Raised,stats.Lowered,stats.Above2mm,stats.Above5mm,stats.AreaM2,stats.MaximumM,stats.RmsM,stats.MaximumAddedGrade,stats.MaximumFinalGrade,stats.PositiveTiles,stats.Quadrants[0],stats.Quadrants[1],stats.Quadrants[2],stats.Quadrants[3],extraContacts,newPointContacts,maximumEdgeError,int(route));std::fflush(stdout);
 Check(route&&maximumEdgeError<.00002&&extraContacts==2*stats.Refined&&newPointContacts==stats.Refined,"original edge and actual exact all new physical faces/route");
 Check(stats.Refined>=2000&&stats.Raised>=100&&stats.Lowered>=100&&stats.Above2mm>=300&&stats.MaximumM>=.005&&stats.MaximumM<=.0221&&stats.AreaM2>=500.&&stats.PositiveTiles>=50&&std::all_of(stats.Quadrants.begin(),stats.Quadrants.end(),[](auto n){return n>=100;}),"meaningful scattered actual source detail across world not nominal micro");
}
int main(int argc,char** argv){
 Check(argc==2,"exact private source height input");std::ifstream f(argv[1],std::ios::binary);Check(bool(f),"actual relative source data");
 std::vector<unsigned char> data((std::istreambuf_iterator<char>(f)),{});Check(data.size()==4u*3u*128u*128u*2u,"exact source size");
 PhysicalMeso::Sources src;const std::array<std::array<double,3>,3> P{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};std::vector<std::uint16_t> v(128*128);
 for(unsigned k=0;k<3;++k){std::size_t i=std::size_t(k)*3*128*128*2;for(auto& q:v){q=std::uint16_t(data[i])|(std::uint16_t(data[i+1])<<8);i+=2;}Check(src.Maps[k].Set(P[k][0],P[k][1],P[k][2],v.data()),"exact prior relative height source");}
 Check(src.Valid(),"source valid");Test(UINT64_C(0x48414e414d493031),src);Test(UINT64_C(0x48414e414d493032),src);
 std::puts("ACTUAL_GROUND_MICROGEOMETRY_SHARED_SOURCE_PASS_NO_NATIVE_OR_OPTICAL");
}
