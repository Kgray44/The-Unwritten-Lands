#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiWholeFloorGeometry.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
using namespace WildwoodStudio;
using namespace WholeFloorGeometry;
static void Check(bool x,const char* m){if(!x){std::fprintf(stderr,"FAIL %s\\n",m);std::exit(1);}}
static Sources Read(const char* path){
    Sources s;std::ifstream f(path,std::ios::binary);Check(bool(f),"actual sealed source input");
    const std::array<std::array<double,4>,4> m{{{{2.1,.45513,.59144,.006}},{{3.001,11511./65535.,49126./65535.,.006}},{{.45,.30230,.58364,.0025}},{{1.4,.17046,.57534,.002}}}};
    for(unsigned k=0;k<4;++k){auto& a=s.Maps[k];a.TileMetres=m[k][0];a.P10=m[k][1];a.P90=m[k][2];a.AuthoredAmplitudeM=m[k][3];
        for(auto& v:a.Filtered)for(int i=0;i<HeightSide*HeightSide;++i){unsigned char lo=0,hi=0;f.read(reinterpret_cast<char*>(&lo),1);f.read(reinterpret_cast<char*>(&hi),1);Check(bool(f),"all source rows");v.push_back(std::uint16_t(lo)|(std::uint16_t(hi)<<8));}}
    Check(f.peek()==EOF&&s.Valid(),"exact source array size");return s;
}
static void CheckPatch(const Patch& p){
    Check(p.Complete&&p.MaxRise<=MaxRiseM+.000001&&p.MaxSupportResidual<=.0015&&p.I.size()%3==0,"actual bounded surface");
    for(auto i:p.I)Check(i<p.V.size()&&Dry(p.V[i].Habitat)&&p.V[i].RiseM>=MinClearM,"every emitted root-safe vertex");
}
int main(int argc,char** argv){
    Check(argc==2,"actual source input argument");auto s=Read(argv[1]);
    const auto plane=[](double x,double y){Seat h;h.Valid=true;h.HeightM=10.+.08*x-.04*y;h.NormalZ=.99;h.Moisture=.55;h.Canopy=.45;h.Exposure=.6;return h;};
    const auto near=Build({-1,0},2,s,plane),far=Build({0,0},0,s,plane);
    CheckPatch(near);CheckPatch(far);
    Check(near.I.size()>far.I.size()&&std::abs(near.EnvelopeM2-16.)<1.e-8&&std::abs(far.EnvelopeM2-16.)<1.e-8,"whole planar tiles covered at both LODs");
    std::map<double,double> edgeA,edgeB;
    for(const auto& v:near.V)if(v.X==0.)edgeA[v.Y]=v.Z;
    for(const auto& v:far.V)if(v.X==0.)edgeB[v.Y]=v.Z;
    Check(edgeA==edgeB&&edgeA.size()==33,"exact shared negative-coordinate edge at mismatched LOD");
    const auto wet=[&](double x,double y){auto h=plane(x,y);if(x>=1.5){h.Wet=true;h.DepthM=.1;}return h;};
    const auto shore=Build({0,0},1,s,wet);CheckPatch(shore);
    Check(shore.EnvelopeM2>0.&&shore.EnvelopeM2<8.&&shore.RejectedFaces>0,"actual wet region rejected");
    auto open=plane(0.,0.);open.Canopy=.05;open.Exposure=.85;open.MappedRegion=1.;open.MappedGrass=1.;
    const double soil=Rise(s,open,2,.5,.37,.94);s.GrassMaterialAdmitted=true;
    Check(std::abs(soil-Rise(s,open,2,.5,.37,.94))>.00001,"actual Grass001 data changes only optional green role");s.GrassMaterialAdmitted=false;
    const auto green=GreenWeights(open,.37,.94);Check(green[3]>.60&&std::abs(green[0]+green[1]+green[2]+green[3]-1.)<1.e-12,"exact mapped open grass gate and normalized geometry");
    auto forest=open;forest.Canopy=1.;Check(GreenWeights(forest,.37,.94)[3]==0.,"shade grass zero");
    TerrainRecipe spec;spec.Version=RosewaterTerrainVersion;spec.Seed=UINT64_C(0x48414e414d493031);spec.HalfExtentM=256.;spec.CellM=4.;
    TerrainField field;AdaptiveMesh mesh;AdaptivePlan plan;PhysicalGroundRelief::Stats physical;
    Check(field.Build(spec)&&BuildStudioAdaptive(field,mesh,plan,StudioAdaptiveTriangleBudget,&physical),"actual primary shared physical relief terrain");
    const auto sample=[&](double x,double y){const auto q=mesh.Query(x,y);Seat h;h.Valid=q.Valid;h.Wet=q.Wet;h.Channel=q.Channel;h.HeightM=q.HeightM;h.NormalZ=q.NZ;h.Moisture=q.Moisture;h.Canopy=q.Canopy;h.Rock=q.Rock;h.Exposure=q.Exposure;h.DepthM=q.DepthM;return h;};
    const auto focus=TileAt(field.GetRosewaterLayout().Approach.X,field.GetRosewaterLayout().Approach.Y);
    std::size_t faces=0;double area=0.,maximum=0.,eligible=0.;unsigned rejected=0;
    for(int y=-2;y<=2;++y)for(int x=-2;x<=2;++x){const Key k{focus.X+x,focus.Y+y};const auto p=Build(k,Tier(k,focus),s,sample);CheckPatch(p);
        faces+=p.I.size()/3;area+=p.EnvelopeM2;maximum=std::max(maximum,p.MaxRise);rejected+=p.RejectedFaces;
        for(int iy=0;iy<Grid;++iy)for(int ix=0;ix<Grid;++ix)if(Dry(sample(double(k.X)*TileM+(ix+.5)*CellM,double(k.Y)*TileM+(iy+.5)*CellM)))eligible+=CellM*CellM;}
    Check(eligible>0.&&area>=.85*eligible,"whole resident dry area coverage target");
    Check(faces>5000&&faces<=FaceCap&&area>100.&&maximum>.002,"actual whole dry resident ground, bounded faces");
    std::printf("WHOLE_FLOOR actual_source_roles=4 native_grass_admitted=0 physical_base_max=%.6f tiles=25 faces=%zu covered_m2=%.6f eligible_m2=%.6f max_rise_m=%.6f rejected=%u seam_vertices=%zu\\n",physical.MaximumM,faces,area,eligible,maximum,rejected,edgeA.size());
    std::puts("PASS source-only true microgeometry; actual registered native renderer and perf remain pending");
}
