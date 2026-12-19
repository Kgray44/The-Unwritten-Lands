// Build with the Core headers from 3dda7175 or later. The fixed FitCourse
// endpoints, ValleyGrid and Biosphere StockFixture are all required.
#include "Verdant/Terra/CoveArrival.h"
#include "Survey.h"
#include "Verdant/Terra/BoulderSupport.h"
#include "Verdant/ValleyGrid.h"
#include "../Biosphere/StockFixture.h"
#include <cstdio>
#include <chrono>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace V=Terra::Valley;
namespace A=V::Arrival;
using Clock=std::chrono::steady_clock;

static double Elapsed(Clock::time_point start)
{
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}

// Reconstruct Creek.cpp's obstacle from the supported sites and the
// serialized SM_BoulderFit bounds, without reusing a prior world's rock.
static std::vector<Coast::ChannelRock> Obstacles(const V::World& w,const Coast::Rill& r)
{
    std::vector<Coast::ChannelRock> result;
    const auto z=[&](int k){return w.HeightCm(k);};
    int count=0;
    for (int j=-93;j<93;++j)
    for (int i=-93;i<93;++i)
    {
        Coast::StoneSite s;
        if (!Coast::BoulderAt(w.Field,i,j,true,z,s) || !V::BoulderSupported(8,s,z)) continue;
        ++count;
        const auto base=r.Vertex(w.Field,s.X,s.Y,.01*s.GroundCm);
        if (!(base.Depth>0. || base.Gravel>0.)) continue;
        bool visited=false;
        for (int k=0;k<r.Count;++k)
            if (std::abs(i-int(std::floor(r.Path[k].X/5.5)))<=2 &&
                std::abs(j-int(std::floor(r.Path[k].Y/5.5)))<=2) visited=true;
        assert(visited);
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
        result.push_back({s.X+x*std::cos(yaw)-side*std::sin(yaw),
            s.Y+x*std::sin(yaw)+side*std::cos(yaw),std::cos(yaw),std::sin(yaw),ex,by,top});
    }
    assert(count==(w.Field.Seed==1166?1542:w.Field.Seed==31?1329:1339));
    assert(result.size()==1);
    const auto& o=result.front();
    std::printf("stones=%d fitted=%zu rock_xy=%.8f,%.8f top=%.8f\n",count,result.size(),o.X,o.Y,o.Top);
    return result;
}

