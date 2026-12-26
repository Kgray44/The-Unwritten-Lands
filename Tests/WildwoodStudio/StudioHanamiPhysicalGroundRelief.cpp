#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include <cstdio>
#include <cstdlib>
using namespace WildwoodStudio;
static void Check(bool q,const char* text){if(!q){std::fprintf(stderr,"FAIL %s\\n",text);std::exit(1);}}
static void Test(std::uint64_t seed)
{
    TerrainRecipe r;r.Seed=seed;r.Version=RosewaterTerrainVersion;r.HalfExtentM=256.;r.CellM=4.;r.FineReliefM=.055;
    TerrainField f;Check(f.Build(r),"real Rosewater field");
    AdaptiveMesh control,trial;AdaptivePlan a,b;PhysicalGroundRelief::Stats stats;
    Check(BuildStudioAdaptive(f,control,a)&&BuildStudioAdaptive(f,trial,b,StudioAdaptiveTriangleBudget,&stats),"ordinary and genuine changed terrain");
    Check(a.Cell==b.Cell&&control.Indices()==trial.Indices()&&control.Vertices().size()==trial.Vertices().size(),"exact adaptive topology and stable XY");
    std::size_t raised=0;double maxDelta=0.,sum=0.;const auto& x=control.Vertices();const auto& y=trial.Vertices();const auto& i=control.Indices();
    for(std::size_t k=0;k<x.size();++k){
        const auto& p=x[k];const auto& q=y[k];const double delta=double(q.HeightM)-p.HeightM;
        Check(p.X8==q.X8&&p.Y8==q.Y8&&p.WaterM==q.WaterM&&p.DrainageM==q.DrainageM&&p.Channel==q.Channel,"same XY/hydrology nodes");
        Check(delta>=0.&&delta<=.18002&&std::abs(std::sqrt(double(q.NX)*q.NX+double(q.NY)*q.NY+double(q.NZ)*q.NZ)-1.)<.00001,"bounded actual height and real normals");
        raised+=delta>.0001;maxDelta=std::max(maxDelta,delta);sum+=delta*delta;
    }
    Check(raised==stats.Raised&&maxDelta==stats.MaximumM&&maxDelta>.08&&stats.RmsM>.005,"nontrivial actual physical relief");
    Check(std::abs(std::sqrt(sum/double(x.size()))-stats.RmsM)<1e-12,"actual RMS");
    double maxGrade=0.;std::size_t protectedFaces=0;
    for(std::size_t k=0;k<i.size();k+=3){
        bool wet=false;
        for(unsigned j=0;j<3;++j){const auto& p=x[i[k+j]];wet|=p.Channel||double(p.HeightM)-p.WaterM<2.5||p.DrainageM<10.f;}
        if(wet){++protectedFaces;for(unsigned j=0;j<3;++j)Check(x[i[k+j]].HeightM==y[i[k+j]].HeightM,"all protected face heights bit exact");}
        for(unsigned j=0;j<3;++j){
            const auto p=i[k+j],q=i[k+(j+1)%3];
            const double step=std::hypot(control.X(x[p])-control.X(x[q]),control.Y(x[p])-control.Y(x[q]));
            maxGrade=std::max(maxGrade,std::abs((double(y[p].HeightM)-x[p].HeightM)-(double(y[q].HeightM)-x[q].HeightM))/step);
        }
    }
    Check(maxGrade<=.1802&&maxGrade==stats.AddedGrade&&protectedFaces>0,"actual added edge grade");
    const auto wa=BuildWaterMesh(control,true),wb=BuildWaterMesh(trial,true);
    Check(wa.Faces==wb.Faces&&wa.AreaM2==wb.AreaM2&&wa.Indices==wb.Indices&&wa.SourceFaces==wb.SourceFaces&&wa.Vertices.size()==wb.Vertices.size(),"water faces exactly unchanged");
    for(std::size_t k=0;k<wa.Vertices.size();++k){
        const auto& p=wa.Vertices[k];const auto& q=wb.Vertices[k];
        Check(p.X==q.X&&p.Y==q.Y&&p.Z==q.Z&&p.Depth==q.Depth&&p.NX==q.NX&&p.NY==q.NY&&p.NZ==q.NZ,"actual clipped water vertices exact");
    }
    const auto walk=Rosewater::FindWalk(f.GetRosewaterLayout(),[&](double X,double Y){
        auto h=f.SurfaceSample(X,Y);const auto q=trial.Query(X,Y);h.Valid=q.Valid;h.HeightM=q.HeightM;h.WaterSurfaceM=q.WaterM;h.WaterDepthM=q.DepthM;h.Wet=q.Wet;h.Channel=h.Channel&&q.Wet;h.Pond=h.Pond&&q.Wet;h.NormalZ=q.NZ;h.Slope=std::hypot(q.NX,q.NY)/q.NZ;return h;
    });
    Check(walk.Found&&walk.MeadowFound,"actual new collision triangle analytical walk remains possible");
    const auto island=f.GetRosewaterLayout().IslandCrown;const auto dry=trial.Query(island.X,island.Y);
    Check(dry.Valid&&!dry.Wet&&dry.HeightM>f.GetRosewaterLayout().Stage+2.8,"island stays dry");
    std::printf("PHYSICAL_GROUND seed=%llx raised=%zu vertices=%zu faces=%zu max_m=%.6f rms_m=%.6f edge_grade=%.6f protected_faces=%zu same_water_faces=%u route=1 island=1\\n",static_cast<unsigned long long>(seed),raised,x.size(),i.size()/3,maxDelta,stats.RmsM,maxGrade,protectedFaces,wa.Faces);
}
int main(){Test(UINT64_C(0x48414e414d493031));Test(UINT64_C(0x48414e414d493032));std::puts("PASS true physical terrain vertices and water identity; native collision and visual review pending");}
