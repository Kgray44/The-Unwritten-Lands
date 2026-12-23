// Compile separately against identical shared headers, with assertions enabled.
// Editor (/DWITH_EDITOR=1 /fp:precise) creates a new local receipt. Game
// (/DWITH_EDITOR=0 /fp:fast) reads it. No Unreal process or saved state.
#include "UplandsFixture.h"
#include "Performance/Ground/BedLayout.h"
#include <map>
#include <type_traits>
#ifndef WITH_EDITOR
#error Set WITH_EDITOR to 0 or 1 explicitly
#endif

class Compare
{
    std::FILE* File=nullptr;
public:
    explicit Compare(const char* path)
    {
        assert(!fopen_s(&File,path,WITH_EDITOR?"wbx":"rb") && File);
    }
    template<class T>
    T Reference(T value)
    {
        static_assert(std::is_arithmetic_v<T>);
        if constexpr (WITH_EDITOR!=0) assert(std::fwrite(&value,sizeof(T),1,File)==1);
        else assert(std::fread(&value,sizeof(T),1,File)==1);
        return value;
    }
    template<class T>
    void Exact(T value) {assert(Reference(value)==value);}
    template<class T>
    double Delta(T value)
    {
        const double diff=std::abs(double(Reference(value))-value);
        assert(std::isfinite(diff));
        return diff;
    }
    ~Compare()
    {
        if constexpr (!WITH_EDITOR) assert(std::fgetc(File)==EOF && std::feof(File));
        assert(std::fclose(File)==0);
    }
};

// The entire 44 cm disk lies inside Arrival::Checks::Strip, whose grade
// includes both halves of each cell. Treat trunk/rock bounds as upright
// obstacles at any Z. A clear result is still subject to the native trace,
// body overlap and repeat test after the deferred stand is ready.
static unsigned Starts(const V::World& w,const A::Passage& p)
{
    StockFixture scene(w,[](const auto& s,const auto& height){return V::BoulderSupported(8,s,height);});
    unsigned bits=0;
    std::printf("starts");
    for (int i=0;i<8;++i)
    {
        const double x=-2.5*(i/3),y=2.5*((i+1)%3-1);
        double gap=500.;
        for (const auto& t:scene.Trees) gap=std::min(gap,std::hypot(x-t.X,y-t.Y)-2.26-.44);
        for (const auto& s:scene.Stones) gap=std::min(gap,std::hypot(x-s.X,y-s.Y)-s.R-.2-.44);
        if (gap>0.) bits|=1u<<i;
        std::printf(" %.3f",gap);
    }
    const double under=.12-.44*p.MaxGrade;
    std::printf(" mask=%02x capsule_under_m=%.6f\n",bits,under);
    assert(under>0. && (bits&1));
    return bits;
}

