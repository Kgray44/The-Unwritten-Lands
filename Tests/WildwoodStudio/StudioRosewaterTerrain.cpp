#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRapids.h"
#include <cstdio>
#include <cstdlib>
#include <string_view>
using namespace WildwoodStudio;
void Check(bool value,const char* message){if(!value){std::fprintf(stderr,"FAIL %s\n",message);std::exit(1);}}
bool Near(double a,double b,double tolerance=1.e-6){return std::abs(a-b)<=tolerance;}
void Validate(std::uint64_t seed,bool full){
    TerrainRecipe recipe;recipe.Seed=seed;recipe.Version=RosewaterTerrainVersion;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;
    TerrainField field,same;Check(field.Build(recipe)&&same.Build(recipe),"shared Rosewater terrain recipe");
    const auto& l=field.GetRosewaterLayout();Check(l.Valid&&Near(l.Stage,same.GetRosewaterLayout().Stage),"deterministic authored region");
    double input=0.,output=0.;unsigned ponds=0,channels=0;const auto width=field.Width();
    std::vector<bool> ranks(field.Nodes().size());
    for(std::size_t i=0;i<field.Nodes().size();++i){
        const auto& n=field.Nodes()[i];const auto& m=same.Nodes()[i];
        Check(n.RawHeightM==m.RawHeightM&&n.WaterSurfaceM==m.WaterSurfaceM&&n.Receiver==m.Receiver&&n.FlowAreaM2==m.FlowAreaM2,"deterministic physical terrain and shared drainage");
        Check(n.DrainRank<ranks.size()&&!ranks[n.DrainRank],"acyclic drainage ranks");ranks[n.DrainRank]=true;
        if(n.RawHeightM>recipe.SeaLevelM)input+=recipe.CellM*recipe.CellM;
        if(n.Pond)++ponds;
        if(n.Channel)++channels;
        if(n.Receiver==NoReceiver){Check(i%width==0||i%width==width-1||i/width==0||i/width==width-1,"boundary-only receivers");output+=n.FlowAreaM2;}
        else{const auto& r=field.Nodes()[n.Receiver];Check(r.DrainRank<n.DrainRank&&r.FlowAreaM2>=n.FlowAreaM2,"downstream shared accumulation");
            Check(std::abs(int(i%width)-int(n.Receiver%width))<=1&&std::abs(int(i/width)-int(n.Receiver/width))<=1,"receiver adjacent");}
    }
    Check(Near(input,output)&&ponds>300&&channels>60,"catchment conservation and meaningful wet extent");
    const auto lake=field.SampleMesh(l.LakeCenter.X,l.LakeCenter.Y,1.);
    const auto island=field.SampleMesh(l.IslandCrown.X,l.IslandCrown.Y,1.);
    Check(lake.Wet&&lake.Pond&&lake.WaterDepthM>6.&&Near(lake.WaterSurfaceM,l.Stage),"real deep flat stage lake");
    Check(!island.Wet&&island.HeightM>l.Stage+2.8&&island.CanopyPotential<=.28,"dry island crown and sparse habitat");
    for(unsigned i=0;i<16;++i){const double angle=2.*3.141592653589793*double(i)/16.;const auto p=l.World(l.IX+1.35*l.IRX*std::cos(angle),l.IY+1.35*l.IRY*std::sin(angle));
        const auto q=field.SampleMesh(p.X,p.Y,1.);Check(q.Wet&&q.Pond&&q.WaterDepthM>.2&&Near(q.WaterSurfaceM,l.Stage),"actual water surrounds the dry island");}
    double last=l.Stage;unsigned steep=0;
    for(double y=.30*l.E;y<=.72*l.E;y+=.5){const auto p=l.World(Rosewater::CenterX(l,y),y);const auto q=field.Sample(p.X,p.Y);
        Check(q.Valid&&q.Wet&&q.Channel&&q.WaterDepthM>.2&&q.WaterSurfaceM>=last-1.e-5,"connected wetted rising inlet");
        if(q.Slope>.70)++steep;last=q.WaterSurfaceM;}
    Check(steep>=6&&Near(l.FallsTop.Z-l.FallsFoot.Z,10.),"real supported steep waterfall reach");
    last=l.Stage;
    for(double y=-.30*l.E;y>=-.97*l.E;y-=.5){const auto p=l.World(Rosewater::CenterX(l,y),y);const auto q=field.Sample(p.X,p.Y);
        Check(q.Valid&&q.Wet&&q.Channel&&q.WaterDepthM>.2&&q.WaterSurfaceM<=last+1.e-5,"connected descending outlet");last=q.WaterSurfaceM;}
    Check(last<=recipe.SeaLevelM+.03,"outlet reaches coastal datum");
    const auto walk=Rosewater::FindWalk(l,[&](double x,double y){return field.SampleMesh(x,y,1.);});
    Check(walk.Found&&walk.MeadowFound,"actual regular mesh reversible dry land walk and meadow");
    const auto approach=field.SampleMesh(walk.Approach.X,walk.Approach.Y,1.),meadow=field.SampleMesh(walk.Meadow.X,walk.Meadow.Y,1.);
    Check(approach.CanopyPotential>meadow.CanopyPotential+.35&&meadow.Exposure>approach.Exposure+.25,"shared distinct approach and meadow habitats");
    std::printf("ROSEWATER seed=%llx rotation=%u stage=%.3f depth=%.3f island=%.3f pond_nodes=%u channel_nodes=%u area=%.0f route=(%.2f,%.2f) -> (%.2f,%.2f) -> (%.2f,%.2f) steep_samples=%u\n",
        static_cast<unsigned long long>(seed),l.Quarter,l.Stage,lake.WaterDepthM,island.HeightM,ponds,channels,input,walk.Approach.X,walk.Approach.Y,walk.Grove.X,walk.Grove.Y,walk.Bank.X,walk.Bank.Y,steep);std::fflush(stdout);
    if(!full)return;
    AdaptiveMesh mesh;AdaptivePlan plan;Check(BuildStudioAdaptive(field,mesh,plan),"same shared full adaptive terrain");
    const auto water=BuildWaterMesh(mesh,true);const auto rapids=SeparateRapids(field,mesh,water);
    Check(water.Faces>1000&&water.AreaM2>7000.,"actual clipped world lake and coastline water geometry");
    double maximumContactResidual=0.;
    for(const auto& v:water.Vertices){const auto q=mesh.Query(v.X,v.Y);Check(q.Valid,"clipped water inside physical terrain");
        maximumContactResidual=std::max(maximumContactResidual,std::abs((v.Z-q.HeightM)-v.Depth));}
    Check(maximumContactResidual<.002,"actual terrain and exact clipped water agree");
    const auto actualWalk=Rosewater::FindWalk(l,[&](double x,double y){
        const auto m=mesh.Query(x,y);auto q=field.SurfaceSample(x,y);q.Valid=m.Valid;q.HeightM=m.HeightM;q.WaterSurfaceM=m.WaterM;q.WaterDepthM=m.DepthM;q.Wet=m.Wet;q.Channel=q.Channel&&m.Wet;q.Pond=q.Pond&&m.Wet;q.NormalZ=m.NZ;q.Slope=std::hypot(m.NX,m.NY)/m.NZ;return q;});
    std::printf("ROSEWATER FULL mesh=%zu faces=%zu water=%u area=%.3f steep=%.3f dry_walk=%d rapids=%u edge=%u unsupported=%u unsupported_steep=%.6f max_rapid_width=%.3f contact_residual=%.8f\n",mesh.Vertices().size(),mesh.Indices().size()/3,water.Faces,water.AreaM2,water.SteepAreaM2,int(actualWalk.Found),rapids.RapidFaceCount,rapids.RapidEdgeFaceCount,rapids.UnsupportedFaceCount,rapids.UnsupportedSteepAreaM2,rapids.MaxRapidActualWidthM,maximumContactResidual);std::fflush(stdout);
    Check(actualWalk.Found&&actualWalk.MeadowFound,"actual adaptive physical connected walk");
    Check(rapids.Faces.size()==water.Faces&&rapids.RapidFaceCount>0&&rapids.UnsupportedSteepAreaM2<=.01,"whole-domain supported steep water and no unsupported sheet");
}
int main(int argc,char** argv){
    const bool full=argc==2&&std::string_view(argv[1])=="--full-mesh";
    Validate(UINT64_C(0x48414e414d493031),full);
    Validate(UINT64_C(0x48414e414d493032),full);
    TerrainRecipe ordinary;TerrainField old;Check(old.Build(ordinary)&&!old.GetRosewaterLayout().Valid,"ordinary terrain unchanged by default selection");
    ordinary.Version=RosewaterTerrainVersion;ordinary.HalfExtentM=128.;Check(!old.Build(ordinary)&&!old.GetRosewaterLayout().Valid,"invalid authored region preserves existing terrain");
    std::puts("PASS shared authored Rosewater terrain, deterministic drainage, actual source wet/dry, habitat and walking (not native visual or solved flow)");
}
