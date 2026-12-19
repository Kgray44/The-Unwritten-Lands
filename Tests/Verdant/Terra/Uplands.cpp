#include "Verdant/Terra/CoveArrival.h"
#include "Survey.h"
#include "Verdant/Terra/UplandsStudy.h"
#include "Verdant/Terra/ValleyTiles.h"
#include <set>
#include <string_view>
#include "Verdant/Terra/BoulderSupport.h"
#include "Verdant/ValleyGrid.h"
#include "../Biosphere/StockFixture.h"
#include <cstdio>
#include <chrono>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace V=Terra::Valley;
namespace U=V::Uplands;
namespace A=V::Arrival;
using Clock=std::chrono::steady_clock;

static double Elapsed(Clock::time_point start)
{
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}

#include "StreamSeat.inl"

// Reconstruct Creek.cpp's obstacle from the supported sites and the
// serialized SM_BoulderFit bounds, without reusing a prior world's rock.
static std::vector<Coast::ChannelRock> Obstacles(const V::World& w,const Coast::Rill& r,
    std::vector<Coast::StoneSite>* sites=nullptr)
{
    std::vector<Coast::ChannelRock> result;
    const auto z=[&](int k){return w.HeightCm(k);};
    std::set<std::pair<int,int>> seen;
    for (int k=0;k<r.Count;++k)
    {
        const int col=int(std::floor(r.Path[k].X/5.5)),row=int(std::floor(r.Path[k].Y/5.5));
        for (int j=row-2;j<=row+2;++j)
        for (int i=col-2;i<=col+2;++i)
        {
            if (i< -93 || i>=93 || j< -93 || j>=93 || !seen.emplace(i,j).second) continue;
            Coast::StoneSite s;
            if (!Coast::BoulderAt(w.Field,i,j,true,z,s) || !V::BoulderSupported(8,s,z)) continue;
            const auto base=r.Vertex(w.Field,s.X,s.Y,.01*s.GroundCm);
            if (!(base.Depth>0. || base.Gravel>0.)) continue;
            const double roll=s.Roll*std::numbers::pi/180.,yaw=s.Yaw*std::numbers::pi/180.;
            const double x=-.022149391174316406*s.Scale;
            const double y=-.07550971984863281*s.ScaleY,z0=.09458621978759766*s.ScaleZ;
            const double side=y*std::cos(roll)+z0*std::sin(roll);
            const double ex=1.1020941162109375*s.Scale;
            const double ey=.834791030883789*s.ScaleY,ez=.8763725280761719*s.ScaleZ;
            const double top=base.Bed-.15*s.Scale+(ez+z0)*std::cos(roll)+
                ey*std::abs(std::sin(roll))-y*std::sin(roll);
            const double by=ey*std::cos(roll);
            if (std::min(ex,by)<.12) continue;
            if (sites) sites->push_back(s);
            result.push_back({s.X+x*std::cos(yaw)-side*std::sin(yaw),
                s.Y+x*std::sin(yaw)+side*std::cos(yaw),std::cos(yaw),std::sin(yaw),ex,by,top});
        }
    }
    return result;
}

