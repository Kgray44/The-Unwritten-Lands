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

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{204,512.,84.};
    S::Survey layers;
    const auto base=V::Till::Generate(f);
    const auto platform=V::Shore::Generate(f);
    const auto start=Clock::now();
    const auto w=S::Generate(f,&layers);
    const double ms=Elapsed(start);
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
    Fields(w);Seams(w);
    std::puts("PASS storm shore");
}
