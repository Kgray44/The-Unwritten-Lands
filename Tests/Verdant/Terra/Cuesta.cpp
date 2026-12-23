#include "Verdant/Terra/Cuesta.h"
#include "CragProof.h"
namespace C=V::Cuesta;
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

static void Verify(const V::World& old,const V::World& w,const C::Ledger& m)
{
    int plus=0,minus=0,added=0,worse=0,loose=0,prior=0;
    C::RF::Land land(V::Count);
    C::RF::Reserve(old,land);
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=old.Nodes[k];
        const auto& b=w.Nodes[k];
        const int d=b.Cm-a.Cm;
        if (land[k].Locked) assert(!d);
        if (land[k].Basin) assert(a==b);
        if (b.Cm<=0) continue;
        const int next=land[k].Next;
        assert(next>=0 && w.Nodes[next].Cm<b.Cm);
        prior+=a.TalusM>0.f && Descent(old,k)>.620001;
        if (b.TalusM>0.f)
        {
            const double slope=Descent(w,k);
            loose+=slope>.620001;
            if (slope>std::max(.620001,Descent(old,k)+1.e-6)) ++worse;
            if (d>0) {++added;assert(slope<=.620001);}
        }
        assert(d>=-430 && d<=138);
        assert(std::abs(.01*d-(b.SedimentM-a.SedimentM-b.ScourM+a.ScourM))<.00001);
        plus+=std::max(d,0); minus+=std::max(-d,0);
    }
    std::printf("talus added=%d over=%d->%d worsened=%d\n",added,prior,loose,worse);
    assert(added>0 && !worse && plus==m.TalusCm && minus==m.CutCm && plus+m.ExportCm==minus);
}

// Approximate the +X walk cameras from the movement log. Intersect
// each exact piecewise planar segment in increasing depth. For these
// dry sightlines all crossings advance in X, Y and X+Y.
struct Station {int Frame;double X,Z;};
static double First(const V::World& w,Station e,double u,double v)
{
    double t=0.,h=e.Z-w.At(e.X,0.)->ElevationM;
    assert(h>0. && u>0.);
    while (t<160.)
    {
        const auto edge=[&](double start,double rate){
            return (4.*(1.+std::floor(.25*(start+rate*(t+1.e-7))))-start)/rate;
        };
        const double end=std::min({edge(e.X,1.),edge(0.,u),edge(e.X,1.+u)});
        assert(end>t);
        const double after=e.Z+end*v-w.At(e.X+end,end*u)->ElevationM;
        if (after<=0.) return t+(end-t)*h/(h-after);
        t=end;h=after;
    }
    return 0.;
}

static void Wall(const V::World& old,const V::World& w,Station e)
{
    int hits=0,miss=0,half=0,normal=0,deep=0,high=0,was=0;
    double lowering=0.,peak=0.;
    for (int py=104;py<336;py+=4)
    for (int px=736;px<1248;px+=4)
    {
        const double u=(px-640.)/640.,v=(360.-py)/640.;
        const double t=First(old,e,u,v);
        if (!t) continue;
        const auto a=*old.At(e.X+t,u*t);
        assert(std::abs(e.Z+t*v-a.ElevationM)<1.e-6 && a.ChannelM>26.);
        const auto cut=a.ElevationM-w.At(e.X+t,u*t)->ElevationM;
        ++hits;
        half+=cut>=.5;
        lowering+=cut;
        peak=std::max(peak,cut);
        const double d=First(w,e,u,v);
        if (!d) {++miss;continue;}
        const auto b=*w.At(e.X+d,u*d);
        assert(std::abs(e.Z+d*v-b.ElevationM)<1.e-6 && b.ChannelM>26.);
        normal+=a.NormalX*b.NormalX+a.NormalY*b.NormalY+a.NormalZ*b.NormalZ<std::cos(std::numbers::pi/12.);
        deep+=d-t>=1.;
        was+=a.SlopeRad>std::numbers::pi/4.;
        high+=b.SlopeRad>std::numbers::pi/4.;
    }
    assert(hits>5500 && half>hits/2 && miss<hits/30 && normal>hits/3 && deep>hits/2);
    std::printf("frame %d hits=%d mean/max cut=%.3f/%.3f half=%d lost=%d normal15=%d deeper1=%d steep=%d->%d\n",
        e.Frame,hits,lowering/hits,peak,half,miss,normal,deep,was,high);
}

