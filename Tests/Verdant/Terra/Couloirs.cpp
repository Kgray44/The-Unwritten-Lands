#include "Verdant/Terra/Couloirs.h"
#include "CragProof.h"

namespace C=V::Couloirs;
static void Budget(const V::World& before,const V::World& after,const C::Ledger& book)
{
    assert(book.CutCm>0 && book.FanCm>0 && book.ExportCm>0 &&
        book.CutCm==book.FanCm+book.ExportCm && book.Outlets>0);
    int cut=0,fill=0,change=0,major=0,wall=0;
    double low=0.,high=0.;
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=before.Nodes[k];
        const auto& b=after.Nodes[k];
        const int cm=b.Cm-a.Cm;
        assert(a.ChannelM==b.ChannelM && a.CoastM==b.CoastM);
        if (a.Cm<=0 || a.ChannelM<26. || a.CoastM<12. ||
            (V::X(k)>=-16 && V::X(k)<=68 && std::abs(V::Y(k))<=12)) assert(cm==0);
        if(cm==0) continue;
        assert(b.Cm>0 && b.Receiver>=0 && b.Cm>after.HeightCm(b.Receiver));
        assert(std::abs(.01*cm-(b.SedimentM-a.SedimentM-b.ScourM+a.ScourM))<.00001);
        ++change;
        cut-=std::min(cm,0);fill+=std::max(cm,0);
        if(V::X(k)>=52 && V::X(k)<=100 && V::Y(k)>=12 && V::Y(k)<=44)
        {
            ++wall;
            major+=cm<=-100;
        }
        low=std::min(low,.01*cm);high=std::max(high,.01*cm);
    }
    std::printf("cuts=%d fans=%d exported=%d outlets=%d net=%d changed=%d wall=%d major=%d min/max=%.2f/%.2f\n",
        book.CutCm,book.FanCm,book.ExportCm,book.Outlets,cut-fill,change,wall,major,low,high);
    assert(cut-fill==book.ExportCm && major>=15 && wall>=70 && low>=-3.4);
}
// Independently project the full gradient into the six incident sectors.
// Check right-angle faces and the 45-degree sectors at their other corners.
static double Descent(const V::World& w,int k)
{
    double steepest=0.;
    constexpr int row=V::Width;
    constexpr int ring[]={1,row,row-1,-1,-row,1-row,1};
    for (int i=0;i<6;++i)
    {
        const int a=k+ring[i],b=k+ring[i+1];
        const double ax=V::X(a)-V::X(k),ay=V::Y(a)-V::Y(k),az=.01*(w.HeightCm(k)-w.HeightCm(a));
        const double bx=V::X(b)-V::X(k),by=V::Y(b)-V::Y(k),bz=.01*(w.HeightCm(k)-w.HeightCm(b));
        const double det=ax*by-bx*ay;
        assert(det>0.);
        const double gx=(az*by-bz*ay)/det,gy=(bz*ax-az*bx)/det;
        steepest=std::max(steepest,az/std::hypot(ax,ay));
        if (ax*gy>=ay*gx && gx*by>=gy*bx) steepest=std::max(steepest,std::hypot(gx,gy));
    }
    return steepest;
}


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

static void Face(const V::World& before,const V::World& after,double x)
{
    const double z=before.At(x,0.)->ElevationM+1.72;
    assert(z==after.At(x,0.)->ElevationM+1.72);
    int hits=0,strong=0;
    double total=0.,most=0.;
    int best=0;
    for (int i=52;i<=100;i+=4)
    for (int j=12;j<=44;j+=4)
    {
        const int k=V::Index(128+i/4,128+j/4);
        const double scale=640./(i-x);
        if (j*scale>=640. || std::max(std::abs(before.HeightCm(k)*.01-z),
            std::abs(after.HeightCm(k)*.01-z))*scale>=360.) continue;
        if (!Contact(before,x,0.,k) || !Contact(after,x,0.,k)) continue;
        const double pixels=scale*.01*std::abs(before.HeightCm(k)-after.HeightCm(k));
        total+=pixels;
        ++hits;
        strong+=pixels>=10.;
        if (pixels>most) {best=k;most=pixels;}
    }
    assert(hits>0 && strong>0);
    std::printf("terrain-only eye %.1f/%.3f hits=%d strong=%d mean/max=%.2f/%.2f px at %d %d\n",
        x,z,hits,strong,total/hits,most,V::X(best),V::Y(best));
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{204,512.,84.};
    const auto base=V::Drumlins::Generate(f);
    const auto prior=V::Till::Generate(f);
    const auto start=Clock::now();
    C::Ledger ledger;
    const auto w=C::Generate(f,&ledger);
    const double ms=Elapsed(start);
    std::printf("digest=%08x\n",w.Digest);
    assert(C::Matches(f,8,w.Producer,w.Digest) && !C::Generate({205,512.,84.}).Valid());
    assert(!C::Matches(f,7,w.Producer,w.Digest) && !C::Matches(f,8,prior.Producer,w.Digest));
    assert(w.Nodes==C::Generate(f).Nodes);
    Budget(prior,w,ledger);
    for(double x:{17.,32.,43.5}) Face(prior,w,x);
    int over=0;
    for (int k=0;k<V::Count;++k)
        if (w.Nodes[k].TalusM>base.Nodes[k].TalusM+.005f) over+=Descent(w,k)>.620001;
    std::printf("over=%d\n",over);
    assert(over==0);
    int stones=0;
    const auto sample=[&](int k){return w.HeightCm(k);};
    for (int i=-93;i<93;++i)
    for (int j=-93;j<93;++j)
    {
        Coast::StoneSite s;
        if (Coast::BoulderAt(f,i,j,true,sample,s)) stones+=V::BoulderSupported(8,s,sample);
    }
    std::printf("supported boulders %d\n",stones);
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest);
    TerrainCheck::River control(base),study(w);
    auto& r=study.Course;
    auto& q=study.Budget;
    const auto gate=Clock::now();
    auto pass=C::Inspect(f,8,w,r,q);
    const double inspect=Elapsed(gate);
    assert(pass && !C::Inspect(f,8,prior,r,q) && !U::Inspect(f,8,w,r,q));
    const auto& p=pass->Route;
    const auto walk=Approach(w,r,p,grid);
    assert(walk.Clear() && walk.Starts>=7 && walk.Forward>1.8 && p.MaxGrade<.22);
    std::printf("grade=%.4f min=%.3f max=%.3f starts=%d gaps=%.4f/%.4f/%.4f\n",
        p.MaxGrade,p.LowestM,p.HighestM,walk.Starts,walk.Forward,walk.Cross,walk.Resume);
    std::printf("digest=%08x gen=%.3f fit=%.3f check=%.3f signed=%.8g sea=%.2f\n",
        w.Digest,ms,study.FitMs,inspect,pass->MaxFluxErrorM3s,Waterline(w));
    control.Stock(base); study.Stock(w);
    TerrainCheck::CompareCreek(control,study);
    for(const auto& s:study.Sites) assert(Seated(w,r,s)>.015);
    for(double x:{17.,32.,43.5}) TerrainCheck::ReadProfile(w,x,false);
    Fields(w); Seams(w);
    std::puts("PASS steep channels, sediment budget and single-river support");
}
