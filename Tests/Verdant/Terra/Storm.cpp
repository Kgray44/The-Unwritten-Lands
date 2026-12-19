#include "Verdant/Terra/Storm.h"
#include "CragProof.h"
namespace S=V::Storm;

// A lower cut can hide behind the foreground lip. Check the line to
// each surface independently, at every true terrain edge crossing.
static bool Contact(const V::World& w,double x,double y,int k)
{
    const double z=w.At(x,y)->ElevationM+1.72;
    const double tx=V::X(k),ty=V::Y(k),tz=.01*w.HeightCm(k);
    for (const auto& path:{std::pair{x,tx},std::pair{y,ty},std::pair{x+y,tx+ty}})
    {
        const auto [lo,hi]=std::minmax(path.first,path.second);
        for(double line=4.*(1.+std::floor(lo*.25));line<hi;line+=4.)
        {
            const double t=(line-path.first)/(path.second-path.first);
            if (t<1.e-9 || t>=1.-1.e-9) continue;
            const auto p=w.At(Coast::Mix(x,tx,t),Coast::Mix(y,ty,t));
            if (!p || p->ChannelM<36. || p->ElevationM+.00001>=Coast::Mix(z,tz,t)) return false;
        }
    }
    return true;
}

// Conservative sphere including asymmetric mesh extents about the sunk
// pivot. Vegetation and actual renderer visibility remain separate.
static bool RocksClear(const V::World& w,double x,double y,double z,int k,double target)
{
    const auto height=[&](int i){return w.HeightCm(i);};
    const double dx=V::X(k)-x,dy=V::Y(k)-y,dz=target-z;
    const int col=int(std::floor(x/5.5)),row=int(std::floor(y/5.5));
    for(int i=col-4;i<=col+4;++i)
    for(int j=row-4;j<=row+4;++j)
    {
        Coast::StoneSite s;
        if(!Coast::BoulderAt(w.Field,i,j,true,height,s) || !V::BoulderSupported(8,s,height)) continue;
        const double u=s.X-x,v=s.Y-y,h=.01*s.GroundCm-.15*s.Scale-z;
        const double t=std::clamp((dx*u+dy*v+dz*h)/(dx*dx+dy*dy+dz*dz),0.,1.);
        const double r=std::hypot(1.125*s.Scale,.911*s.ScaleY,.972*s.ScaleZ);
        if (std::hypot(u-t*dx,v-t*dy,h-t*dz)<r+.1 || std::hypot(u,v)<r+.44) return false;
    }
    return true;
}

// Compare an actual storm ridge at a dry eye shared with Till. Require
// clearance on both surfaces, independent of the target's change in height.
static void Profile(const V::World& a,const V::World& w,const S::Survey& s,bool fill)
{
    int best=0,target=0;
    double x=0.,y=0.,z=0.;
    for (int k=0;k<V::Count;++k)
    {
        const int delta=w.Nodes[k].Cm-a.Nodes[k].Cm;
        if ((fill?delta:-delta)<36 || (fill && s.Laid[k].Depth()<30)) continue;
        int score=0;
        for(int j=-2;j<=2;++j)
        for(int i=-2;i<=2;++i)
        {
            const int q=k+i+V::Width*j;
            score+=std::abs(w.Nodes[q].Cm-a.Nodes[q].Cm);
        }
        if (best>=score) continue;
        for(int i=0;i<24;++i)
        {
            const double ang=i*std::numbers::pi/12.;
            const double u=V::X(k)+12.*std::cos(ang),v=V::Y(k)+12.*std::sin(ang);
            const auto p=a.At(u,v),q=w.At(u,v);
            if (!p || !q || p->ElevationM!=q->ElevationM || p->ElevationM<2.1 ||
                p->NormalZ<.92 || q->NormalZ<.92 || !Contact(a,u,v,k) || !Contact(w,u,v,k)) continue;
            const double eye=p->ElevationM+1.72;
            const double middle=.005*(a.HeightCm(k)+w.HeightCm(k));
            if(!RocksClear(w,u,v,eye,k,.01*w.HeightCm(k)) || !RocksClear(a,u,v,eye,k,.01*a.HeightCm(k)) ||
                !RocksClear(w,u,v,eye,k,middle) || !RocksClear(a,u,v,eye,k,middle)) continue;
            best=score;
            target=k;
            x=u;y=v;z=p->ElevationM+1.72;
            break;
        }
    }
    assert(best>0);
    std::printf("%s eye %.6f %.6f %.6f toward %d %d z %.2f -> %.2f\n",
        fill?"berm":"bay",x,y,z,V::X(target),V::Y(target),a.HeightCm(target)*.01,w.HeightCm(target)*.01);
}

