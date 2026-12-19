// Eligibility census, not a route or population owner. BookRoute.cpp 06d9547c.
// Ordinary 4 m worlds only, island coordinates in metres. Test all ranks,
// including the alternatives the live selector skips after its first hit.
#include "WoodlandFixture.h"
#include "Verdant/Journey.h"
#include "Hydrology/Section.h"
#include <memory>

namespace
{
namespace Route=Verdant::CoveSelection;
using Point=FVector;
using Stand=WoodlandFixture;
constexpr double Probe=.07;
double Dot(Point a,Point b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
double Sq(Point a){return Dot(a,a);}
double Unit(double x){return std::clamp(x,0.,1.);}

// Closest points of two segments. Endpoints also handle parallel segments.
double Separation(Point p,Point q,Point a,Point b)
{
    const Point u=q-p,v=b-a,w=p-a;
    const double uu=Sq(u),vv=Sq(v),uv=Dot(u,v),uw=Dot(u,w),vw=Dot(v,w);
    assert(uu>0. && vv>0.);
    const double det=uu*vv-uv*uv;
    const double s=det>0.?Unit((uv*vw-vv*uw)/det):0.;
    const double t=Unit((s*uv+vw)/vv);
    return Sq(w+u*Unit((t*uv-uw)/uu)-v*t);
}

bool Triangle(Point p,Point q,Point a,Point b,Point c)
{
    if (std::min(p.Z,q.Z)>std::max({a.Z,b.Z,c.Z})+Probe) return false;
    const Point n=((b-a)^(c-a)).GetSafeNormal();
    const double start=Dot(p-a,n),end=Dot(q-a,n);
    if (std::min(start,end)>Probe || std::max(start,end)<-Probe) return false;
    const double t=start==end?0.:Unit(start/(start-end));
    const Point foot=p+(q-p)*t;
    if (Dot((b-a)^(foot-a),n)>=0. && Dot((c-b)^(foot-b),n)>=0. &&
        Dot((a-c)^(foot-c),n)>=0.) return true;
    return std::min({Separation(p,q,a,b),Separation(p,q,b,c),Separation(p,q,c,a)})<=Probe*Probe;
}

bool TerrainHit(const Stand& s,Point p,Point q)
{
    const auto cell=[](double x){return int(std::floor(x/4.));};
    for (int j=cell(std::min(p.Y,q.Y)-Probe);j<=cell(std::max(p.Y,q.Y)+Probe);++j)
    for (int i=cell(std::min(p.X,q.X)-Probe);i<=cell(std::max(p.X,q.X)+Probe);++i)
    {
        const int n=s.Patches.contains({i,j})?s.River.Divisions:1;
        const double step=4./n;
        const auto point=[&](int x,int y){
            const int u=i*n+x,v=j*n+y;
            const double z=n==1?s.Grid.at((v+128)*257+128+u):s.Node(u,v).value();
            return Point{u*step,v*step,z*.01};
        };
        for (int y=0;y<n;++y) for (int x=0;x<n;++x)
        {
            const auto a=point(x,y),b=point(x+1,y),c=point(x,y+1);
            if (Triangle(p,q,a,b,c) || Triangle(p,q,point(x+1,y+1),c,b)) return true;
        }
    }
    return false;
}

struct Capsule { Point A,B; double R; };
#include "SiteHull.inl" // python -B SiteHull.py > SiteHull.inl (ASCII)
struct Box
{
    Point Center,Forward,Right,Up,Extent,Origin,Scale;
    bool Convex(Point p,Point q) const
    {
        std::array<Point,std::size(Vertices)> v;
        for (size_t j=0;j<v.size();++j)
        {
            const auto& x=Vertices[j];
            v[j]=Origin+Forward*(x.X*Scale.X)+Right*(x.Y*Scale.Y)+Up*(x.Z*Scale.Z);
        }
        bool inside=true;
        for (const auto& f:Faces)
        {
            const Point a=v[f[0]],b=v[f[1]],c=v[f[2]];
            if (Triangle(p,q,a,b,c)) return true;
            if (Dot((b-a)^(c-a),p-a)>0.) inside=false;
        }
        return inside;
    }
};
struct StaticScene
{
    const Stand& S;
    std::vector<Capsule> Trunks;
    std::vector<Box> Stones;
    explicit StaticScene(const Stand& s):S(s)
    {
        for (const auto& tree:s.Parents)
        {
            if (Art::Find(tree.Form)->Intent!=Art::Collision::ExistingProxy) continue;
            const double a=tree.Yaw*std::numbers::pi/180.;
            const Point center=Point(tree.X,tree.Y,tree.Z)+tree.Scale*Point(
                .04*std::cos(a)+.02*std::sin(a),.04*std::sin(a)-.02*std::cos(a),1.99);
            const Point half(0.,0.,2.175*tree.Scale);
            Trunks.push_back({center-half,center+half,.16*tree.Scale});
        }
        const auto height=[&](int k){return s.Grid.at(k);};
        for (int j=-93;j<93;++j) for (int i=-93;i<93;++i)
        {
            Coast::StoneSite r;
            if (!Coast::BoulderAt(s.Field,i,j,true,height,r) || !V::BoulderSupported(8,r,height)) continue;
            const double a=r.Yaw*std::numbers::pi/180.,b=r.Roll*std::numbers::pi/180.;
            const Point forward(std::cos(a),std::sin(a),0.);
            const Point right(-std::sin(a)*std::cos(b),std::cos(a)*std::cos(b),-std::sin(b));
            const Point up=forward^right;
            const auto& disk=s.Stones.at(Stones.size());
            const double seat=s.Ground(r.X,r.Y)-.15*r.Scale;
            const double z=seat-.07550971984863281*r.ScaleY*right.Z+
                .09458621978759766*r.ScaleZ*up.Z;
            Stones.push_back({Point(disk.X,disk.Y,z),forward,right,up,
                Point(Stand::Ex*r.Scale,Stand::Ey*r.ScaleY,Stand::Ez*r.ScaleZ),
                Point(r.X,r.Y,seat),Point(r.Scale,r.ScaleY,r.ScaleZ)});
        }
        assert(int(Stones.size())==s.Boulders);
    }
    bool Eye(Point p) const
    {
        for (const auto& r:S.Stones)
        {
            const double x=p.X-r.X,y=p.Y-r.Y;
            if (x*x+y*y<(r.R+.28)*(r.R+.28)) return true;
        }
        return false;
    }
    bool Wood(Point p,Point q) const
    {
        for (const auto& t:Trunks)
        {
            if (std::abs(t.A.X-p.X)>12. || std::abs(t.A.Y-p.Y)>12.) continue;
            if (Separation(p,q,t.A,t.B)<=(Probe+t.R)*(Probe+t.R)) return true;
        }
        return false;
    }
    // Cull against padded oriented boxes before testing the original convex hull.
    // Shingle contributes only to Eye. It does not block visibility.
    bool Stone(Point p,Point q) const
    {
        for (const auto& b:Stones)
        {
            const Point v=p-b.Center;
            const double pad=Probe+std::max({b.Extent.X,b.Extent.Y,b.Extent.Z})*1.733;
            if (std::abs(v.X)>11.+pad || std::abs(v.Y)>11.+pad) continue;
            double lo=0.,hi=1.;
            const auto test=[&](Point axis,double extent){
                const double d=Dot(q-p,axis),origin=Dot(v,axis),r=extent+Probe;
                if (d==0.) return std::abs(origin)<=r;
                const double a=(-r-origin)/d,c=(r-origin)/d;
                lo=std::max(lo,std::min(a,c));
                hi=std::min(hi,std::max(a,c));
                return lo<=hi;
            };
            if (test(b.Forward,b.Extent.X) && test(b.Right,b.Extent.Y) && test(b.Up,b.Extent.Z) && b.Convex(p,q)) return true;
        }
        return false;
    }
};

enum Kind { Forest,Hillside,Edge };
struct Result
{
    size_t Count;
    unsigned First;
    bool operator==(const Result&) const=default;
};
Result Land(const W::World& world,const StaticScene& scene,Kind kind)
{
    const auto& s=scene.S;
    const bool forest=kind==Forest,margin=kind==Edge;
    const char* name=forest?"Stand":margin?"Margin":"Slope";
    unsigned first=65536;
    int eligible=0,edge=0,disk=0,thin=0,close=0,floor=0,hill=0,trunk=0,box=0,pass=0;
    std::set<std::pair<int,int>> occupied;
    for (unsigned i=0;i<65536;++i)
    {
        const unsigned key=(i*27581u+world.Digest+(forest?0x1e47u:0xc381u))&65535u;
        const double x=4.*(int(key%256)-128),y=4.*(int(key/256)-128);
        if (std::abs(x)>438. || std::abs(y)>438. || x*x+y*y<140.*140.) continue;
        const auto site=world.At(x,y);
        if (!site || site->ElevationM<1.4 || site->ChannelM<16.) continue;
        const double grade=std::tan(site->SlopeRad);
        const auto h=Verdant::Wildwood::Habitat(world.Field,x,y,site->ElevationM,grade,site->Moisture);
        if (forest && !(h.Woods>.84 && grade<.28)) continue;
        if (kind==Hillside && !(grade>.38 && grade<.74 && site->ElevationM>12.)) continue;
        if (margin && !(h.Meadow>.58 && grade<.22 && site->CoastM>30.)) continue;
        ++eligible;
        if (margin)
        {
            bool transition=false;
            for (const double dx:{-12.,12.})
            {
                const auto near=world.At(x+dx,y);
                if (!near || near->ElevationM<1.4 || near->ChannelM<16.) continue;
                transition|=Verdant::Wildwood::Habitat(world.Field,x+dx,y,near->ElevationM,
                    std::tan(near->SlopeRad),near->Moisture).Meadow<.42;
            }
            if (!transition){++edge;continue;}
        }
        const Point normal(site->NormalX,site->NormalY,0.);
        const Point down=Sq(normal)<1.e-8?Point{}:normal.GetSafeNormal();
        Point q(x,y,site->ElevationM);
        Point p=q+down*(margin?1.23:forest?4.60:10.20);
        if (margin) p.Z+=1.68;
        else
        {
            if (down.IsNearlyZero()){++floor;continue;}
            p.Z=s.Ground(p.X,p.Y)+1.58;
            q.Z+=.24;
        }
        // Reorder commutative rejects for diagnostics. Do cheap tests first.
        if (scene.Eye(p)){++disk;continue;}
        int count=0;
        bool inside=false;
        for (const auto& parent:s.Parents)
        {
            const double d=Sq({p.X-parent.X,p.Y-parent.Y,0.});
            inside|=d<1.;
            count+=d<=144.;
        }
        if (forest && inside){++close;continue;}
        if (forest && count<4){++thin;continue;}
        bool clear=true;
        const int steps=margin?1:48;
        for (int j=0;j<steps;++j)
        {
            const Point a=p+(q-p)*(double(j)/steps);
            if (s.Ground(a.X,a.Y)+(j==0?.84:.05)>a.Z){clear=false;break;}
        }
        if (!clear){++floor;continue;}
        if (!margin && TerrainHit(s,p,q)){++hill;continue;}
        if (!margin && scene.Wood(p,q)){++trunk;continue;}
        if (!margin && scene.Stone(p,q))
        {
            if (!pass) std::printf("  %s earlier rock i=%u grid=%u\n",name,i,key);
            ++box;
            continue;
        }
        first=std::min(i,first);
        occupied.emplace(int(std::floor(x/48.)),int(std::floor(y/48.)));
        if (++pass<=2) std::printf("  %s i=%u grid=%u eye=%.3f,%.3f,%.3f target=%.0f,%.0f,%.3f "
            "grade=%.4f woods=%.4f meadow=%.4f trees12=%d\n",
            name,i,key,p.X,p.Y,p.Z,x,y,q.Z,grade,h.Woods,h.Meadow,count);
    }
    assert(eligible==edge+disk+close+thin+floor+hill+trunk+box+pass);
    std::printf("%s suitable=%d notEdge=%d eye=%d inside=%d sparse=%d floor=%d terrain=%d trunk=%d "
        "convex=%d pass=%d patches=%zu\n",name,eligible,edge,disk,close,thin,floor,hill,trunk,box,pass,occupied.size());
    return {size_t(pass),first};
}

struct Surface { double Stage,Depth; };
Surface Water(const Stand& s,Point p,double wet)
{
    const double pitch=100.*s.River.Pitch;
    const auto f=Coast::RillFace(p.X*100./pitch,p.Y*100./pitch);
    if (!s.Node(f.X,f.Y) || !s.Node(f.X+f.Step,f.Y) || !s.Node(f.X,f.Y+f.Step)) return {};
    const auto read=[&](int i,int j){
        const double x=i*s.River.Pitch,y=j*s.River.Pitch;
        const auto v=s.River.Vertex(s.Field,x,y,s.Base(x,y));
        const float depth=float(v.Depth*100.);
        const double rise=wet*3.*std::round(std::clamp(depth/11.f,0.f,1.f)*255.f)/255.;
        return Surface{float((v.Bed+v.Depth)*100.)+rise,depth+rise};
    };
    const auto a=read(f.X,f.Y),b=read(f.X+f.Step,f.Y),c=read(f.X,f.Y+f.Step);
    const double z=f.At(a.Stage,b.Stage,c.Stage)*.01;
    return {z,f.At(a.Depth,b.Depth,c.Depth)>0.?z-s.Ground(p.X,p.Y):0.};
}

Result Bend(const W::World& w,const StaticScene& scene,const Coast::Discharge& fit,double wet)
{
    const auto& s=scene.S;
    const auto& path=s.Course;
    int previous=-2,runs=0,bends=0,water=0,dry=0,terrain=0,trunk=0,stone=0;
    std::map<unsigned,int,std::greater<unsigned>> winners;
    for (int k=path.Num()/2;k<path.Num()-6;++k)
    {
        const unsigned key=Coast::Scramble(w.Digest^unsigned(k)^0x3ed1102bu);
        const auto a=(path[k]-path[k-3]).GetSafeNormal2D();
        const auto b=(path[k+3]-path[k]).GetSafeNormal2D();
        const double angle=std::acos(std::clamp(Dot(a,b),-1.,1.))*180./std::numbers::pi;
        assert(!a.IsNearlyZero() && !b.IsNearlyZero());
        if (angle<12.) continue;
        ++bends;
        Point q=path[k]*.01;
        const auto contact=Water(s,q,wet);
        const auto section=Confluence::ProjectSection<FVector>(path,fit.Supply,Coast::Discharge::Subdivisions,
            path[k].X,path[k].Y,wet);
        if (contact.Stage<1.55 || std::abs(q.Y)<20. || contact.Depth<.04 || section.RateM3s<=0.)
        {
            if (!wet) std::printf("  veto k=%d stage=%.3f y=%.3f depth=%.3f rate=%.5f\n",
                k,contact.Stage,q.Y,contact.Depth,section.RateM3s);
            continue;
        }
        ++water;
        q.Z=contact.Stage;
        const Point along=(path[k+1]-path[k-1]).GetSafeNormal2D();
        assert(!along.IsNearlyZero());
        Point p=q-along*2.15+Point(-along.Y,along.X,0.)*((key&1u)?3.85:-3.85);
        const double z=s.Ground(p.X,p.Y);
        if (Water(s,p,wet).Depth>0.) continue;
        // Below this level the sea winner would need a clock and wave sample.
        if (z<1.20){std::printf("  tidal unknown k=%d ground=%.3f\n",k,z);continue;}
        ++dry;
        p.Z=std::max(z,q.Z)+1.58;
        const Point end=q+Point(0.,0.,.12);
        if (TerrainHit(s,p,end)){++terrain;continue;}
        if (scene.Wood(p,end)){++trunk;continue;}
        const bool rock=scene.Stone(p,end);
        if (rock) ++stone;
        else
        {
            runs+=k!=previous+1;
            previous=k;
            assert(winners.emplace(key,k).second);
        }
        std::printf("  %s k=%d rank=%08x eye=%.3f,%.3f,%.3f target=%.3f,%.3f,%.3f "
            "depth=%.4f rate=%.7f bend=%.3f\n",rock?"convex":"clear",k,key,p.X,p.Y,p.Z,
            q.X,q.Y,q.Z,contact.Depth,section.RateM3s,angle);
    }
    std::printf("TurnBank wet=%.0f total=%d bend=%d channel=%d dry=%d terrain=%d trunk=%d convex=%d pass=%zu runs=%d top=%d\n",
        wet,path.Num()-6-path.Num()/2,bends,water,dry,terrain,trunk,stone,winners.size(),runs,
        winners.empty()?-1:winners.begin()->second);
    assert(!winners.empty());
    return {winners.size(),unsigned(winners.begin()->second)};
}

void Test(const char* name,const Route::FEntry& entry,std::uint64_t expectedIdentity,
          Result stand,Result slope,Result margin,Result bank)
{
    const auto w=Route::ForestFor({std::uint32_t(entry.Seed),512.,84.},entry.Digest);
    assert(w.Valid() && w.Digest==entry.Digest && Route::MatchesProducer(w.Field,8,w.Producer,w.Digest));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    assert(!w.TrialFloor);
#endif
    const auto s=std::make_unique<Stand>(w);
    const StaticScene scene(*s);
    std::printf("%s %08x/%08x trees=%zu/%zu ids=%016llx rocks=%d shingle=%zu\n",name,w.Producer,w.Digest,
        s->Parents.size(),scene.Trunks.size(),s->Identity,s->Boulders,s->Stones.size()-s->Boulders);
    assert(s->Identity==expectedIdentity);
    assert(Land(w,scene,Forest)==stand);
    assert(Land(w,scene,Hillside)==slope);
    assert(Land(w,scene,Edge)==margin);
    // Recreate the signed section array before the tidal tail.
    Coast::Catchment basin;
    basin.Gather(w.Course,[&](int k){return s->Grid.at(k);});
    Coast::Rill river;
    river.Build(w.Field,w.Course,[&](int k){return s->Grid.at(k);},true,true,true);
    river.FocusRapids();
    river.Rocks=s->Obstacles;
    assert(river.Count==s->Course.Num());
    Coast::Discharge fit;
    fit.Build(w.Field,river,[&](double x,double y){return s->Base(x,y);},true,&w.Course,&basin);
    assert(fit.Supply.size()==(w.Field.Seed==232?720u:675u));
    for (double wet:{0.,1.}) assert(Bend(w,scene,fit,wet)==bank);
}
}
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Point a(0.,0.,0.),b(1.,0.,0.),c(0.,1.,0.);
    assert(Triangle({.3,.3,1.},{.3,.3,-1.},a,b,c));
    assert(Triangle({-.2,-.069,0.},{1.2,-.069,0.},a,b,c));
    assert(!Triangle({-.2,-.071,0.},{1.2,-.071,0.},a,b,c));
    assert(!Triangle({.3,.3,1.},{.3,.3,.071},a,b,c));
    assert(std::abs(Separation(a,b,{.5,1.,-1.},{.5,1.,1.})-1.)<1.e-10);
    Test("Ridge",Route::Ridge,0x128116e085d8e493ull,{1215,64},{4398,14},{309,319},{11,122});
    Test("Wildwood",Route::Wildwood,0x6911f098e9386a2bull,{1238,3},{5279,4},{251,199},{11,84});
    Test("Corrie",Route::Corrie,0xb87cdc07da1d1bcbull,{525,113},{4005,0},{487,335},{7,95});
}
