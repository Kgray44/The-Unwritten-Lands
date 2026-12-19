#include "Verdant/Terra/AreteSeepage.h"
#include "Verdant/Aesthetica/Watershed.h"
#include <numbers>
#include "CragProof.h"
namespace S=V::Seepage;
// Aesthetica's vkDamp in Catchment and Drift. This is a mask,
// independent of the texture and lighting response in Unreal.
static double Mask(double m,double d)
{
    using Coast::Ramp;
    return Ramp(.19,.74,m+.12*(1.-Ramp(.14,.48,d))-.08*Ramp(.52,.86,d));
}
static double Damp(const V::World& w,int k)
{
    const auto uv=Verdant::Aesthetica::Watershed(w.Nodes[k]);
    return Mask(uv.Moisture,uv.Deposit);
}

// 6993e286 BookRoute Divide, RoamE 35 and CorriesA 32. Trace the
// original triangular dry slope, excluding vegetation and lighting.
struct Look {double X,Y,Z;};
static Look Eye(int px,int py)
{
    constexpr Look forward{-122.,97.,-105.};
    const double a=std::hypot(forward.X,forward.Y),b=std::hypot(a,forward.Z);
    const double scale=std::tan(41.5*std::numbers::pi/180.)/640.;
    const double right=scale*(px-640.),up=scale*(360.-py);
    const double along=(a-up*forward.Z)/b;
    return {(along*forward.X-right*forward.Y)/a,(along*forward.Y+right*forward.X)/a,(forward.Z+up*a)/b};
}

static Look First(const V::World& w,int px,int py)
{
    const auto d=Eye(px,py);
    // Exact piecewise linear clearance along the ray between each
    // consecutive X, Y or X+Y lattice crossing.
    double t=0.,h=118.-w.At(164.,-97.)->ElevationM;
    for(int step=0;step<512;++step)
    {
        const auto edge=[&](double base,double v){
            if (std::abs(v)<1.e-12) return 1.e12;
            const double q=(base+v*(t+1.e-7))*.25;
            return (4.*(v<0.?std::ceil(q)-1.:std::floor(q)+1.)-base)/v;
        };
        const double end=std::min({edge(164.,d.X),edge(-97.,d.Y),edge(67.,d.X+d.Y)});
        const auto s=w.At(164.+end*d.X,-97.+end*d.Y);
        assert(s && end>t);
        const double after=118.+end*d.Z-s->ElevationM;
        if (after<=0.)
        {
            t+=(end-t)*h/(h-after);
            const Look p{164.+d.X*t,-97.+d.Y*t,118.+d.Z*t};
            const auto site=w.At(p.X,p.Y);
            assert(site && std::abs(p.Z-site->ElevationM)<1.e-6 && site->ChannelM>30.);
            return p;
        }
        h=after;t=end;
    }
    assert(false);return {};
}

static double AtPixel(const V::World& w,Look p)
{
    const auto f=Coast::RillFace(p.X/4.,p.Y/4.);
    const int k=V::Index(f.X+128,f.Y+128);
    const auto a=Verdant::Aesthetica::Watershed(w.Nodes[k]);
    const auto b=Verdant::Aesthetica::Watershed(w.Nodes[k+f.Step]);
    const auto c=Verdant::Aesthetica::Watershed(w.Nodes[k+f.Step*V::Width]);
    const double m=f.At(a.Moisture,b.Moisture,c.Moisture);
    assert(std::abs(m-w.MaterialAt(p.X,p.Y)->Moisture)<1.e-6);
    return Mask(m,f.At(a.Deposit,b.Deposit,c.Deposit));
}

static void Divide(const V::World& old,const V::World& w,int left=500,int top=210,int width=150,int height=120)
{
    double before=0.,after=0.,peak=0.,wetA=0.,wetB=0.;
    int count=0;
    for(int y=top;y<top+height;y+=2)
    for(int x=left;x<left+width;x+=2)
    {
        const auto p=First(old,x,y);
        const auto a=AtPixel(old,p),b=AtPixel(w,p);
        const auto u=First(old,x-12,y),v=First(old,x+12,y);
        const double leftA=AtPixel(old,u),rightA=AtPixel(old,v);
        const double leftB=AtPixel(w,u),rightB=AtPixel(w,v);
        before+=std::abs(a-.5*(leftA+rightA));
        after+=std::abs(b-.5*(leftB+rightB));
        wetA+=std::max(0.,a-std::max(leftA,rightA));
        wetB+=std::max(0.,b-std::max(leftB,rightB));
        peak=std::max(peak,std::abs(b-a));
        ++count;
    }
    std::printf("Divide %d damp 12px contrast %.5f -> %.5f peak %.4f\n",count,before/count,after/count,peak);
    std::printf("positive centre above both 12px flanks %.6f -> %.6f\n",wetA/count,wetB/count);
    if (w.Producer==V::AreteSeepage::Producer) assert(after<.90*before && wetB<.90*wetA);
    else if (w.Field.Seed==204) assert(after<.65*before);
    else assert(after<=before);
}