// A measured feature of the right wall, used only for verification.
// Three consecutive mesh edges join (68,24) to (80,12). Require the
// steeper side to stay on the same side of the contact, not alternate
// across a set of isolated facets. Check 16 pairs of sightlines per edge
// just inside both incident triangles throughout the approach.
static int VisibleLip(const V::World& w,Station e)
{
    constexpr double angle=std::numbers::pi/180.;
    int count=0;
    for (int i=0;i<3;++i)
    {
        const double x=68.+4.*i,y=24.-4.*i;
        const auto upper=w.At(x+8./3.,y-4./3.),lower=w.At(x+4./3.,y-8./3.);
        assert(upper && lower && upper->ChannelM>26. && lower->ChannelM>26.);
        const double across=w.At(x+4.,y-4.)->ElevationM-w.At(x,y)->ElevationM;
        const double residual=std::abs(across+4.*(.09+.118))/std::hypot(4.,4.);
        const bool continuous=lower->SlopeRad-upper->SlopeRad>=10.*angle &&
            lower->SlopeRad>=55.*angle && residual<=.20;
        for (int j=0;j<16;++j)
        for (double side:{0.,4.})
        {
            const double along=.98*4.*(j+.5)/16.;
            const double depth=x+along+.02*side-e.X,north=y-along-.02*(4.-side);
            const double u=north/depth,v=(w.At(e.X+depth,north)->ElevationM-e.Z)/depth;
            assert(u>0. && u<1. && v>0. && v<.5625);
            assert(std::abs(First(w,e,u,v)-depth)<1.e-6);
        }
        if (e.Frame==14) std::printf("%08x edge %.0f,%.0f slope %.2f/%.2f bed residual %.4f\n",
            w.Digest,x,y,upper->SlopeRad/angle,lower->SlopeRad/angle,residual);
        count+=continuous;
    }
    return count;
}

// Measure connected slope breaks on a common, control-only sample.
// Classify the same opposed pair of edges on each surface. A tread
// passes into a much steeper riser without reversing the fall line.
static int Connected(const V::World& w,const std::vector<int>& pairs)
{
    std::vector<unsigned char> lip(V::Count);
    int points=0;
    for (int k=0;k<V::Count;++k)
    {
        const int d=pairs[k];
        if (!d) continue;
        const double len=100.*std::hypot(V::X(k)-V::X(k+d),V::Y(k)-V::Y(k+d));
        const double low=(w.HeightCm(k)-w.HeightCm(k+d))/len;
        const double high=(w.HeightCm(k-d)-w.HeightCm(k))/len;
        if (low<=0. || high<=0. || std::min(low,high)>.58 || std::max(low,high)<1. ||
            std::abs(low-high)<.55) continue;
        lip[k]=low<high?1:2;
        ++points;
    }
    int total=0,largest=0;
    std::vector<int> group;
    for (int k=0;k<V::Count;++k)
    {
        if (!lip[k]) continue;
        const int kind=lip[k];
        group.assign(1,k);
        lip[k]=0;
        for (size_t i=0;i<group.size();++i)
        {
            const int p=group[i];
            for (int d:C::RF::Edges)
            {
                const int q=p+d;
                if (lip[q]!=kind) continue;
                const int a=pairs[p],b=pairs[q];
                if ((V::X(p+a)-V::X(p))*(V::X(q+b)-V::X(q))+
                    (V::Y(p+a)-V::Y(p))*(V::Y(q+b)-V::Y(q))<=0) continue;
                lip[q]=0;
                group.push_back(q);
            }
        }
        largest=std::max(largest,int(group.size()));
        if (group.size()>=3) total+=int(group.size());
    }
    std::printf(" breaks=%d connected=%d longest=%d",points,total,largest);
    return total;
}

static void Distance(const V::World& old,const V::World& w)
{
    C::RF::Land land(V::Count);
    C::RF::Reserve(old,land);
    for (int region=0;region<4;++region)
    {
        std::vector<int> pairs(V::Count);
        int count=0;
        for (int k=0;k<V::Count;++k)
        {
            const int x=V::X(k),y=V::Y(k);
            const auto& s=land[k];
            if (s.Locked || s.Next<0 || std::hypot(x,y)<160. ||
                int(x<0)+2*int(y<0)!=region || s.Grade<.4 || old.Nodes[k].Bedrock<.5) continue;
            pairs[k]=s.Next-k;
            ++count;
        }
        std::printf("region=%d n=%d",region,count);
        const int a=Connected(old,pairs);
        const int b=Connected(w,pairs);
        assert(count>900 && b>a+30);
        std::printf(" diff=%d\n",b-a);
    }
}