static void Fields(const V::World& w)
{
    int dry=0,outlet=0,hard=0,soft=0,slate=0,scree=0,beach=0,cliff=0;
    int peak=0;
    double low[4]={1.,1.,1.,1.},high[4]{};
    for (int k=0;k<V::Count;++k)
    {
        const auto& n=w.Nodes[k];
        if (n.Cm<=0) {outlet+=n.AreaM2;continue;}
        ++dry;
        assert(n.Receiver>=0 && n.Receiver<V::Count && w.HeightCm(n.Receiver)<n.Cm);
        assert(n.AreaM2>=16 && w.Nodes[n.Receiver].AreaM2>=n.AreaM2);
        const auto x=V::X(k),y=V::Y(k);
        const auto site=*w.At(x,y);
        const auto m=Verdant::Aesthetica::Watershed(*w.MaterialAt(x,y));
        const double layers[]={m.Hardness,m.Bedrock,m.Moisture,m.Deposit};
        for (int i=0;i<4;++i)
        {
            assert(layers[i]>=0. && layers[i]<=1.);
            low[i]=std::min(low[i],layers[i]);
            high[i]=std::max(high[i],layers[i]);
        }
        peak=std::max(peak,n.Cm);
        hard+=site.Geology==Terra::Rock::Quartzite;
        soft+=site.Geology==Terra::Rock::Sandstone;
        slate+=site.Geology==Terra::Rock::Slate;
        scree+=site.Substrate==Terra::Cover::Scree;
        if (site.CoastM<=12.)
        {
            const auto shore=Coast::LandformAt(w.Field,x,y,site.ElevationM);
            beach+=shore.Sand>.5;
            cliff+=shore.Cliff>.5;
        }
    }
    assert(outlet==dry*16 && hard+soft+slate==dry);
    std::printf("dry=%d peak=%.2f quartz/slate/sandstone=%d/%d/%d scree=%d near sand/cliff=%d/%d "
        "hydraulic=%.3f thermal=%.3f fill=%.3f m3 balance=%.7g scratch=%zu nodes=%zu\n",
        dry,.01*peak,hard,slate,soft,scree,beach,cliff,w.Cost.HydraulicM3,w.Cost.ThermalM3,w.FillM3,
        w.Cost.BalanceErrorM3,w.Cost.ScratchBytes,w.Cost.TileBytes);
    for (int i=0;i<4;++i) std::printf(" %d [%.5f,%.5f]",i,low[i],high[i]);
    std::puts("");
}

// Measure the mean-sea contour on the actual diagonal. Include sheltered
// inlets as well as exposed ocean, with a common convention for exact zero.
static double Waterline(const V::World& w)
{
    double total=0.;
    for (int j=0;j<V::Width-1;++j)
    for (int i=0;i<V::Width-1;++i)
    {
        const auto k=V::Index(i,j);
        for (int start:{k,k+V::Width+1})
        {
            int count=0;
            double x=0.,y=0.;
            for (auto [a,b]:{std::pair{start,k+1},std::pair{k+1,k+V::Width},std::pair{k+V::Width,start}})
            {
                const auto z=w.HeightCm(a),h=w.HeightCm(b);
                if ((z>0.)==(h>0.)) continue;
                const auto u=Coast::Mix(V::X(a),V::X(b),z/(z-h));
                const auto v=Coast::Mix(V::Y(a),V::Y(b),z/(z-h));
                if (count++) total+=std::hypot(x-u,y-v);
                x=u; y=v;
            }
            assert(count==0 || count==2);
        }
    }
    return total;
}

static void Seams(const V::World& w)
{
    size_t peak=0;
    std::vector<double> ms;
    int edges=0;
    for (int n=0;n<24;++n)
    {
        // Cross the meadow, bank, crest and coast with both neighbour
        // orders. The two edge rows use the same canonical sample.
        const int x=-2+n%6,y=-2+n/6;
        const bool vertical=(n/2)%2==0;
        V::PatchKey a{w.Field.Seed,w.Digest,w.Producer,V::Recipe,x,y,4},b=a;
        b.SpacingM=1;
        if (vertical) ++b.X; else ++b.Y;
        const auto t=Clock::now();
        auto first=V::Section(w,n%2?a:b);
        auto second=V::Section(w,n%2?b:a);
        ms.push_back(Elapsed(t));
        assert(first.Valid() && second.Valid());
        peak=std::max(peak,first.Bytes()+second.Bytes());
        const auto edge=[&](const auto& p)
        {
            std::vector<V::Vertex> result;
            for (const auto& v:p.Vertices)
                if ((vertical?v.Xcm:v.Ycm)==(vertical?b.X:b.Y)*4800) result.push_back(v);
            std::sort(result.begin(),result.end(),[&](const auto& l,const auto& r){
                return vertical?l.Ycm<r.Ycm:l.Xcm<r.Xcm;});
            return result;
        };
        const auto row=edge(first);
        assert(row.size()==49 && row==edge(second));
        edges+=int(row.size());
        a.Producer=V::CoveRevision;
        assert(!V::Section(w,a).Valid());
    }
    const double initial=ms.front();
    std::sort(ms.begin(),ms.end());
    std::printf("seam_samples=%d first_pair/p50/p95_ms=%.4f/%.4f/%.4f peak_pair_bytes=%zu\n",
        edges,initial,ms[11],ms[22],peak);
}