// Same bounded tidal tail, patch order, reach ranges, rock influence and
// physical velocity scaling as BuildCreek. Compare the exact sample keys,
// metric floor and the four float channels ultimately stored in CreekNodes.
static void Carved(Compare& cmp,const V::World& w,Coast::Rill& r,
                   const Coast::Discharge& q,const auto& ground)
{
    const int mouth=r.Count-1,d=r.Divisions;
    const auto a=r.Path[mouth],b=r.Path[mouth-3];
    const double dx=a.X-b.X,dy=a.Y-b.Y,inv=1./std::sqrt(dx*dx+dy*dy);
    for (int j=1;j<=24 && r.Count<Coast::BendCapacity;++j)
    {
        const double run=1.25*j,x=a.X+dx*inv*run,y=a.Y+dy*inv*run;
        if (std::max(std::abs(x),std::abs(y))>=119.*r.Cell) break;
        const double z=ground(x,y);
        if (z>.02 || z< -1.65) break;
        const int i=r.Count++;
        r.Path[i]={x,y,-.012*run,a.Along+run};
        r.Width[i]=std::min(Coast::Rill::MaxWidth-.09,r.Width[mouth]+.042*run);
        r.Stone[i]=r.Stone[mouth];
        r.Apron[i]=r.Apron[mouth];
    }
    cmp.Exact(r.Count);
    for (int i=mouth-1;i>=0 && r.Path[i].Z<.69;--i)
        r.Path[i].Z=std::max(r.Path[i].Z,r.Path[i+1].Z+.002);

    using Range=std::pair<int,int>;
    std::vector<Range> ranges(V::Count);
    std::vector<Unwritten::Reach::FTerms> rows;
    std::vector<std::uint8_t> marks(V::Count);
    Unwritten::Ground::FBedLayout layout(marks);
    for (int i=1;i<r.Count;++i)
    {
        rows.push_back(Unwritten::Reach::FTerms::Read(r,i));
        const auto& u=r.Path[i-1];
        const auto& v=r.Path[i];
        const double pad=std::max(r.Width[i-1],r.Width[i])+.09+
            std::min(3.,1.54*std::max(r.Apron[i-1],r.Apron[i])+.11)+1.36+r.Pitch;
        for (int y=int(std::floor((std::min(u.Y,v.Y)-pad)/4.));y*4<=std::max(u.Y,v.Y)+pad;++y)
        for (int x=int(std::floor((std::min(u.X,v.X)-pad)/4.));x*4<=std::max(u.X,v.X)+pad;++x)
        {
            auto& range=ranges.at(V::Index(x+128,y+128));
            if (!range.first) range.first=i;
            range.second=i;
            layout.Include(x,y);
        }
    }
    assert(layout.Finish(d));
    cmp.Exact(layout.Nodes);
    std::map<Range,int> shared;
    std::vector<int> scratch((d+1)*(d+1));
    int count=0,wet=0,changed=0,reverse=0,bad=0;
    double bed=0.,stage=0.,depth=0.,speed=0.;
    const auto emit=[&](int i,int j,Range span,bool edge){
        if (edge)
        {
            auto [pos,created]=shared.try_emplace({i,j},count);
            if (!created) return pos->second;
        }
        const auto [lo,hi]=span;
        const double x=i*r.Pitch,y=j*r.Pitch,z=ground(x,y);
        auto p=r.Vertex(w.Field,x,y,z,lo,hi,rows);
        const auto ref=r.Vertex(w.Field,x,y,z,lo,hi);
        bad+=!Unwritten::Reach::Same(p,ref);
        q.Apply(r,p,lo,hi);
        cmp.Exact(i); cmp.Exact(j);
        const float h=float(p.Depth*100.);
        const float original=cmp.Reference(h);
        changed+=(h>0)!=(original>0);
        assert((h>0)==(original>0));
        depth=std::max(depth,.01*std::abs(double(original)-h));
        stage=std::max(stage,.01*cmp.Delta(float((p.Bed+p.Depth)*100.)));
        bed=std::max(bed,cmp.Delta(p.Bed));
        const double u=cmp.Delta(float(p.VX*100.)),v=cmp.Delta(float(p.VY*100.));
        speed=std::max(speed,.01*std::hypot(u,v));
        if (h>0)
        {
            ++wet;
            const auto& start=r.Path[lo-1];
            const auto& end=r.Path[hi];
            const bool returns=p.VX*(end.X-start.X)+p.VY*(end.Y-start.Y)<-.01;
            cmp.Exact(int(returns));
            reverse+=returns;
        }
        return count++;
    };
    for (int k=0;k<V::Count;++k)
        if (layout.IsPatch(k)) Coast::RillPatch(V::X(k)/4,V::Y(k)/4,d,scratch.data(),ranges[k],emit,
            [](int,int,int){});
    std::printf("tidal=%d nodes=%d wet=%d reverse=%d reach_diff=%d wet_flip=%d "
        "max_diff bed_m=%.9g depth_m=%.9g stage_m=%.9g velocity_mps=%.9g\n",
        r.Count,count,wet,reverse,bad,changed,bed,depth,stage,speed);
    std::fflush(stdout);
    // Local regression ceilings for these particular toolchain builds.
    // These do not change the physical solver or its admission tolerances.
    assert(count==layout.Nodes && !bad && !changed && reverse>0);
    assert(std::max({bed,depth,stage})<.00002 && speed<.0002);
}

