#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
using namespace WildwoodStudio;
static void Check(bool ok,const char* m){if(!ok){std::fprintf(stderr,"FAIL %s\n",m);std::exit(1);}}
int main(int argc,char** argv){
    Check(argc==2,"exact private previously sealed raw height");
    std::ifstream f(argv[1],std::ios::binary);Check(bool(f),"raw height open");
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)),{});Check(bytes.size()==4u*3u*128u*128u*2u,"exact sidecar size");
    PhysicalMeso::Sources src;
    const std::array<std::array<double,3>,3> p{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};
    std::vector<std::uint16_t> v(128*128);
    for(unsigned k=0;k<3;++k){std::size_t i=std::size_t(k)*3*128*128*2;for(auto& q:v){q=std::uint16_t(bytes[i])|(std::uint16_t(bytes[i+1])<<8);i+=2;}Check(src.Maps[k].Set(p[k][0],p[k][1],p[k][2],v.data()),"same actual filtered field");}
    Check(src.Valid(),"actual source closure");
    for(unsigned t=0;t<3;++t)for(unsigned k=0;k<3;++k)Check(std::abs(src.Maps[k].At(t,-.137,.281)-src.Maps[k].At(t,-.137+src.Maps[k].Tile,.281))<1e-12,"periodic negative world seam");
    TerrainRecipe spec;spec.Version=RosewaterTerrainVersion;spec.Seed=UINT64_C(0x48414e414d493031);spec.HalfExtentM=256.;spec.CellM=4.;
    TerrainField field;AdaptiveMesh macro,meso;AdaptivePlan a,b;PhysicalGroundRelief::Stats base,trial;PhysicalMeso::Stats stats;
    Check(field.Build(spec)&&BuildStudioAdaptive(field,macro,a,StudioAdaptiveTriangleBudget,&base)&&BuildStudioAdaptive(field,meso,b,StudioAdaptiveTriangleBudget,&trial,&src,&stats),"actual primary physical shared terrain");
    Check(a.Cell==b.Cell&&macro.Indices()==meso.Indices()&&macro.Vertices().size()==meso.Vertices().size(),"same exact world topology/budget");
    Check(base.MaximumM==trial.MaximumM&&base.Raised==trial.Raised&&base.RmsM==trial.RmsM,"macro exactly unchanged before source meso");
    const auto& x=macro.Vertices();const auto& y=meso.Vertices();const auto& idx=macro.Indices();
    std::size_t raised=0,cm1=0,cm2=0,wet=0;double max=0.,rms=0.;
    for(std::size_t k=0;k<x.size();++k){const auto& A=x[k];const auto& B=y[k];
        const double z=double(B.HeightM)-A.HeightM;Check(A.X8==B.X8&&A.Y8==B.Y8&&A.WaterM==B.WaterM&&A.DrainageM==B.DrainageM&&A.Channel==B.Channel&&z>=0.&&z<=.04002,"actual same hydrology/seat mesh bounded delta");
        raised+=z>.0001;cm1+=z>=.01;cm2+=z>=.02;max=std::max(max,z);rms+=z*z;
    }
    for(std::size_t k=0;k<idx.size();k+=3){bool protectedFace=false;for(unsigned j=0;j<3;++j){const auto& q=x[idx[k+j]];protectedFace|=q.Channel||double(q.HeightM)-q.WaterM<2.5||q.DrainageM<10.f;}
        if(protectedFace){++wet;for(unsigned j=0;j<3;++j)Check(x[idx[k+j]].HeightM==y[idx[k+j]].HeightM,"protected face exact");}}
    Check(wet&&raised==stats.Raised&&cm1==stats.OneCm&&cm2==stats.TwoCm&&max==stats.Maximum&&std::abs(std::sqrt(rms/double(x.size()))-stats.Rms)<1e-12&&stats.AddedGrade<=.1002,"actual quantized shared mesh receipt");
    const auto wa=BuildWaterMesh(macro,true),wb=BuildWaterMesh(meso,true);
    Check(wa.Faces==wb.Faces&&wa.AreaM2==wb.AreaM2&&wa.Indices==wb.Indices&&wa.SourceFaces==wb.SourceFaces,"exact protected water");
    std::printf("PHYSICAL_MESO actual_height_source=1 vertices=%zu raised=%zu one_cm=%zu two_cm=%zu max_m=%.6f rms_m=%.6f edge_grade=%.6f protected_faces=%zu\n",x.size(),raised,cm1,cm2,max,stats.Rms,stats.AddedGrade,wet);
    Check(cm1>0&&max>=.01,"genuine world source supports centimetre additional relief");
}