static void Shelter()
{
    // A one-node crest directly on the oblique X+Y diagonal can hide
    // behind two low endpoints. It must still shadow this entire ray.
    V::World flat;
    flat.Nodes.resize(V::Count);
    const int origin=V::Index(128,128);
    for (auto& node:flat.Nodes) node.Cm=-100;
    const auto level=[&](int x,int y,int cm){flat.Nodes[origin+x+V::Width*y].Cm=cm;};
    level(0,0,200);
    level(1,0,200);level(0,1,200);
    assert(S::Beach::WaterRun(flat,origin,2,2)==1.);
    level(1,0,340);
    assert(S::Beach::WaterRun(flat,origin,2,2)==0.);
    level(1,0,265);level(0,1,265);
    assert(S::Beach::WaterRun(flat,origin,2,2)==1.);
    level(1,0,266);
    assert(S::Beach::WaterRun(flat,origin,2,2)==0.);
    level(-2,0,160);
    assert(S::Beach::WaterRun(flat,origin,-2,0)==0.);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Shelter();
    const Coast::Field f{204,512.,84.};
    S::Survey layers;
    const auto base=V::Till::Generate(f);
    const auto platform=V::Shore::Generate(f);
    const auto start=Clock::now();
    const auto w=S::Generate(f,&layers);
    const double ms=Elapsed(start);
    assert(!S::Matches(f,8,0x5453010du,0x4ca3861fu));
    assert(S::Matches(f,8,w.Producer,w.Digest) && !S::Matches(f,7,w.Producer,w.Digest));
    assert(!S::Generate({205,512.,84.}).Valid() && !S::Generate({204,256.,84.}).Valid());
    assert(w.Nodes==S::Generate(f).Nodes && !layers.At(platform,1.,0.) && !layers.At(w,512.,0.));
    assert(Waterline(base)==Waterline(w) && layers.Cut>0 && layers.Berm>layers.Cut/2);
    TerrainCheck::River original(base),trial(w);
    auto& r=trial.Course;
    auto& q=trial.Budget;
    const auto guard=Clock::now();
    const auto proof=S::Inspect(f,8,w,r,q);
    const double check=Elapsed(guard);
    assert(proof && proof->MaxFluxErrorM3s<.0001 && !S::Inspect(f,8,base,r,q));
    auto bad=q;
    bad.Gains[171]*=1.05;
    assert(!S::Inspect(f,8,w,r,bad));
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest);
    const auto walk=Approach(w,r,proof->Route,grid);
    assert(walk.Clear() && walk.Starts>=7);
    original.Stock(base);trial.Stock(w);
    TerrainCheck::CompareCreek(original,trial);
    Profile(base,w,layers,true);
    Profile(base,w,layers,false);
    S::Bed total;
    int fill=0,cut=0,visible=0,mixed=0,ridges=0,net=0,large=0,uv=0;
    int up=0,down=0;
    int zmin=10000;
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=base.Nodes[k];
        const auto& b=w.Nodes[k];
        assert(a.CoastM==b.CoastM && a.ChannelM==b.ChannelM);
        const auto& grain=layers.Laid[k];
        total.Cobble+=grain.Cobble;total.Shingle+=grain.Shingle;total.Sand+=grain.Sand;
        if(grain.Depth()>0)
        {
            assert(b.Cm-platform.Nodes[k].Cm==grain.Depth());
            assert(std::abs(b.TalusM-platform.Nodes[k].TalusM-.01*(grain.Cobble+grain.Shingle))<.00001);
            mixed+=int(grain.Cobble>0)+int(grain.Shingle>0)+int(grain.Sand>0)>1;
            ridges+=grain.Depth()>35;
            const auto sample=*layers.At(w,V::X(k),V::Y(k));
            assert(std::abs(sample.CobbleM+sample.ShingleM+sample.SandM-.01*grain.Depth())<1.e-8);
        }
        const int cm=b.Cm-a.Cm;
        if (!cm) continue;
        assert(b.Cm>130 && b.ChannelM>64. && a.Cm>130 && b.Receiver>=0 && w.HeightCm(b.Receiver)<b.Cm);
        for(int d:V::Crags::Rockfall::Edges)
        {
            assert(base.HeightCm(k+d)>130 && w.HeightCm(k+d)>130);
            zmin=std::min(zmin,w.Nodes[k+d].Cm);
        }
        assert(std::abs(.01*cm-(b.SedimentM-a.SedimentM-b.ScourM+a.ScourM))<.00001);
        net+=cm;fill+=cm>0;cut+=cm<0;large+=std::abs(cm)>=50;
        up=std::max(up,cm);down=std::min(down,cm);
        visible+=b.Cm<450;
        const auto before=Verdant::Aesthetica::Watershed(*base.MaterialAt(V::X(k),V::Y(k)));
        const auto after=Verdant::Aesthetica::Watershed(*w.MaterialAt(V::X(k),V::Y(k)));
        uv+=std::abs(after.Deposit-before.Deposit)>.1;
    }
    assert(net==0 && total.Cobble==layers.Source.Cobble && total.Shingle==layers.Source.Shingle &&
        total.Sand==layers.Source.Sand && total.Depth()==layers.Cut);
    std::printf("terrain=%08x ms=%.3f fit=%.3f proof=%.3f min=%.2f gap=%.4f\n",
        w.Digest,ms,trial.FitMs,check,zmin*.01,walk.Forward);
    std::printf("cut %d fill %d low %d >.5m %d range %d..%d mixed %d crest %d UV %d\n",
        cut,fill,visible,large,down,up,mixed,ridges,uv);
    std::printf("m3 cobble=%.2f shingle=%.2f sand=%.2f berm=%.2f\n",
        .16*total.Cobble,.16*total.Shingle,.16*total.Sand,.16*layers.Berm);
    int count=0,removed=0,added=0;
    const auto stone=[](const V::World& v,int i,int j)
    {
        Coast::StoneSite s;
        const auto z=[&](int k){return v.HeightCm(k);};
        return Coast::BoulderAt(v.Field,i,j,true,z,s) && V::BoulderSupported(8,s,z);
    };
    for(int i=-93;i<93;++i)
    for(int j=-93;j<93;++j)
    {
        const bool a=stone(base,i,j),b=stone(w,i,j);
        count+=b;removed+=a&&!b;added+=b&&!a;
    }
    std::printf("supported=%d changed=+%d -%d\n",count,added,removed);
    assert(mixed>=200 && ridges>=150 && uv>=900 && large>=250);
    Fields(w);Seams(w);
    std::puts("PASS storm shore");
}
