// Compile beside pinned header copies in private scratch. No engine dependency.
#include "Original.h"
#include "Cached.h"
#include <bit>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace Coast;
using Clock = std::chrono::steady_clock;

static void require(bool ok, const char* check)
{
    if (!ok)
    {
        std::fprintf(stderr,"FAIL %s\n",check);
        std::exit(1);
    }
}

static bool same(double a, double b)
{
    return std::bit_cast<std::uint64_t>(a)==std::bit_cast<std::uint64_t>(b);
}

static void equal(const Discharge& a, const CachedDischarge& b)
{
    require(a.End==b.End && same(a.Rate,b.Rate),"rate or last reach");
    for (size_t i=0;i<a.Gains.size();++i)
        require(same(a.Gains[i],b.Gains[i]),"gain");
}

static void invalid()
{
    Field field{1166u,512.,84.};
    Rill river;
    Discharge a;
    CachedDischarge b;
    const auto land=[](double,double){return 0.;};
    // Trap accidental scratch use in the destination, even for failed builds.
    a.Gains.fill(-7.);
    b.Gains.fill(-7.);
    for (int count : {0,1,2})
    {
        river.Count=count;
        river.Path[0].Z=3.;
        river.Path[1].Z=2.;
        river.Path[1].Along=1.;
        river.Path[1].X=1.; // entire section lies inside the dry origin
        a.Build(field,river,land);
        b.Build(field,river,land);
        equal(a,b);
        require(!a.End && a.Rate==0.,"dry build");
    }
}

static void checkWorld(const Field& field, int pairs)
{
    std::vector<double> terrain(257*257);
    const double step=field.Radius/128.;
    for(int k=0;k<257*257;++k)
        terrain[k]=100.*TerrainHeight(field,5,(k%257-128)*step,(k/257-128)*step);
    auto height=[&](int k){return terrain.at(k);};
    Rill river;
    river.Build(field,TraceCreek(field,5,true,height),height,true,true);
    require(river.Count>1 && river.Count<=BendCapacity,"course");
    const auto land=[&](double x,double y)
    {
        const auto q=RillFace(x/river.Cell,y/river.Cell);
        const int k=(q.Y+128)*257+q.X+128;
        return q.At(height(k),height(k+q.Step),height(k+257*q.Step))*.01;
    };
    int samples=0;
    const auto counted=[&](double x,double y){++samples;return land(x,y);};
    Discharge original;
    CachedDischarge candidate;
    original.Gains.fill(-7.);
    candidate.Gains.fill(-7.);
    original.Build(field,river,counted);
    const int stations=original.End*Discharge::Subdivisions;
    require(stations>0 && samples==2*stations*Discharge::Strips,"control count");
    const int before=samples;
    samples=0;
    candidate.Build(field,river,counted);
    equal(original,candidate);
    int capped=0;
    for (int k=0;k<stations;++k)
    {
        constexpr int n=Discharge::Subdivisions;
        const auto section=Discharge::Sample(field,river,land,k/n,double(k%n)/n);
        if (original.Rate/section.Raw*section.Peak>Discharge::Cap) ++capped;
    }
    require(samples==(stations+capped)*Discharge::Strips,"fallback count");
    int comparisons=0, reverse=0;
    // Off-station probes cross both banks, the tidal overlap and dry ground.
    for (int i=1;i<river.Count;++i)
    {
        const auto& a=river.Path[i-1];
        const auto& b=river.Path[i];
        const double dx=(b.X-a.X)/(b.Along-a.Along), dy=(b.Y-a.Y)/(b.Along-a.Along);
        for (double t : {0.,.16,.5,.83,1.})
        for (int j=-24;j<=24;++j)
        {
            const double x=Mix(a.X,b.X,t)-dy*j*.2, y=Mix(a.Y,b.Y,t)+dx*j*.2;
            auto p=river.Vertex(field,x,y,land(x,y));
            auto q=p;
            original.Apply(river,p,1,river.Count-1);
            candidate.Apply(river,q,1,river.Count-1);
            require(same(p.VX,q.VX)&&same(p.VY,q.VY)&&same(p.Bed,q.Bed)&&same(p.Depth,q.Depth),"vertex");
            reverse+=p.Depth>0. && p.VX*dx+p.VY*dy<-.01;
            ++comparisons;
        }
    }
    const int reserved=std::max(0,river.Count-1)*Discharge::Subdivisions*2*int(sizeof(double));
    std::printf("world %u %.0f stations %d capped %d calls %d %d reserve_payload %d probes %d reverse %d rate %.8f\n",
        field.Seed,field.Radius,stations,capped,before,samples,reserved,comparisons,reverse,original.Rate);
    for (int p=-2;p<pairs && pairs;++p)
    {
        double ms[2]{};
        for (int order=0;order<2;++order)
        {
            const int index=(p+2+order)%2;
            const auto start=Clock::now();
            if (index==0) original.Build(field,river,land);
            else candidate.Build(field,river,land);
            ms[index]=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            equal(original,candidate);
        }
        if (p>=0) std::printf("pair %d %.6f %.6f\n",p,ms[0],ms[1]);
    }
}

int main(int argc, char**)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    invalid();
    if (argc>1)
        checkWorld({1166u,512.,84.},12);
    else
    {
        for (U32 seed : {1166u,109u,31u,456u,3328u}) checkWorld({seed,512.,84.},0);
        checkWorld({1166u,256.,84.},0);
        checkWorld({1166u,1024.,84.},0);
    }
}
