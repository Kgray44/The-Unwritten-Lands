// Native replay of the unique Course.Vertex inputs from AIsland::BuildCreek.
// Compile with the isolated generated header on the include path.
#include "../../../Source/UnwrittenLands/CoastRill.h"
#include "DeferredRill.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>

#ifdef NDEBUG
#error Assertions are required
#endif

namespace
{
using Coast::RillVertex;
struct Range { int First=0, Last=0; };
struct Query { double X,Y,Floor; Range Segments; };
static_assert(sizeof(RillVertex)==9*sizeof(double));

// Match the production region padding and first encounter of a shared vertex.
// Timing excludes this setup, the Unreal mesh, component registration and cook.
template<class Height>
std::vector<Query> Inputs(const Coast::Rill& course,const Height& z)
{
    std::vector<Range> regions(257*257);
    auto index=[](int x,int y){return (y+128)*257+128+x;};
    const int d=course.Divisions;
    const int stride=d*256+1;
    assert(d>=1 && d<=32);
    std::vector<bool> seen(stride*stride);
    for (int i=1;i<course.Count;++i)
    {
        const auto& a=course.Path[i-1];
        const auto& b=course.Path[i];
        const double half=std::max(course.Width[i-1],course.Width[i]);
        const double apron=std::max(course.Apron[i-1],course.Apron[i]);
        const double pad=half+.09+std::min(3.,1.54*apron+.11)+1.36+course.Pitch;
        auto cell=[&](double p) {return int(std::floor(p/course.Cell));};
        for (int y=cell(std::min(a.Y,b.Y)-pad);y<=cell(std::max(a.Y,b.Y)+pad);++y)
        for (int x=cell(std::min(a.X,b.X)-pad);x<=cell(std::max(a.X,b.X)+pad);++x)
        {
            assert(x>-128 && x<127 && y>-128 && y<127);
            auto& range=regions.at(index(x,y));
            if (!range.First) range.First=i;
            range.Last=i;
        }
    }

    std::vector<Query> queries;
    for (int y=-128;y<128;++y)
    for (int x=-128;x<128;++x)
    {
        const auto range=regions.at(index(x,y));
        if (!range.First) continue;
        auto node=[&](int i,int j)
        {
            const int key=(j+128*d)*stride+i+128*d;
            if (seen.at(key)) return;
            seen[key]=true;
            const auto f=Coast::RillFace(double(i)/d,double(j)/d);
            const int k=index(f.X,f.Y);
            const double h=f.At(z(k),z(k+f.Step),z(k+257*f.Step));
            assert(queries.size()<400000);
            queries.push_back({i*course.Pitch,j*course.Pitch,h*.01,range});
        };
        for (int j=y*d;j<(y+1)*d;++j)
        for (int i=x*d;i<(x+1)*d;++i)
        {
            node(i,j); node(i+1,j); node(i,j+1); node(i+1,j+1);
        }
    }
    return queries;
}

template<class Course>
double Measure(const Coast::Field& field,const Course& course,const std::vector<Query>& queries,
               std::vector<RillVertex>& result)
{
    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
    for (std::size_t n=0;n<queries.size();++n)
    {
        const auto& q=queries[n];
        result[n]=course.Vertex(field,q.X,q.Y,q.Floor,q.Segments.First,q.Segments.Last);
    }
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}

void Trial(const Coast::Field field,bool timed)
{
    std::vector<double> terrain(257*257);
    const double cell=field.Radius/128.;
    for (int k=0;k<257*257;++k)
        terrain[k]=100.*Coast::TerrainHeight(field,3,(k%257-128)*cell,(k/257-128)*cell);
    const auto z=[&](int k){return terrain.at(k);};
    const auto route=Coast::TraceCreek(field,3,true,z);
    Coast::Rill a;
    Coast::DeferredRill b;
    Coast::CountedRill counts;
    a.Build(field,route,z);
    b.Build(field,route,z);
    counts.Build(field,route,z);
    assert(a.Count==b.Count);
    if (timed) assert(a.Count==152);
    if (!a.Count)
    {
        const auto av=a.Vertex(field,1.,1.,5.),bv=b.Vertex(field,1.,1.,5.);
        assert(std::memcmp(&av,&bv,sizeof(av))==0);
        return;
    }
    const auto queries=Inputs(a,z);
    if (timed) assert(queries.size()==68465);
    assert(!queries.empty());
    std::vector<RillVertex> va(queries.size()),vb(queries.size());
    const auto check=[&] {assert(std::memcmp(va.data(),vb.data(),sizeof(RillVertex)*va.size())==0);};
    Measure(field,a,queries,va);
    Measure(field,counts,queries,vb);
    check();
    assert(counts.Outer<=counts.Deferred && counts.Deferred<=counts.Original);
    Measure(field,b,queries,vb);
    check();
    int wet=0,reverse=0;
    for (std::size_t n=0;n<queries.size();++n)
    {
        const auto& v=va[n];
        assert(std::isfinite(v.Bed) && std::isfinite(v.Depth) && v.Bed<=queries[n].Floor);
        if (v.Depth<=0.) continue;
        ++wet;
        const auto r=queries[n].Segments;
        const auto& p=a.Path[r.First-1];
        const auto& q=a.Path[r.Last];
        if (v.VX*(q.X-p.X)+v.VY*(q.Y-p.Y)<-.01) ++reverse;
    }
    std::printf("seed=%u radius=%.0f path=%d vertices=%zu wet=%d reverse=%d\n",
                field.Seed,field.Radius,a.Count,queries.size(),wet,reverse);
    if (!timed) return;
    std::printf("interpolations=%u remaining=%u dry_returns=%u\n",counts.Original,counts.Deferred,counts.Outer);
    assert(reverse==309);
    for (int i=0;i<8;++i)
    {
        double ta,tb;
        if (i%2) {tb=Measure(field,b,queries,vb);ta=Measure(field,a,queries,va);}
        else {ta=Measure(field,a,queries,va);tb=Measure(field,b,queries,vb);}
        check();
        std::printf("%s %.6f %.6f\n",i%2?"BA":"AB",ta,tb);
    }
}

void Boundary()
{
    Coast::Field field{1166,512.,84.};
    Coast::Rill a;
    Coast::DeferredRill b;
    a.Count=b.Count=3;
    // The second segment doubles back exactly. The first wins equal distances.
    a.Path[0]={10.,0.,5.,0.};
    a.Path[1]={14.,0.,4.,4.};
    a.Path[2]={10.,0.,3.,8.};
    b.Path=a.Path;
    a.Width.fill(1.);
    b.Width=a.Width;
    for (double x : {0.,5.,10.,12.,14.,16.,26.})
    for (double y : {0.,1.,-1.,Coast::Rill::Margin})
    for (int first : {1,2,3})
    {
        const auto av=a.Vertex(field,x,y,6.,first),bv=b.Vertex(field,x,y,6.,first);
        assert(std::memcmp(&av,&bv,sizeof(av))==0);
        if (x==12. && y==0. && first==1) assert(bv.Along==2.);
    }
    // Move the width through the saturated bank while holding noise fixed.
    // Exercise both the shallow and clamped dry-side depth branches.
    for (double delta : {-1.e-10,0.,1.e-10})
    for (double floor : {3.,4.58,6.})
    {
        a.Width.fill(5.-3.69-.083*field.Noise(12.,5.,.74,198)+delta);
        b.Width=a.Width;
        const auto av=a.Vertex(field,12.,5.,floor),bv=b.Vertex(field,12.,5.,floor);
        assert(std::memcmp(&av,&bv,sizeof(av))==0);
        assert(bv.Depth<0. && bv.Wet==0. && bv.Gravel==0.);
    }
}
}

int main()
{
    Boundary();
    Trial({1166u,512.,84.},true);
    for (double radius : {256.,512.,1024.})
        for (Coast::U32 seed : {31u,109u,781u,87651u,0u,4294967295u,57u,140u})
            Trial({seed,radius,84.},false);
    std::puts("CreekReplay PASS");
}
