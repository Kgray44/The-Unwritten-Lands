#include "CragProof.h"
#include "Verdant/Terra/Till.h"

namespace T=V::Till;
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

static void Loose(const V::World& base,const V::World& w,bool restricted)
{
    int total=0,high=0;
    double peak=0.;
    for (int k=0;k<V::Count;++k)
    {
        if (w.Nodes[k].TalusM<=base.Nodes[k].TalusM+.005f) continue;
        const double grade=Descent(w,k);
        peak=std::max(peak,grade);
        ++total;
        high+=grade>.62000001;
    }
    std::printf("new talus=%d steep=%d worst=%.6f\n",total,high,peak);
    assert(total>1500 && (restricted ? high==0 : high>0));
}

static void Walkway(const V::World& base,const V::World& w)
{
    int shifted=0,net=0,down=0,up=0,moved=0;
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=base.Nodes[k];
        const auto& b=w.Nodes[k];
        assert(a.CoastM==b.CoastM && a.ChannelM==b.ChannelM);
        if (std::hypot(V::X(k),V::Y(k))<=5. || a.ChannelM<26. || a.CoastM<12.) assert(a.Cm==b.Cm);
        if (V::X(k)<-8 || V::X(k)>64 || std::abs(V::Y(k))>12) continue;
        const int cm=b.Cm-a.Cm;
        assert(std::abs(.01*cm-(b.SedimentM-a.SedimentM-b.ScourM+a.ScourM))<.000002);
        net+=cm;
        shifted+=cm!=0;
        moved+=std::max(0,cm);
        down=std::min(down,cm);up=std::max(up,cm);
    }
    assert(!net && shifted>=24 && down<=-20 && up>=20);
    std::printf("dry channel changed=%d shift_cm=%d..%d shifted_m3=%.3f\n",shifted,down,up,.16*moved);
    for (const auto* land:{&base,&w})
    {
        double variation=0.,maxStep=0.;
        for(int x=4;x<=48;x+=4)
        {
            const auto z=[&](int u){return land->At(u,0.)->ElevationM;};
            variation+=std::abs(.5*(z(x-4)+z(x+4))-z(x));
            maxStep=std::max(maxStep,.1*std::abs(z(x)-z(x-4)));
        }
        if (land==&w) assert(variation/12.>.07 && maxStep<.08);
        std::printf("%08x mean 8m chord deviation=%.4f m max rise over 40cm=%.4f m\n",
            land->Digest,variation/12.,maxStep);
    }
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const int origin=V::Index(128,128);
    for (int side:{1,-1})
    {
        const auto slope=[](int k){return 1100-V::X(k)*12;};
        const auto barrier=[&](int k){return slope(k)+(k==origin+1+side*V::Width?60:0);};
        assert(T::Drift::Descends(slope,origin,2,2*side));
        assert(barrier(origin)>barrier(origin+2+2*side*V::Width));
        assert(!T::Drift::Descends(barrier,origin,2,2*side));
    }
    const Coast::Field f{204,512.,84.};
    const auto base=V::Drumlins::Generate(f);
    const auto prior=V::Spurs::Generate(f);
    const auto start=Clock::now();
    const auto w=T::Generate(f);
    const double ms=Elapsed(start);
    assert(T::Matches(f,8,w.Producer,w.Digest) && !T::Generate({205,512.,84.}).Valid());
    assert(!T::Matches(f,7,w.Producer,w.Digest) && !T::Matches(f,8,prior.Producer,w.Digest));
    assert(w.Nodes==T::Generate(f).Nodes);
    Loose(base,prior,false);
    Loose(base,w,true);
    Walkway(base,w);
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
    auto pass=T::Inspect(f,8,w,r,q);
    const double inspect=Elapsed(gate);
    assert(pass && !T::Inspect(f,8,prior,r,q) && !U::Inspect(f,8,w,r,q));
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
    std::puts("PASS whole-face deposition, signed river and abandoned channel");
}