struct Walk
{
    int Starts=0;
    double Forward=0.,Cross=0.,Resume=0.;
    bool Clear() const {return Starts>0 && std::min({Forward,Cross,Resume})>0.;}
};

// A view probe from the 48 m station, not a path up the wall. At x=48
// this follows actual 4 m edges. Trunk and stone disks are conservative
// plan-view blockers. Crowns, pilot, weather and rendering require Core.
static void Sight(const StockFixture& stand,double height)
{
    const double eye=height+1.72;
    const double slope=(stand.Base(48.,40.)-eye)/40.;
    double gap=1.e6,sky=-1.e6;
    int crest=0;
    for (int y=4;y<=80;y+=4)
    {
        const double z=stand.Base(48.,y);
        if (y<40) gap=std::min(gap,eye+slope*y-z);
        if ((z-eye)/y>sky) {sky=(z-eye)/y;crest=y;}
    }
    auto distance=[](double x,double y){return std::hypot(x-48.,y-std::clamp(y,0.,40.));};
    int trunks=0,rocks=0;
    for (const auto& a:stand.Trees) trunks+=distance(a.X,a.Y)<=2.26;
    for (const auto& a:stand.Stones)
    {
        if (distance(a.X,a.Y)>a.R+.20) continue;
        ++rocks;
        // Recover the stock rock and include its full radius in the
        // sight test. A nearby 2D disk alone cannot show occlusion.
        bool found=false;
        const auto get=[&](int k){return stand.Grid[k];};
        for (int i=7;i<=10;++i)
        for (int j=-1;j<=8;++j)
        {
            Coast::StoneSite s;
            if (!Coast::BoulderAt(stand.Field,i,j,true,get,s) || !V::BoulderSupported(8,s,get) ||
                std::hypot(s.X-a.X,s.Y-a.Y)>.5) continue;
            const double roll=s.Roll*std::numbers::pi/180.;
            const double z=stand.Ground(s.X,s.Y)-.15*s.Scale+.09458623*s.ScaleZ*std::cos(roll)+
                .07550971*s.ScaleY*std::sin(roll);
            const double dy=std::clamp((a.Y+slope*(z-eye))/(1.+slope*slope),0.,40.);
            const double clear=std::hypot(48.-a.X,dy-a.Y,eye+slope*dy-z)-a.R-.20;
            std::printf("stock sight stone (%.3f,%.3f) sphere clearance m=%.4f\n",a.X,a.Y,clear);
            found=true;
        }
        assert(found);
    }
    assert(gap>0. && !trunks);
    std::printf("48m sight to y=40 gap_m=%.3f trunks=%d stones=%d highest_angle_y=%d pitch_deg=%.3f\n",
        gap,trunks,rocks,crest,std::atan(sky)*180./std::numbers::pi);
}

