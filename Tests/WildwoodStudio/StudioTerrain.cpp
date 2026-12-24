#include "../../Source/UnwrittenLands/WildwoodStudio/StudioTerrain.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
using namespace WildwoodStudio;
void Check(bool ok,const char* text){if(!ok){std::fprintf(stderr,"FAIL %s\n",text);std::exit(1);}}
bool near(double a,double b,double eps=1.e-9){return std::abs(a-b)<=eps;}
int main(){
    TerrainRecipe r;r.Seed=92461;r.HalfExtentM=256.;r.CellM=4.;r.ChannelThresholdM2=1600.;
    TerrainField a,b,c;Check(a.Build(r)&&b.Build(r),"build deterministic bounded terrain");
    auto other=r;other.Seed++;Check(c.Build(other),"alternate seed valid");
    const auto w=a.Width(),count=a.Nodes().size();Check(w==129&&count==w*w,"coarse grid shape");
    double dryArea=0.,outflow=0.,maxFlow=0.,minHeight=1.e9,maxHeight=-1.e9;std::size_t channels=0,ponds=0,changed=0;
    std::vector<unsigned char> ranks(count,0);
    for(std::size_t i=0;i<count;++i){
        const auto n=a.Nodes()[i],m=b.Nodes()[i];
        Check(n.RawHeightM==m.RawHeightM&&n.FilledHeightM==m.FilledHeightM&&n.FlowAreaM2==m.FlowAreaM2&&n.Receiver==m.Receiver&&n.DrainRank==m.DrainRank&&n.DrainageDistanceM==m.DrainageDistanceM,"same seed exact field identity");
        if(n.RawHeightM!=c.Nodes()[i].RawHeightM)++changed;
        Check(std::isfinite(n.RawHeightM)&&std::isfinite(n.FilledHeightM)&&n.FilledHeightM>=n.RawHeightM&&n.DrainageDistanceM>=0.,"finite drainage field");
        Check(n.DrainRank<count&&!ranks[n.DrainRank],"unique acyclic flood ordering");ranks[n.DrainRank]=1;
        const bool boundary=i%w==0||i%w==w-1||i/w==0||i/w==w-1;
        if(n.RawHeightM>r.SeaLevelM)dryArea+=r.CellM*r.CellM;
        if(boundary){Check(n.Receiver==NoReceiver&&n.RawHeightM<r.SeaLevelM,"finite coastal outlet");outflow+=n.FlowAreaM2;}
        else {
            Check(n.Receiver<count,"interior drains");const auto p=a.Nodes()[n.Receiver];
            Check(p.DrainRank<n.DrainRank&&p.FilledHeightM<=n.FilledHeightM+1.e-10&&p.FlowAreaM2>=n.FlowAreaM2,"acyclic downhill or flat filled route and conserved accumulation");
            const auto dx=std::abs(static_cast<int>(i%w)-static_cast<int>(n.Receiver%w)),dy=std::abs(static_cast<int>(i/w)-static_cast<int>(n.Receiver/w));
            Check(dx<=1&&dy<=1&&(dx||dy),"neighbor connectivity");
            if(n.Channel&&p.Channel&&!p.Pond)Check(p.WaterSurfaceM<=n.WaterSurfaceM+1.e-9,"downstream channel surface not uphill");
        }
        if(n.Channel){++channels;Check(n.FlowAreaM2>=r.ChannelThresholdM2&&n.ChannelWidthM>=.65&&n.ChannelWidthM<=3.6&&n.ChannelDepthM>=.38&&n.ChannelDepthM<=2.2,"bounded physical creek dimensions");}
        if(n.Pond){++ponds;Check(n.PondDepthM>.18&&n.WaterSurfaceM>=n.FilledHeightM,"retained depression water level");}
        maxFlow=std::max(maxFlow,n.FlowAreaM2);minHeight=std::min(minHeight,n.RawHeightM);maxHeight=std::max(maxHeight,n.RawHeightM);
    }
    Check(changed>count/2,"new seed changes broad geography");Check(near(dryArea,outflow,1.e-6),"all contributing area reaches boundary exactly once");
    Check(channels>30&&maxFlow>r.ChannelThresholdM2*8.&&maxHeight-minHeight>35.,"landform, channel network and relief are meaningful");
    std::printf("grid %zux%zu drainage channels %zu ponds %zu relief %.2fm dry area %.0fm2 conserved at %.0fm2 maximum basin %.0fm2\n",w,w,channels,ponds,maxHeight-minHeight,dryArea,outflow,maxFlow);
    std::size_t wet=0,dry=0,micro=0,highCanopy=0,open=0,moist=0,arid=0,rootedChannel=0;double moistFerns=0.,aridFerns=0.,minMicro=1.,maxMicro=-1.;
    // Deterministic spatial probes independently distributed across the full
    // footprint, including seam positions without a camera-dependent seed.
    for(int k=0;k<6000;++k){
        const double x=Lerp(-r.HalfExtentM,r.HalfExtentM,Hash(r.Seed,k,0,401)),y=Lerp(-r.HalfExtentM,r.HalfExtentM,Hash(r.Seed,k,1,411));
        const auto q=a.Sample(x,y),same=b.Sample(x,y),mesh=a.SampleMesh(x,y,1.);
        Check(q.Valid&&same.Valid&&mesh.Valid&&q.HeightM==same.HeightM&&q.CanopyPotential==same.CanopyPotential,"position sample identity independent of query order");
        Check(std::isfinite(q.HeightM)&&std::isfinite(q.Slope)&&near(q.NormalX*q.NormalX+q.NormalY*q.NormalY+q.NormalZ*q.NormalZ,1.,1.e-10),"finite unit surface normal");
        Check(near(mesh.NormalX*mesh.NormalX+mesh.NormalY*mesh.NormalY+mesh.NormalZ*mesh.NormalZ,1.,1.e-10),"mesh plane unit normal");
        for(double v:{q.Moisture,q.Exposure,q.CanopyPotential,q.FernPotential,q.RockPotential})Check(v>=0.&&v<=1.,"bounded habitat fields");
        Check(q.WaterDepthM>=0.&&near(q.WaterDepthM,std::max(0.,q.WaterSurfaceM-q.HeightM)),"water derived from actual terrain height");
        if(q.Wet){++wet;Check(q.CanopyPotential==0.&&q.FernPotential==0.,"no ordinary woodland placement underwater");}
        else {++dry;if(q.CanopyPotential>.6)++highCanopy;if(q.CanopyPotential<.36)++open;
            if(q.Moisture>.68){++moist;moistFerns+=q.FernPotential;}if(q.Moisture<.42){++arid;aridFerns+=q.FernPotential;}}
        if(std::abs(q.MicroHeightM)>.08)++micro;
        minMicro=std::min(minMicro,q.MicroHeightM);maxMicro=std::max(maxMicro,q.MicroHeightM);
        // Exact native triangle sample and independent triangle calculation.
        const double x0=std::floor(x+r.HalfExtentM)-r.HalfExtentM,y0=std::floor(y+r.HalfExtentM)-r.HalfExtentM,fx=x-x0,fy=y-y0;
        const double z00=a.Height(x0,y0),z10=a.Height(x0+1.,y0),z01=a.Height(x0,y0+1.),z11=a.Height(x0+1.,y0+1.);
        const double want=fy<=fx?z00+(z10-z00)*fx+(z11-z10)*fy:z00+(z11-z01)*fx+(z01-z00)*fy;
        Check(near(mesh.HeightM,want,1.e-10),"placement agrees with exact mesh triangle");
    }
    for(std::size_t i=0;i<count;++i){if(!a.Nodes()[i].Channel)continue;const auto q=a.Sample(double(i%w)*r.CellM-r.HalfExtentM,double(i/w)*r.CellM-r.HalfExtentM);if(q.Channel&&q.WaterDepthM>.06)++rootedChannel;}
    Check(rootedChannel>channels*3/4,"channels physically wet along routed bed");
    Check(wet>150&&dry>3000&&micro>250&&maxMicro-minMicro>.20,"wet/dry terrain and visible physical microtopography");
    Check(highCanopy>200&&open>100&&moist>30&&arid>30&&moistFerns/double(moist)>aridFerns/double(arid)+.10,"varied forest and moisture-sensitive fern habitat");
    std::printf("6000 probes wet %zu dry %zu visible relief %zu [%.3f,%.3f]m dense canopy %zu open/rocky %zu moist ferns %.3f dry ferns %.3f actual routed wet nodes %zu\n",wet,dry,micro,minMicro,maxMicro,highCanopy,open,moistFerns/double(moist),aridFerns/double(arid),rootedChannel);
    for(int x=-192;x<=192;x+=64)for(int y=-192;y<=192;y+=64){
        const auto l=a.Sample(double(x)-1.e-5,double(y)),right=a.Sample(double(x)+1.e-5,double(y));
        Check(std::abs(l.HeightM-right.HeightM)<.001,"shared tile seam continuous ground");
        Check(near(a.SampleMesh(double(x),double(y),1.).HeightM,a.Height(double(x),double(y)),1.e-10),"exact shared mesh vertex");
    }
    // Fine coarse-grid support: segment search radius grows when cell size
    // falls below the maximum channel width. No hidden tile ownership change.
    TerrainRecipe fine=r;fine.HalfExtentM=128.;fine.CellM=1.;fine.ChannelThresholdM2=500.;TerrainField fineField;Check(fineField.Build(fine),"fine drainage grid supported");
    for(int x=-100;x<=100;x+=5)for(int y=-100;y<=100;y+=5){const auto l=fineField.Sample(double(x)-1.e-5,double(y)),rr=fineField.Sample(double(x)+1.e-5,double(y));Check(std::abs(l.HeightM-rr.HeightM)<.001,"fine-grid shared creek segment seam");}
    // Exact independent native Studio default seed and recipe. Require a real
    // dry, gentle, contiguous collision-triangle spawn near the region center.
    TerrainRecipe studio;studio.HalfExtentM=256.;studio.CellM=4.;TerrainField native;
    Check(native.Build(studio),"exact native Studio generation");
    for(double meshCell:{1.,2.}){
        std::size_t suitable=0;double bestDistance=1.e9,bestX=0.,bestY=0.;TerrainSample best;
        for(int x=-96;x<=96;x+=4)for(int y=-96;y<=96;y+=4){
            const double radius=std::hypot(double(x),double(y));if(radius>96.)continue;
            const auto q=native.SampleMesh(double(x),double(y),meshCell);
            if(!q.Valid||q.Wet||q.HeightM<=2.||q.DrainageDistanceM<5.||q.NormalZ<.92)continue;
            bool adjacent=true;for(const auto delta:std::array<std::array<int,2>,4>{{{{1,0}},{{-1,0}},{{0,1}},{{0,-1}}}}){
                const auto n=native.SampleMesh(double(x+delta[0]),double(y+delta[1]),meshCell);
                if(!n.Valid||n.Wet||n.NormalZ<.90||std::abs(n.HeightM-q.HeightM)>.45){adjacent=false;break;}}
            if(!adjacent)continue;++suitable;
            if(radius<bestDistance){bestDistance=radius;bestX=double(x);bestY=double(y);best=q;}
        }
        Check(suitable>20&&bestDistance<=96.,"exact native seed has robust dry gentle spawn candidates within radius 96");
        std::printf("Native Studio default seed mesh %.1fm: %zu safe spawn candidates, nearest %.1fm at (%.1f,%.1f), height %.2fm normalZ %.3f drainage %.2fm\n",meshCell,suitable,bestDistance,bestX,bestY,best.HeightM,best.NormalZ,best.DrainageDistanceM);
    }    Check(!a.Sample(std::numeric_limits<double>::quiet_NaN(),0.).Valid&&!a.Sample(300.,0.).Valid&&!a.SampleMesh(0.,0.,.9).Valid,"reject invalid sample or mesh recipe");
    auto invalid=r;invalid.CellM=0.;Check(!a.Build(invalid)&&a.Width()==w&&a.Sample(0.,0.).HeightM==b.Sample(0.,0.).HeightM,"invalid recipe preserves good field");
    Check(near(RootShoulderM(0.,2.,.4),.4)&&RootShoulderM(1.,2.,.4)>0.&&RootShoulderM(2.,2.,.4)==0.&&RootShoulderM(0.,-1.,.4)==0.,"bounded local root contact shoulder");
    std::puts("PASS independent deterministic terrain, directed drainage, habitat and exact native triangle-sample model");
}