static void Reject(const V::World& old,const V::World& w,const TerrainCheck::River& fit)
{
    const auto& f=w.Field;
    assert(C::Matches(f,8,w.Producer,w.Digest) && !V::Aretes::Matches(f,8,w.Producer,w.Digest));
    assert(!C::Matches(f,7,w.Producer,w.Digest) && !C::Matches(f,8,w.Producer,old.Digest));
    assert(!C::Matches(f,8,old.Producer,w.Digest) && !C::Generate({232,512.,84.}).Valid());
    assert(!C::Generate({204,512.,83.}).Valid() && !C::Generate({204,511.,84.}).Valid());
    assert(!V::Section(w,{204,old.Digest,old.Producer,8,1,0,4}).Valid());
    auto stale=w;
    const auto admit=[&]{return bool(C::Inspect(f,8,stale,fit.Course,fit.Budget));};
    stale.Producer=old.Producer;
    assert(!admit());
    stale.Producer=w.Producer;
    const int k=V::Index(145,132);
    ++stale.Nodes[k].Cm;
    assert(!admit());
    --stale.Nodes[k].Cm;
    stale.Course.Points[0].Index=V::Count;
    assert(!admit());
    auto flow=fit.Budget;
    flow.Gains[32]*=.5;
    assert(!C::Inspect(f,8,w,fit.Course,flow));
    flow=fit.Budget;
    flow.Supply.pop_back();
    assert(!C::Inspect(f,8,w,fit.Course,flow));
    auto r=fit.Course;
    r.Rocks=r.Rocks.first(1);
    assert(!C::Inspect(f,8,w,r,fit.Budget));
}

static void Replay(const V::World& old,const V::World& w)
{
    std::array<double,5> ms{};
    for (auto& elapsed:ms)
    {
        auto trial=old;
        const auto start=Clock::now();
        {
            C::Ledger sum;
            C::RF::Land land(V::Count);
            assert(C::Beds::Cut(trial,land,sum) && C::RF::Rebuild(trial,land,sum.ExportCm));
        }
        elapsed=Elapsed(start);
        assert(trial.Nodes==w.Nodes && trial.Digest==w.Digest);
    }
    std::sort(ms.begin(),ms.end());
    std::printf("increment_ms min/median/max %.3f/%.3f/%.3f\n",ms.front(),ms[2],ms.back());
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{204,512.,84.};
    const auto start=Clock::now();
    const auto old=V::Aretes::Generate(f);
    const auto base=Elapsed(start);
    const auto t=Clock::now();
    C::Ledger mass;
    const auto w=C::Generate(f,&mass);
    std::printf("control_ms=%.3f trial_ms=%.3f digest=%08x cut=%d talus=%d export=%d outlets=%d\n",
        base,Elapsed(t),w.Digest,mass.CutCm,mass.TalusCm,mass.ExportCm,mass.Outlets);
    assert(old.Valid() && w.Valid());
    assert(mass.CutCm==1394199 && mass.TalusCm==144181 && mass.Outlets==384);
    Replay(old,w);
    Verify(old,w,mass);
    constexpr Station walkEyes[]={{11,32.32854,10.74258},{12,36.09104,10.19355},
                                  {13,39.85354,9.57587},{14,43.61604,9.41811}};
    for (const auto& e:walkEyes)
    {
        Wall(old,w,e);
        assert(VisibleLip(old,e)==0 && VisibleLip(w,e)==3);
    }
    Distance(old,w);
    TerrainCheck::CompareLand(old,w);

    TerrainCheck::River control(old),fit(w);
    const auto proof=C::Inspect(f,8,w,fit.Course,fit.Budget);
    assert(proof && !C::Inspect(f,8,old,fit.Course,fit.Budget));
    Reject(old,w,fit);
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest);
    const auto walk=Approach(w,fit.Course,proof->Route,grid);
    std::printf("arrival %d forward=%.3f turn=%.3f resume=%.3f flux=%.9g\n",
        walk.Starts,walk.Forward,walk.Cross,walk.Resume,proof->MaxFluxErrorM3s);
    assert(walk.Clear() && walk.Starts>=7 && walk.Forward>1.8 && proof->Route.MaxGrade<.22);
    control.Stock(old);
    fit.Stock(w);
    TerrainCheck::CompareCreek(control,fit);
    for (const auto& s:fit.Sites) assert(Seated(w,fit.Course,s)>.015);
    Fields(w);
    Seams(w);
}