static Walk Approach(const V::World& w,const Coast::Rill& r,const A::Passage& p,const auto& grid)
{
    const Coast::Field f=w.Field;
    const auto ground=[&](double x,double y){return *grid->UncutMetres(x,y);};
    StockFixture stand(w,[](const auto& s,const auto& height){return V::BoulderSupported(8,s,height);});
    if (U::Find(f,8)) Sight(stand,p.WalkEndM);
    auto sweep=[&](double x,double y,double x1,double y1)
    {
        const double u=x1-x,v=y1-y;
        const auto gap=[&](double a,double b)
        {
            const double t=std::clamp(((a-x)*u+(b-y)*v)/std::max(1.e-15,u*u+v*v),0.,1.);
            return std::hypot(a-x-t*u,b-y-t*v)-.44;
        };
        double clearance=500.;
        for (const auto& a:stand.Trees) clearance=std::min(clearance,gap(a.X,a.Y)-2.26);
        for (const auto& a:stand.Stones) clearance=std::min(clearance,gap(a.X,a.Y)-a.R-.20);
        return clearance;
    };
    const auto sample=[&](double x,double y)
    {
        const double h=ground(x,y);
        const auto site=*w.At(x,y);
        assert(std::abs(site.ElevationM-h)<1.e-10);
        assert(std::abs(stand.Ground(x,y)-h)<1.e-10);
        assert(h>1.2 && h<20. && site.NormalZ>=.85 && std::tan(site.SlopeRad)<=p.MaxGrade+1.e-10);
        const auto fitted=r.Vertex(f,x,y,h);
        assert(fitted.Bed==h && fitted.Depth<=0.);
    };
    int clear=0;
    for (int i=0;i<8;++i)
    {
        const double x=-2.5*(i/3),y=2.5*((i+1)%3-1);
        sample(x,y);
        if (sweep(x,y,x,y)>0.) ++clear;
    }
    for (int j=-2;j<=2;++j)
    for (int i=0;i<=192;++i) sample(.25*i,.25*j);
    for (int n=0;n<=100;++n)
    {
        sample(47.718,3.463*n/100.);
        sample(47.718+8.84*n/100.,3.463);
    }
    const double origin=sweep(0.,0.,0.,0.),walk=sweep(0.,0.,48.,0.);
    const double cross=sweep(47.718,0.,47.718,3.463),resume=sweep(47.718,3.463,56.558,3.463);
    assert(origin>0.);
    return {clear,walk,cross,resume};
}

static void Run(unsigned seed,bool sweep)
{
    const Coast::Field f{seed,512.,84.};
    const auto begin=Clock::now();
    const auto w=U::Generate(f);
    const auto generation=Elapsed(begin);
    assert(w.Valid() && w.Producer==U::Producer);
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest && !A::Matches(f,8,w.Producer,w.Digest));
    A::Passage strip{};
    assert(A::Checks::Strip(w,strip));
    const auto z=[&](int k){return grid->HeightCm(k);};
    const auto ground=[&](double x,double y)
    {
        const auto t=Coast::RillFace(x/4.,y/4.);
        const int k=V::Index(t.X+128,t.Y+128);
        return t.At(z(k),z(k+t.Step),z(k+257*t.Step))*.01;
    };
    const auto trace=Coast::TraceCreek(f,V::DrainageVersion,true,z);
    assert(trace.Count==w.Course.Count);
    Coast::Rill r;
    r.Build(f,trace,z,true,true,true);
    r.FocusRapids();
    std::vector<Coast::StoneSite> sites;
    const auto obstacles=Obstacles(w,r,&sites);
    r.Rocks=obstacles;
    Coast::Catchment basin;
    basin.Gather(trace,z);
    Coast::Discharge q;
    const auto fit=Clock::now();
    q.Build(f,r,ground,true,&trace,&basin);
    const double fitMs=Elapsed(fit);
    const auto walk=Approach(w,r,strip,grid);
    const auto& tip=r.Path[r.Count-1];
    std::printf("id=%u/%08x starts=%d clear=%d min=%.3f/%.3f/%.3f height=%.2f/%.2f/%.2f grade=%.5f "
        "mouth=%.2f,%.2f rock=%zu q=%.8f basin=%.0f sections=%zu gen_ms=%.3f fit_ms=%.3f\n",
        seed,w.Digest,walk.Starts,walk.Clear(),walk.Forward,walk.Cross,walk.Resume,
        strip.OriginM,ground(24.,0.),strip.WalkEndM,strip.MaxGrade,tip.X,tip.Y,obstacles.size(),
        q.Rate,q.AreaM2,q.Supply.size(),generation,fitMs);
    if (!U::Find(f,8))
    {
        assert(sweep && !U::Inspect(f,8,w,r,q));
        return;
    }
    assert(walk.Clear());
    for (const auto& site:sites)
    {
        const double depth=Seated(w,r,site);
        std::printf("post-carve stone (%.3f,%.3f) minimum basal burial m=%.6f\n",site.X,site.Y,depth);
        std::fflush(stdout);
        assert(depth>=.015);
    }
    const auto check=Clock::now();
    const auto pass=U::Inspect(f,8,w,r,q);
    const auto gate=Elapsed(check);
    assert(pass);
    assert(w.Cost.ThermalM3>0. && w.Cost.HydraulicM3>0. && std::abs(w.Cost.BalanceErrorM3)<1.e-6);
    int terrace=0;
    for (int y=-144;y<=144;++y) terrace+=ground(48.,y)<15.;
    std::printf("length=%.2f waterline=%.2f below15_samples=%d right_wall_z_48_40=%.2f "
        "spring=%.8f bank_margin=%.2f flux_err=%.9g inspect_ms=%.4f\n",tip.Along,Waterline(w),
        terrace,ground(48.,40.),q.Spring,pass->Route.BankClearanceM,pass->MaxFluxErrorM3s,gate);
    Fields(w);
    Seams(w);
    const auto repeated=U::Generate(f);
    assert(repeated.Nodes==w.Nodes && repeated.Digest==w.Digest && repeated.Field.Seed==seed);
    Coast::Rill rerun;
    rerun.Build(f,repeated.Course,z,true,true,true);
    rerun.FocusRapids();
    const auto rocks=Obstacles(repeated,rerun);
    rerun.Rocks=rocks;
    Coast::Discharge budget;
    budget.Build(f,rerun,ground,true,&repeated.Course,&basin);
    assert(budget.Supply==q.Supply && budget.Gains==q.Gains && U::Inspect(f,8,repeated,rerun,budget)==pass);
    assert(!U::Inspect(f,7,w,r,q) && !U::Inspect({seed+1,512.,84.},8,w,r,q));
    auto bad=w;
    ++bad.Nodes[V::Index(139,130)].Cm;
    assert(!U::Inspect(f,8,bad,r,q));
    bad=w; bad.Producer=V::CoveRevision;
    assert(!U::Inspect(f,8,bad,r,q));
    bad=w; bad.Course.Points[3].Index=0;
    assert(!U::Inspect(f,8,bad,r,q));
    auto broken=q;
    broken.Gains[3]=NAN;
    assert(!U::Inspect(f,8,w,r,broken));
    broken=q; broken.Supply[3]=0.;
    assert(!U::Inspect(f,8,w,r,broken));
    if (!obstacles.empty())
    {
        auto stale=obstacles;
        stale.front().Top+=.01;
        r.Rocks=stale;
        assert(!U::Inspect(f,8,w,r,q));
        r.Rocks={};
        assert(!U::Inspect(f,8,w,r,q));
        Coast::Discharge open;
        open.Build(f,r,ground,true,&trace,&basin);
        r.Rocks=obstacles;
        assert(!U::Inspect(f,8,w,r,open));
    }
    auto changed=r;
    changed.HalfTurnTangent[1]=NAN;
    assert(!U::Inspect(f,8,w,changed,q));
    changed=r;
    changed.Path[changed.Count/2].Y=0.;
    assert(!U::Inspect(f,8,w,changed,q));
}