static void Study(const U::Study& trial,Compare& cmp)
{
    const Coast::Field f{trial.Terrain.Seed,512.,84.};
    const auto w=U::Generate(f);
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(w.Valid() && grid && grid->Digest()==w.Digest && U::Matches(f,8,w.Producer,w.Digest));
    assert(!U::Matches(f,8,0x54530105u,0x2d098083u) && !A::Matches(f,8,w.Producer,w.Digest));
    Fields(w); Seams(w);
    assert(cmp.Delta(Waterline(w))<1.e-8);
    cmp.Exact(f.Seed); cmp.Exact(w.Producer); cmp.Exact(w.Digest);
    for (const auto& n:w.Nodes)
    {
        cmp.Exact(n.Cm);
        cmp.Exact(n.Receiver);
        cmp.Exact(n.AreaM2);
    }
    const auto z=[&](int k){return grid->HeightCm(k);};
    const auto ground=[&](double x,double y){
        const auto t=Coast::RillFace(x/4.,y/4.);
        const int k=V::Index(t.X+128,t.Y+128);
        return t.At(z(k),z(k+t.Step),z(k+257*t.Step))*.01;
    };
    for (int i=0;i<w.Course.Count;++i) cmp.Exact(w.Course.Points[i].Index);
    Coast::Rill r;
    r.Build(f,w.Course,z,true,true,true);
    r.FocusRapids();
    std::vector<Coast::StoneSite> sites;
    const auto rocks=Obstacles(w,r,&sites);
    r.Rocks=rocks;
    Coast::Catchment basin;
    basin.Gather(w.Course,z);
    Coast::Discharge q;
    q.Build(f,r,ground,true,&w.Course,&basin);
    const auto pass=U::Inspect(f,8,w,r,q);
    assert(pass && sites.size()==size_t(trial.Obstacles));
    for (const auto& site:sites) assert(Seated(w,r,site)>.22);
    const auto& p=pass->Route;
    const auto walk=Approach(w,r,p,grid);
    assert(walk.Clear());
    std::printf("%u %08x landing=%.3f walk=%.4f bank=%.4f\n",f.Seed,w.Digest,p.OriginM,
        walk.Forward,p.BankClearanceM);
    const unsigned mask=Starts(w,p);
    assert(mask==(f.Seed==207?0x3fu:0xffu));
    cmp.Exact(mask);
    double supply=0.,physical=0.,gain=0.;
    int reversed=0;
    for (int k=0;k<trial.Terrain.Sections;++k)
    {
        const auto section=Coast::Discharge::Sample(f,r,ground,k/q.Subdivisions,double(k%q.Subdivisions)/q.Subdivisions);
        const double flow=section.Flow(q.Gains[k])*q.VelocityUnit;
        supply=std::max(supply,cmp.Delta(q.Supply[k]));
        physical=std::max(physical,cmp.Delta(flow));
        gain=std::max(gain,cmp.Delta(q.Gains[k]));
        assert(std::abs(q.Supply[k]-flow)<.0001);
        for (int lane=0;lane<section.Count;++lane) reversed+=section.Lanes[lane].Flux<0.;
    }
    std::printf("q=%.12g sections=%zu reversed_lanes=%d residual=%.9g max_diff target=%.9g physical=%.9g gain=%.9g\n",
        q.Rate,q.Supply.size(),reversed,pass->MaxFluxErrorM3s,supply,physical,gain);
    std::fflush(stdout);
    assert(supply<1.e-10 && physical<1.e-6 && gain<.0001 && reversed>0);
    Carved(cmp,w,r,q,ground);
}

int main(int argc,char** argv)
{
    assert(argc==2);
    {
        Compare cmp(argv[1]);
        cmp.Exact(0x54530104u);
        for (const auto& s:U::Studies) Study(s,cmp);
    }
    std::puts(WITH_EDITOR?"Editor reference written":"PASS game comparison");
}
