#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include <cstdio>
#include <cstdlib>
using namespace WildwoodStudio;
namespace H=ForestHummocks;
static void Check(bool q,const char* m){if(!q){std::fprintf(stderr,"FAIL %s\\n",m);std::exit(1);}}
static void Test(std::uint64_t seed){
    TerrainRecipe r;r.Seed=seed;r.Version=RosewaterTerrainVersion;r.HalfExtentM=256.;r.CellM=4.;r.FineReliefM=.055;
    TerrainField field;Check(field.Build(r),"actual Rosewater source terrain");
    AdaptiveMesh control,trial;AdaptivePlan a,b;PhysicalGroundRelief::Stats base1,base2;H::Stats s;
    Check(BuildStudioAdaptive(field,control,a,StudioAdaptiveTriangleBudget,&base1),"exact actual macro-only control");
    Check(BuildStudioAdaptive(field,trial,b,StudioAdaptiveTriangleBudget,&base2,nullptr,nullptr,&s),"exact actual macro plus signed forest features");
    Check(a.Cell==b.Cell&&a.Triangles==b.Triangles&&a.Triangles<=StudioAdaptiveTriangleBudget&&control.Indices()==trial.Indices()&&control.Vertices().size()==trial.Vertices().size(),"unchanged shared adaptive physical topology");
    Check(base1.Raised==base2.Raised&&base1.MaximumM==base2.MaximumM&&base1.RmsM==base2.RmsM,"exact same previous macro relief");
    const auto& x=control.Vertices();const auto& y=trial.Vertices();const auto& ids=control.Indices();
    std::size_t raised=0,lowered=0,ten=0,five=0;double maxRise=0.,maxCut=0.,rms=0.;
    for(std::size_t k=0;k<x.size();++k){
        const auto& p=x[k];const auto& q=y[k];const double dz=double(q.HeightM)-p.HeightM;
        Check(p.X8==q.X8&&p.Y8==q.Y8&&p.WaterM==q.WaterM&&p.DrainageM==q.DrainageM&&p.Channel==q.Channel,"same exact XY and hydraulic stage nodes");
        Check(dz>=-H::MaxCut-.00002&&dz<=H::MaxRise+.00002&&std::abs(std::sqrt(double(q.NX)*q.NX+double(q.NY)*q.NY+double(q.NZ)*q.NZ)-1.)<.00001,"actual signed float displacement and final normals");
        raised+=dz>.0001;lowered+=dz<-.0001;ten+=dz>=.10;five+=dz<=-.05;rms+=dz*dz;maxRise=std::max(maxRise,dz);maxCut=std::max(maxCut,-dz);
    }
    Check(raised==s.Raised&&lowered==s.Lowered&&ten==s.AboveTenCm&&five==s.BelowFiveCm&&maxRise==s.MaxRiseM&&maxCut==s.MaxCutM&&std::abs(std::sqrt(rms/double(x.size()))-s.RmsM)<1e-12,"exact final geometry accounting");
    Check(s.Features>=100&&ten>=1000&&five>=1000&&maxRise>=.16&&maxCut>=.08,"meaningful real decimetre mounds and hollows, not microscopic veneer");
    std::size_t protectedFaces=0,changedFaces=0;double worst=0.,worstAdded=0.;
    for(std::size_t k=0;k<ids.size();k+=3){
        const auto i=ids[k],j=ids[k+1],l=ids[k+2];bool protect=false;
        for(auto n:{i,j,l}){const auto& p=x[n];protect|=p.Channel||double(p.HeightM)-p.WaterM<2.5||p.DrainageM<10.f;}
        const auto old=H::FaceGrade(control,x[i],x[j],x[l],x[i].HeightM,x[j].HeightM,x[l].HeightM);
        protect|=old.Magnitude()>.38;
        if(protect){++protectedFaces;for(auto n:{i,j,l})Check(x[n].HeightM==y[n].HeightM,"whole unsafe face unchanged, steep or hydraulic");}
        if(x[i].HeightM==y[i].HeightM&&x[j].HeightM==y[j].HeightM&&x[l].HeightM==y[l].HeightM)continue;
        ++changedFaces;const auto actual=H::FaceGrade(trial,y[i],y[j],y[l],y[i].HeightM,y[j].HeightM,y[l].HeightM);
        worst=std::max(worst,actual.Magnitude());worstAdded=std::max(worstAdded,std::hypot(actual.X-old.X,actual.Y-old.Y));
    }
    Check(protectedFaces==s.ProtectedFaces&&changedFaces>10000&&worst<=H::MaxTraversableGrade+.0002&&worstAdded<=H::MaxAddedFaceGrade+.0002,"exact true face gradient limits");
    const auto wa=BuildWaterMesh(control,true),wb=BuildWaterMesh(trial,true);
    Check(wa.Faces==wb.Faces&&wa.AreaM2==wb.AreaM2&&wa.Indices==wb.Indices&&wa.SourceFaces==wb.SourceFaces&&wa.Vertices.size()==wb.Vertices.size(),"exact unchanged clipped water faces");
    for(std::size_t k=0;k<wa.Vertices.size();++k){const auto& p=wa.Vertices[k];const auto& q=wb.Vertices[k];
      Check(p.X==q.X&&p.Y==q.Y&&p.Z==q.Z&&p.Depth==q.Depth&&p.NX==q.NX&&p.NY==q.NY&&p.NZ==q.NZ,"actual clipped water geometry unchanged");}
    const auto RouteSample=[&](double X,double Y){auto h=field.SurfaceSample(X,Y);const auto q=trial.Query(X,Y);h.Valid=q.Valid;h.HeightM=q.HeightM;h.WaterSurfaceM=q.WaterM;h.WaterDepthM=q.DepthM;h.Wet=q.Wet;h.Channel=h.Channel&&q.Wet;h.Pond=h.Pond&&q.Wet;h.NormalZ=q.NZ;h.Slope=std::hypot(q.NX,q.NY)/q.NZ;return h;};
    const auto walk=Rosewater::FindWalk(field.GetRosewaterLayout(),RouteSample);
    Check(walk.Found&&walk.MeadowFound,"actual new collision face walk exists");
    const auto island=field.GetRosewaterLayout().IslandCrown;const auto dry=trial.Query(island.X,island.Y);
    Check(dry.Valid&&!dry.Wet&&dry.HeightM>field.GetRosewaterLayout().Stage+2.8,"dry island retained");
    unsigned nearMeaningful=0;
    for(const auto& p:{walk.Approach,walk.Grove,walk.Bank,walk.WetReach,walk.Meadow}){
        double lo=0.,hi=0.;unsigned samples=0;
        for(int dy=-10;dy<=10;++dy)for(int dx=-10;dx<=10;++dx){if(dx*dx+dy*dy>100)continue;const double X=p.X+.5*dx,Y=p.Y+.5*dy;const auto u=control.Query(X,Y),v2=trial.Query(X,Y);if(!u.Valid||!v2.Valid)continue;const double dz=v2.HeightM-u.HeightM;lo=std::min(lo,dz);hi=std::max(hi,dz);++samples;}
        nearMeaningful+=unsigned(samples>0&&hi-lo>=.10);
        std::printf("FOREST_HUMMOCK_ROUTE_LOCAL x=%.3f y=%.3f min_delta_m=%.6f max_delta_m=%.6f samples=%u\\n",p.X,p.Y,lo,hi,samples);
    }
    std::printf("FOREST_HUMMOCK_SOURCE seed=%llx features=%zu raised=%zu lowered=%zu ten_cm=%zu five_cm_cut=%zu max_rise=%.6f max_cut=%.6f rms=%.6f max_added_grade=%.6f max_final_grade=%.6f protected_faces=%zu changed_faces=%zu lod_change=%zu,%zu,%zu net_signed_volume_m3=%.6f near_meaningful=%u water_faces=%u native=0\\n",static_cast<unsigned long long>(seed),s.Features,raised,lowered,ten,five,maxRise,maxCut,s.RmsM,worstAdded,worst,protectedFaces,changedFaces,s.ChangedByLargestEdge[0],s.ChangedByLargestEdge[1],s.ChangedByLargestEdge[2],s.SignedVolumeM3,nearMeaningful,wa.Faces);
    Check(nearMeaningful>=2,"visible-scale geometry within 5m of genuine multiple route sites");
}
int main(){Test(UINT64_C(0x48414e414d493031));Test(UINT64_C(0x48414e414d493032));std::puts("PASS signed shared physical forest geometry, native collision and visual still pending");}