int main(int argc,char** argv)
{
    const bool sweep=argc==2 && std::string_view(argv[1])=="--sweep";
    assert(argc==1 || sweep);
    assert(!U::Generate({205,1024.,84.}).Valid() && !U::Generate({205,512.,85.}).Valid());
    if (sweep) for (unsigned s=201;s<=224;++s) Run(s,true);
    else for (auto s:U::Studies) Run(s.Terrain.Seed,false);
    for (const auto& t:A::Candidates)
    {
        const Coast::Field f{t.Seed,512.,84.};
        const auto cove=V::GenerateCove(f);
        std::printf("legacy Cove %u waterline=%.2f right_wall_z_48_40=%.2f\n",
            t.Seed,Waterline(cove),cove.At(48.,40.)->ElevationM);
        assert(cove.Producer==V::CoveRevision && cove.Digest==t.Digest && !U::Find(f,8));
        assert(!U::Matches(f,8,cove.Producer,cove.Digest));
        assert(V::Generate(f).Digest==(t.Seed==1166?0xed5ba057u:t.Seed==31?0x03ce88fau:0x29f974d6u));
        assert(TerraTest::Survey(t.Seed).Digest==(t.Seed==1166?0x84a44bd3u:t.Seed==31?0x4cd81ce2u:0x9ca87814u));
    }
    std::puts("PASS Uplands, stock approaches, signed river sections, field seams and legacy controls");
}