// Follow the two narrow drainage lines through the measured 204 crop.
static double Stripe(const V::World& w)
{
    double score=0.,m=0.,dz=0.,p=0.;
    for (int y=16;y<=44;y+=4)
    for (int x:{20,32})
    {
        int k=V::Index(128+x/4,128+y/4);
        if (x==32 && w.Nodes[k+1].AreaM2>w.Nodes[k].AreaM2) ++k;
        score+=Damp(w,k)-.5*(Damp(w,k-1)+Damp(w,k+1));
        m+=w.Nodes[k].Moisture-.5*(w.Nodes[k-1].Moisture+w.Nodes[k+1].Moisture);
        dz+=w.Nodes[k].Cm-.5*(w.Nodes[k-1].Cm+w.Nodes[k+1].Cm);
        const auto& a=w.Nodes[k];
        p+=a.AreaM2;
    }
    std::printf("contrast %.4f damp %.4f dz %.2fcm area %.1f\n",m/16,score/16,dz/16,p/16);
    return score/16;
}
static double Lines(const V::World& w)
{
    double score=0.;
    int count=0,lines=0;
    for(int k=V::Width+1;k<V::Count-V::Width-1;++k)
    {
        const auto& n=w.Nodes[k];
        if (n.Soil<.45 || n.ChannelM<28. || n.CoastM<28. || n.Cm<400) continue;
        for(int d:{1,V::Width})
        {
            const auto a=Damp(w,k),b=Damp(w,k+d),c=Damp(w,k-d);
            const double peak=a-std::max(b,c);
            score+=std::max(0.,peak);
            lines+=peak>.25;
            ++count;
        }
    }
    std::printf("one-step peaks>.25 %d/%d, average %.6f\n",lines,count,score/count);
    return score/count;
}
static void Ridge()
{
    namespace R=V::AreteSeepage;
    const Coast::Field f{204,512.,84.};
    const auto old=V::Aretes::Generate(f);
    const auto t=Clock::now();
    const auto w=R::Generate(f);
    const double gen=Elapsed(t);
    assert(w.Valid() && R::Current(f,8,w) && w.Digest==old.Digest && S::FieldStamp(w)==R::Stamp);
    assert(!R::Generate({232,512.,84.}).Valid() && !R::Generate({204,512.,80.}).Valid());
    assert(!R::Current(f,7,w) && !R::Current(f,8,old) && !S::Matches(f,8,w.Producer,w.Digest));
    assert(!V::Aretes::Matches(f,8,w.Producer,w.Digest));
    assert(R::Generate(f).Nodes==w.Nodes);
    int changed=0;
    double sum=0.,peak=0.;
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=old.Nodes[k];
        auto b=w.Nodes[k];
        const double delta=double(b.Moisture)-a.Moisture;
        if (delta!=0.)
        {
            assert(b.Cm>200 && b.ChannelM>20. && b.CoastM>20. && b.Soil>.05f && b.Bedrock<.8f);
            sum+=delta;
            peak=std::max(peak,std::abs(delta));
            ++changed;
            b.Moisture=a.Moisture;
        }
        assert(a==b);
    }
    assert(changed==13710 && peak<.25 && std::abs(sum)<.0001);
    auto copy=old;
    copy.Producer=R::Producer;
    assert(!R::Current(f,8,copy));
    const auto start=Clock::now();
    assert(S::Soil::Spread(copy));
    const auto spread=Elapsed(start);
    assert(copy.Nodes==w.Nodes);
    ++copy.Nodes[V::Index(128,128)].Cm;
    assert(!R::Current(f,8,copy));
    std::printf("RockA %08x stamp %08x changed=%d net=%.8f peak=%.6f gen=%.3f spread=%.3fms\n",
        w.Digest,S::FieldStamp(w),changed,sum,peak,gen,spread);
    // 490d17ed RockA 32. Fixed middle slope and lower spur. The
    // camera and pixel windows are only used in this measurement.
    Divide(old,w,440,160,200,150);
    Divide(old,w,240,395,140,160);
    // Independent check of the lower bend beyond the original window.
    Divide(old,w,270,555,90,66);
    const auto before=Lines(old);
    assert(Lines(w)<.75*before);
    TerrainCheck::River base(old),fit(w);
    const auto check=R::Inspect(f,8,w,fit.Course,fit.Budget);
    assert(check && !R::Inspect(f,8,old,fit.Course,fit.Budget));
    auto bad=fit.Budget;
    bad.Gains[26]=0.;
    assert(!R::Inspect(f,8,w,fit.Course,bad));
    const auto obstacle=fit.Rocks[0];
    fit.Rocks[0].Top+=.001;
    assert(!R::Inspect(f,8,w,fit.Course,fit.Budget));
    fit.Rocks[0]=obstacle;
    base.Stock(old);fit.Stock(w);
    TerrainCheck::CompareCreek(base,fit);
    int protectedWet=0;
    for(const auto& [key,vertex]:fit.Nodes)
    {
        const auto [i,j]=key;
        const double x=.25*i,y=.25*j;
        const auto a=old.MaterialAt(x,y),b=w.MaterialAt(x,y);
        assert(a && b && a->Moisture==b->Moisture);
        protectedWet+=vertex.Depth>0.;
    }
    assert(fit.Nodes.size()==61809 && protectedWet==9924);
    Fields(w);Seams(w);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Ridge();
    for(unsigned seed:{204u,232u})
    {
        const Coast::Field f{seed,512.,84.};
        const auto old=seed==204?V::Drumlins::Generate(f):V::Corries::Generate(f);
        const auto start=Clock::now();
        const auto w=S::Generate(f);
        const double ms=Elapsed(start);
        assert(w.Valid() && w.Digest==old.Digest && w.Producer!=old.Producer);
        int changed=0;
        double sum=0.;
        auto stamp=Coast::Scramble(w.Producer^w.Digest);
        for (int k=0;k<V::Count;++k)
        {
            const auto& a=old.Nodes[k];
            auto b=w.Nodes[k];
            assert(b.Moisture>=0.f && b.Moisture<=1.f);
            stamp=Coast::Scramble(stamp^unsigned(b.Moisture*4096.+.5));
            if (b.Moisture!=a.Moisture) {
                ++changed;
                assert(b.Cm>200 && b.ChannelM>20. && b.CoastM>20.);
                sum+=b.Moisture-a.Moisture;
                b.Moisture=a.Moisture;
            }
            assert(a==b);
        }
        std::vector<double> cost;
        for(int n=0;n<9;++n)
        {
            auto copy=old;
            const auto t=Clock::now();
            assert(S::Soil::Spread(copy));
            cost.push_back(Elapsed(t));
            assert(copy.Nodes==w.Nodes);
        }
        std::sort(cost.begin(),cost.end());
        std::printf("height %08x field %08x changed %d net %.7f full %.3f spread %.4f ms scratch %zu\n",w.Digest,
            stamp,changed,sum,ms,cost[4],sizeof(S::Soil::Sample)*V::Count+129*sizeof(int));
        assert(stamp==S::FieldStamp(w) && stamp==(seed==204?S::DrumlinsStamp:S::CorriesStamp));
        assert(changed>10000 && std::abs(sum)<.01);
        if (seed==204)
        {
            const auto reference=Stripe(old);
            assert(reference>.65 && Stripe(w)<.15);
        }
        Divide(old,w);
        const auto before=Lines(old);
        assert(Lines(w)<before);
        TerrainCheck::River base(old),trial(w);
        auto report=S::Inspect(f,V::Recipe,w,trial.Course,trial.Budget);
        assert(report && !S::Inspect(f,7,w,trial.Course,trial.Budget));
        assert(!S::Inspect(f,8,old,base.Course,base.Budget));
        auto stale=old;
        stale.Producer=S::Producer;
        assert(!S::Inspect(f,8,stale,base.Course,base.Budget));
        auto bad=base.Budget;
        bad.Gains[26]=0.;
        assert(!S::Inspect(f,8,w,base.Course,bad));
        assert(!U::Inspect(f,8,w,trial.Course,trial.Budget) && !V::Corries::Inspect(f,8,w,trial.Course,trial.Budget));
        base.Stock(old);trial.Stock(w);
        TerrainCheck::CompareCreek(base,trial);
        Fields(w);Seams(w);
    }
}
