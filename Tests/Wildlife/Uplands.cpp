// Offline Uplands preflight. Add Source/UnwrittenLands to the include path.
// No menu selection, actor, saved seats or access to a live game.
// Core still owns collision sweeps, the winning water body and the census.
#include "../../Source/UnwrittenLands/Wildlife/WildCove.h"
#include "../../Source/UnwrittenLands/Verdant/Terra/Ravines.h"
#include "../../Source/UnwrittenLands/Hydrology/Section.h"
// Reuse Terra's physical obstacle reconstruction in creek traversal order.
// Other private probes in this fixture are standalone file-local functions.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4505)
#endif
#include "../Verdant/Terra/UplandsFixture.h"
#ifdef _MSC_VER
#pragma warning(pop)
#endif

namespace C=Wilds::Cove;

struct Contact
{
    double Bed,Grade,Depth,VX,VY;
    bool Clear;
};

// Inland BedAt replay only. Evaluate the same 25 cm face with fitted
// per-node currents, quantized runoff and rock slip before local sampling.
// Discharge is projected separately and never inferred from point speed.
static Contact At(const StockFixture& stand,const Coast::Discharge& flow,double x,double y,double wet)
{
    const auto& r=stand.River;
    const auto face=Coast::RillFace(x/r.Pitch,y/r.Pitch);
    struct Node {float Bed,X,Y;double Stage,Gain;};
    const auto node=[&](int i,int j)
    {
        const double u=i*r.Pitch,v=j*r.Pitch;
        auto p=r.Vertex(stand.Field,u,v,stand.Base(u,v));
        flow.Apply(r,p,1,r.Count-1);
        const float z=float(100.*(p.Bed+p.Depth)),d=float(100.*p.Depth);
        const double rise=wet*3.*std::round(std::clamp(d/11.f,0.f,1.f)*255.f)/255.;
        return Node{z-d,float(p.VX*100.),float(p.VY*100.),z+rise,Coast::WetAreaGain(d*.01)};
    };
    const auto a=node(face.X,face.Y),b=node(face.X+face.Step,face.Y),c=node(face.X,face.Y+face.Step);
    const double bed=.01*face.At(a.Bed,b.Bed,c.Bed),stage=.01*face.At(a.Stage,b.Stage,c.Stage);
    const double grade=.01*std::hypot(a.Bed-b.Bed,a.Bed-c.Bed)/r.Pitch;
    const double gain=.01*Coast::ChannelScale(wet,face.At(a.Gain,b.Gain,c.Gain));
    double vx=gain*face.At(a.X,b.X,c.X),vy=gain*face.At(a.Y,b.Y,c.Y);
    bool clear=true;
    for (const auto& rock:r.Rocks)
        if (!rock.Constrain(x,y,stage,r.Pitch,vx,vy)) {clear=false; break;}
    return {bed,grade,stage-bed,vx,vy,clear};
}

struct Point {double X,Y;};
static bool Apart(const std::vector<Point>& sites,double x,double y,double gap)
{
    for (auto s:sites) if (std::hypot(s.X-x,s.Y-y)<gap) return false;
    return true;
}