static void Run(unsigned seed)
{
    const Coast::Field f{seed,512.,84.};
    const auto start=Clock::now();
    const auto w=V::GenerateCove(f);
    const double generation=Elapsed(start);
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest && A::Matches(f,8,w.Producer,w.Digest));
    assert(!A::Matches(f,7,w.Producer,w.Digest) && !A::Matches(f,8,V::Revision,w.Digest));
    assert(!A::Find({seed,1024.,84.},8) && !A::Find({seed,512.,85.},8));
    for (auto other:A::Candidates)
        if (seed!=other.Seed) assert(!A::Matches(f,8,w.Producer,other.Digest));
    int dry=0,out=0;
    for (int k=0;k<V::Count;++k)
    {
        const auto& n=w.Nodes[k];
        if (n.Cm<=0) {out+=n.AreaM2;continue;}
        ++dry;
        assert(n.Receiver>=0 && n.Receiver<V::Count && w.HeightCm(n.Receiver)<n.Cm);
        assert(n.AreaM2>=16 && w.Nodes[n.Receiver].AreaM2>=n.AreaM2);
    }
    assert(dry*16==out);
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
    const auto obstacles=Obstacles(w,r);
    r.Rocks=obstacles;
    Coast::Catchment basin;
    basin.Gather(trace,z);
    Coast::Discharge q;
    const auto fit=Clock::now();
    q.Build(f,r,ground,true,&trace,&basin);
    const double fitMs=Elapsed(fit);
    assert(q.End && q.Rate>0.);
    double residual=0.;
    for (int n=0;n<q.End*q.Subdivisions;++n)
    {
        const auto s=Coast::Discharge::Sample(f,r,ground,n/q.Subdivisions,double(n%q.Subdivisions)/q.Subdivisions);
        residual=std::max(residual,std::abs(s.Flow(q.Gains[n])*q.VelocityUnit-q.Supply[n]));
    }
    assert(residual<.0001 && std::is_sorted(q.Supply.begin(),q.Supply.end()));
    const auto& tip=r.Path[r.Count-1];
    std::printf("seed=%u digest=%08x trace=%d fitted=%d length=%.3f mouth=%.4f,%.4f,%.8f area=%.0f "
        "spring=%.8f mid=%.8f outlet=%.8f sections=%zu error=%.9g gen_ms=%.4f fit_ms=%.4f\n",
        seed,w.Digest,trace.Count,r.Count,tip.Along,tip.X,tip.Y,tip.Z,q.AreaM2,q.Spring,q.Target(.5*q.End),q.Rate,
        q.Supply.size(),residual,generation,fitMs);
    const auto passage=A::Inspect(f,8,w,r,q);
    assert(passage);
    assert(!A::Inspect(f,7,w,r,q));
    const Coast::Field otherField{seed==31?109u:31u,512.,84.};
    assert(!A::Inspect(otherField,8,w,r,q));
    std::printf("admit=%d grade=%.7f margin=%.3f peak=%.3f low=%.3f\n",int(bool(passage)),
        passage->MaxGrade,passage->BankClearanceM,passage->HighestM,passage->LowestM);
    StockFixture stand(w,[](const auto& s,const auto& height){return V::BoulderSupported(8,s,height);});
    auto contact=[&](double x,double y)
    {
        double tree=500.,rock=500.;
        for (auto a:stand.Trees) tree=std::min(tree,std::hypot(x-a.X,y-a.Y));
        for (auto b:stand.Stones) rock=std::min(rock,std::hypot(x-b.X,y-b.Y)-b.R);
        const auto a=w.At(x,y);
        std::printf("x=%.3f y=%.3f z=%.5f grade=%.3f bank=%.3f tree=%.3f rock=%.3f\n",
            x,y,ground(x,y),std::tan(a->SlopeRad),stand.BankDistance(x,y),tree,rock);
    };
    contact(0.,0.);
    contact(48.,0.);
    contact(47.718,3.463);
    contact(56.558,3.463);
    assert(passage && passage->OriginM==9. && passage->WalkEndM==ground(48.,0.));
    const auto& p=*passage;
    // Continuous disc sweeps against the stock fixture, using the same
    // conservative envelopes as CoveMask. Native occupancy still wins.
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
        assert(std::abs(site.ElevationM-h)<1.e-10 && std::abs(*grid->UncutMetres(x,y)-h)<1.e-10);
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
        else std::printf("conservative stock mask intersects offset %d at %.1f,%.1f m\n",i,x,y);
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
    assert(clear==(seed==1166?7:8) && origin>0. && walk>0. && cross>0. && resume>0.);
    std::printf("clear starts=%d/8 origin=%.4f walk=%.4f cross=%.4f resume=%.4f m\n",
        clear,origin,walk,cross,resume);

    // Verify the exact grade and extrema in both halves of every cell.
    double maxGrade=0.,lowest=100.,highest=-100.;
    for (int j=A::South;j<A::North;j+=4)
    for (int i=A::West;i<A::East;i+=4)
    {
        for (int a:{1,3}) maxGrade=std::max(maxGrade,std::tan(w.At(i+a,j+a)->SlopeRad));
        for (int a:{0,4}) for (int b:{0,4})
        {
            const double h=ground(i+a,j+b);
            lowest=std::min(lowest,h);
            highest=std::max(highest,h);
        }
    }
    assert(std::abs(maxGrade-p.MaxGrade)<1.e-10 && highest==p.HighestM && lowest==p.LowestM);
    const auto replay=V::GenerateCove(f);
    assert(replay.Nodes==w.Nodes && A::Inspect(f,8,replay,r,q)==passage);
    const auto legacy=TerraTest::Survey(seed);
    const auto previous=V::Generate(f);
    assert(legacy.Digest==(seed==1166?0x84a44bd3u:seed==31?0x4cd81ce2u:0x9ca87814u));
    assert(previous.Digest==(seed==1166?0xed5ba057u:seed==31?0x03ce88fau:0x29f974d6u));
    assert(!A::Inspect(f,8,previous,r,q) && !A::Matches(f,8,w.Producer,previous.Digest));
    auto changed=w;
    ++changed.Nodes[V::Index(128,128)].Cm;
    assert(!A::Inspect(f,8,changed,r,q));
    changed=w; ++changed.Course.Points[2].Index;
    assert(!A::Inspect(f,8,changed,r,q));
    auto wrongRock=obstacles;
    wrongRock[0].X=300.;
    r.Rocks=wrongRock;
    assert(!A::Inspect(f,8,w,r,q));
    r.Rocks=obstacles;
    auto broken=q;
    broken.Supply.pop_back();
    assert(!A::Inspect(f,8,w,r,broken));
    broken=q; broken.Gains[2]=NAN;
    assert(!A::Inspect(f,8,w,r,broken));
    broken=q; broken.Supply[5]=0.;
    assert(!A::Inspect(f,8,w,r,broken));
    broken=q; broken.Supply.back()=broken.Rate+=.01;
    assert(!A::Inspect(f,8,w,r,broken));
    const auto restore=r.Path[r.Count/2];
    r.Path[r.Count/2].Y=0.;
    r.Path[r.Count/2].X=4.;
    assert(!A::Inspect(f,8,w,r,q));
    r.Path[r.Count/2]=restore;
    r.Rocks={};
    assert(!A::Inspect(f,8,w,r,q));
    Coast::Discharge open;
    open.Build(f,r,ground,true,&trace,&basin);
    r.Rocks=obstacles;
    // Same outlet on two seeds. Reject the open profile even there.
    assert(open.Gains!=q.Gains && !A::Inspect(f,8,w,r,open));
    if (seed!=109) assert(std::abs(open.Rate-q.Rate)<1.e-9);
    const auto location=r.Path[r.Count/2];
    r.Path[r.Count/2].X=NAN;
    assert(!A::Inspect(f,8,w,r,q));
    r.Path[r.Count/2]=location;
    const auto freshTrace=Coast::TraceCreek(f,7,true,z);
    Coast::Rill again;
    again.Build(f,freshTrace,z,true,true,true);
    again.FocusRapids();
    again.Rocks=obstacles;
    Coast::Discharge second;
    second.Build(f,again,ground,true,&freshTrace,&basin);
    assert(second.Supply==q.Supply && second.Gains==q.Gains && A::Inspect(f,8,w,again,second)==passage);
    std::vector<double> ms;
    for (int i=0;i<21;++i)
    {
        const auto t=Clock::now();
        const auto result=A::Inspect(f,8,w,r,q);
        ms.push_back(Elapsed(t));
        assert(result==passage);
    }
    std::sort(ms.begin(),ms.end());
    std::printf("gate p50/p95/max_ms=%.4f/%.4f/%.4f open=%.8f dry=%d seaward=%d m2\n",
        ms[10],ms[19],ms.back(),open.Rate,dry,out);
}
int main()
{
    assert(!A::Find({32,512.,84.},8));
    for (unsigned seed:{1166u,31u,109u}) Run(seed);
    std::puts("PASS three exact Cove identities, starts, W and D, inland resume, supported drainage and legacy controls");
}