static void River(const V::World& world,const StockFixture& stand,const Coast::Discharge& flow,double wet)
{
    const auto& r=stand.River;
    std::vector<Point> banks,schools;
    for (int i=1;i<r.Count;++i)
    {
        const auto& a=r.Path[i-1];
        const auto& b=r.Path[i];
        const double x=(a.X+b.X)*.5,y=(a.Y+b.Y)*.5;
        const double length=std::hypot(b.X-a.X,b.Y-a.Y);
        const double dx=(b.X-a.X)/length,dy=(b.Y-a.Y)/length;
        if (banks.size()<6 && Apart(banks,x,y,12.5))
        for (double offset:{2.7,-2.7,3.9,-3.9})
        {
            const double u=x-offset*dy,v=y+offset*dx;
            const auto p=At(stand,flow,u,v,wet);
            if (p.Bed<1.9 || p.Depth>0. || !p.Clear) continue;
            double nearRoot;
            const auto c=C::Read(world,u,v,{p.Bed,p.Grade,stand.Cover(u,v,nearRoot),2.35,true});
            if (c && Wilds::Fitness(Wilds::Lantern,*c)>.105) {banks.push_back({u,v});break;}
        }
        if (schools.size()>=7 || !Apart(schools,x,y,6.25)) continue;
        for (double offset:{0.,-.26,.26,-.53,.53})
        {
            const double u=x-offset*dy,v=y+offset*dx;
            const auto p=At(stand,flow,u,v,wet);
            if (!p.Clear || p.Bed<1.25 || p.Depth<.145) continue;
            Wilds::SiteConditions c{};
            c.Current=std::hypot(p.VX,p.VY);
            c.Depth=p.Depth;
            if (Wilds::Fitness(Wilds::Trout,c)<.075) continue;
            const auto q=Confluence::ProjectSection<Coast::RillPoint>({r.Path.data(),size_t(r.Count)},
                flow.Supply,Coast::Discharge::Subdivisions,u,v,wet);
            assert(C::Fitted(r.Count,q.Segment,q.RateM3s));
            assert(std::abs(q.RateM3s-flow.Target(q.Segment+q.Fraction)*Coast::Supply(wet))<1.e-9);
            bool fits=true;
            for (double along:{-.59,0.,.59})
            for (double side:{-.32,0.,.32})
            {
                const auto edge=At(stand,flow,u+along*dx-side*dy,v+along*dy+side*dx,wet);
                fits &= edge.Clear && edge.Depth>=.115 && edge.Bed>1.2;
            }
            if (!fits) continue;
            schools.push_back({u,v});
            const auto& start=r.Path[q.Segment];
            const auto& end=r.Path[q.Segment+1];
            const double ex=end.X-start.X,ey=end.Y-start.Y;
            const double along=(ex*p.VX+ey*p.VY)/std::hypot(ex,ey);
            std::printf("trout wet=%.0f xy=%.3f,%.3f reach=%d supply_m3s=%.7f bed_m=%.3f "
                "depth_m=%.3f along_mps=%.4f speed_mps=%.4f\n",
                wet,u,v,q.Segment,q.RateM3s,p.Bed,p.Depth,along,c.Current);
            break;
        }
    }
    assert(schools.size()==7 && banks.size()==6);
    std::printf("seed=%u wet=%.0f eligible_trout=%zu eligible_banks=%zu first_bank=%.3f,%.3f\n",
        world.Field.Seed,wet,schools.size(),banks.size(),banks.front().X,banks.front().Y);
}

static void Land(const V::World& w,const StockFixture& stand,const Coast::Discharge& flow)
{
    // Physical stock fixture only. A dry, shaded boulder is a potential
    // perch until the native component trace and launch sweep qualify it.
    const auto f=w.Field;
    const auto cm=[&](int i){return w.HeightCm(i);};
    const auto read=[&](double x,double y)
    {
        const auto site=w.At(x,y);
        assert(site);
        double nearRoot;
        const double shade=stand.Cover(x,y,nearRoot);
        const auto p=stand.BankDistance(x,y)<12. ? At(stand,flow,x,y,1.) :
            Contact{site->ElevationM,std::tan(site->SlopeRad),0.,0.,0.,true};
        return C::Read(w,x,y,{p.Bed,p.Grade,shade,2.35,p.Clear && p.Bed>=2.8 && p.Depth<=0.});
    };
    std::vector<Point> meadow,brush,perches;
    for (int i=0;i<112;++i)
    {
        const double x=(i<24?3.:-32.)+(i<24?15.:105.)*Coast::Unit(f.Seed,i,0,641);
        const double y=(i%2 ? -1.:1.)*((i<24?2.:3.)+(i<24?4.:54.)*Coast::Unit(f.Seed,i,0,642));
        const auto c=read(x,y);
        if (!c) continue;
        if (meadow.size()<7 && Apart(meadow,x,y,6.6) && Wilds::Fitness(Wilds::Copper,*c)>.104)
            meadow.push_back({x,y});
        if (brush.size()<3 && Apart(brush,x,y,23.) && Apart(meadow,x,y,1.8) &&
            Wilds::Fitness(Wilds::Rabbit,*c)>=.071) brush.push_back({x,y});
    }
    for (int i=-20;i<20;++i)
    for (int j=-20;j<20;++j)
    {
        Coast::StoneSite s;
        if (!Coast::BoulderAt(f,i,j,true,cm,s) || !V::BoulderSupported(8,s,cm) ||
            std::hypot(s.X,s.Y)>105. || s.GroundCm<300. || !Apart(perches,s.X,s.Y,15.5)) continue;
        const auto c=read(s.X,s.Y);
        if (c && Wilds::Fitness(Wilds::Thrush,*c)>=.065) perches.push_back({s.X,s.Y});
    }
    int shores=0;
    for (int y:{0,-75,80})
        for (int x=12;x<=int(.88*f.Radius);x+=5)
            if (stand.Base(x,y)<=-5.) {++shores;break;}
    assert(shores==3 && !perches.empty() && meadow.size()==7 && brush.size()==3);
    std::printf("seed=%u shores=%d potential_perches=%zu copper=%zu brush=%zu first_meadow=%.3f,%.3f "
        "first_brush=%.3f,%.3f\n",f.Seed,shores,perches.size(),meadow.size(),brush.size(),
        meadow.front().X,meadow.front().Y,brush.front().X,brush.front().Y);
}

static void Replay(const U::Study& study)
{
    const Coast::Field f{study.Terrain.Seed,512.,84.};
    auto world=U::Generate(f);
    assert(C::Reference(&world,1) && !C::Reference(&world,2));
    assert(!A::Matches(f,8,world.Producer,world.Digest));
    for (const auto& other:U::Studies)
    {
        world.Digest=other.Terrain.Digest;
        assert(C::Reference(&world,1)==(other.Terrain.Seed==f.Seed));
    }
    world.Digest=study.Terrain.Digest;
    world.Producer=V::Ravines::Producer;
    assert(!C::Reference(&world,1));
    world.Producer=U::Producer;
    assert(C::Reference(&world,1));
    StockFixture stand(world,[](const auto& s,const auto& z){return V::BoulderSupported(8,s,z);},true);
    auto& river=stand.River;
    river.FocusRapids();
    const auto rocks=Obstacles(world,river);
    river.Rocks=rocks;
    Coast::Catchment basin;
    basin.Gather(world.Course,[&](int k){return world.HeightCm(k);});
    Coast::Discharge flow;
    flow.Build(f,river,[&](double x,double y){return stand.Base(x,y);},true,&world.Course,&basin);
    const auto check=U::Inspect(f,8,world,river,flow);
    assert(check && check->MaxFluxErrorM3s<.0001);
    std::printf("seed=%u digest=%08x points=%d obstacles=%zu sections=%zu spring=%.9f outlet=%.9f "
        "max_residual=%.9f\n",f.Seed,world.Digest,river.Count,rocks.size(),flow.Supply.size(),
        flow.Spring,flow.Rate,check->MaxFluxErrorM3s);
    Land(world,stand,flow);
    for (double wet:{0.,1.}) River(world,stand,flow,wet);
    // Positive targets alone are insufficient. Corrupt a gain while
    // retaining its nominal supply and verify the signed fit is rejected.
    flow.Gains[flow.Supply.size()/2]*=.5;
    assert(!U::Inspect(f,8,world,river,flow));
}

int main()
{
    static_assert(U::Producer==0x54530104u);
    const auto ravine=V::Ravines::Generate({205,512.,84.});
    assert(ravine.Valid() && ravine.Digest==V::Ravines::Signature && !C::Reference(&ravine,1));
    for (const auto& study:U::Studies) Replay(study);
    std::puts("PASS Uplands wildlife, Ravines excluded");
}
