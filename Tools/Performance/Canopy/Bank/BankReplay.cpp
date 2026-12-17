// Single-threaded math replay of de7674e Island::Populate, independent of Unreal.
// Build with assertions enabled. Time the OnBank stage only, including bounds setup.
#include "../../../../Source/UnwrittenLands/CoastRill.h"
#include "../../../../Source/UnwrittenLands/Habitat.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <vector>

#ifdef NDEBUG
#error This equivalence test requires assertions
#endif

struct Point { double X, Y; };
struct Fir { Point P; double Radius; };
using Path = std::vector<Point>;
using Decisions = std::vector<unsigned char>;

struct Bounds
{
    Point Low{1.e20,1.e20}, High{-1.e20,-1.e20};

    void Add(Point p)
    {
        Low.X=std::min(Low.X,p.X); Low.Y=std::min(Low.Y,p.Y);
        High.X=std::max(High.X,p.X); High.Y=std::max(High.Y,p.Y);
    }

    bool Contains(Fir tree) const
    {
        const double pad=tree.Radius+1.; // 1 cm slack only in the broad phase
        return tree.P.X>Low.X-pad && tree.P.Y>Low.Y-pad &&
               tree.P.X<High.X+pad && tree.P.Y<High.Y+pad;
    }
};

// Both paths use exactly the same closest-segment calculation, including
// the strict inequality and denominator floor. All coordinates are cm.
template<bool Cull, bool Count>
std::size_t Scatter(const Path& path,const std::vector<Fir>& trees,Decisions& hits)
{
    Bounds box;
    if constexpr (Cull)
        for (auto p : path) box.Add(p);
    std::size_t projections=0;
    for (std::size_t i=0;i<trees.size();++i)
    {
        hits[i]=0;
        const Fir tree=trees[i];
        if constexpr (Cull)
            if (!box.Contains(tree)) continue;
        const double reach=tree.Radius*tree.Radius;
        for (std::size_t j=1;j<path.size();++j)
        {
            if constexpr (Count) ++projections;
            const auto a=path[j-1], b=path[j];
            const double dx=b.X-a.X, dy=b.Y-a.Y;
            const double x=tree.P.X-a.X, y=tree.P.Y-a.Y;
            const double t=std::clamp((x*dx+y*dy)/std::max(.001,dx*dx+dy*dy),0.,1.);
            const double u=x-dx*t,v=y-dy*t;
            if (u*u+v*v<reach) {hits[i]=1; break;}
        }
    }
    return projections;
}

// Reproduce just the v3 tree candidates using shared terrain, creek and
// habitat math. Keep the order, grid diagonal, 0.64f default and hash salts.
std::vector<Fir> Candidates(const Coast::Field& field, Path& path)
{
    constexpr double cell=3.65;
    const double step=field.Radius/128.;
    std::vector<double> heights(257*257);
    auto z=[&](int k){return heights.at(k);};
    for (int k=0;k<257*257;++k)
        heights[k]=100.*Coast::TerrainHeight(field,3,(k%257-128)*step,(k/257-128)*step);
    Coast::Rill course;
    course.Build(field,Coast::TraceCreek(field,3,true,z),z);
    for (int i=0;i<course.Count;++i)
        path.push_back({course.Path[i].X*100.,course.Path[i].Y*100.});
    std::vector<Fir> trees;
    const int n=std::min(360,int(field.Radius/cell));
    for (int j=-n;j<n;++j)
    for (int i=-n;i<n;++i)
    {
        auto randAt=[&](int salt){return Coast::Unit(field.Seed,i,j,16+salt);};
        const double x=(i+.12+.76*randAt(0))*cell, y=(j+.12+.76*randAt(1))*cell;
        const double d=x*x+y*y;
        if (d>.90*field.Radius*field.Radius || d<36. || (x>0. && std::abs(y)<3.)) continue;
        const double u=x/step+128.,v=y/step+128.;
        const int k=int(v)*257+int(u);
        const double a=u-int(u),b=v-int(v);
        const double h=a+b<=1. ? z(k)*(1.-a-b)+z(k+1)*a+z(k+257)*b :
            z(k+258)*(a+b-1.)+z(k+1)*(1.-b)+z(k+257)*(1.-a);
        if (h<420.) continue;
        const double slope=std::max(std::abs(z(k+1)-z(k)),std::abs(z(k+257)-z(k)))/(100.*step);
        if (slope>.58) continue;
        const auto patch=Coast::HabitatAt(field,x,y,h*.01,slope);
        if (randAt(2)>.64f*(.014+.16*(1.-patch.Meadow)+1.26*patch.Woods)) continue;
        double stature=.87+.31*patch.Woods;
        if (randAt(9)<.16) stature*=.56;
        trees.push_back({{100.*x,100.*y},196.+128.*(stature*(.64+.78*randAt(3)))});
    }
    return trees;
}

void Trial(Coast::Field field,bool time)
{
    Path path;
    const auto trees=Candidates(field,path);
    Decisions a(trees.size()),b(trees.size());
    const auto before=Scatter<false,true>(path,trees,a);
    const auto after=Scatter<true,true>(path,trees,b);
    assert(a==b && after<=before);
    const auto removed=std::count(a.begin(),a.end(),1);
    std::printf("seed=%u radius=%.0f nodes=%zu firs=%zu removed=%zd projections=%zu/%zu\n",
                field.Seed,field.Radius,path.size(),trees.size(),removed,before,after);
    if (!time) return;
    assert(path.size()==152 && trees.size()==7381 && removed==39 && after<before);
    using Clock=std::chrono::steady_clock;
    auto once=[&](bool cull)
    {
        const auto start=Clock::now();
        if (cull) Scatter<true,false>(path,trees,b);
        else Scatter<false,false>(path,trees,a);
        const auto stop=Clock::now();
        assert(a==b);
        return std::chrono::duration<double,std::milli>(stop-start).count();
    };
    once(false); once(true);
    for (int i=0;i<8;++i)
    {
        const bool reverse=i%2==1;
        const double first=once(reverse);
        const double second=once(!reverse);
        std::printf("order=%s full_ms=%.6f bounded_ms=%.6f\n",
                    reverse?"BA":"AB", reverse?second:first, reverse?first:second);
    }
}

int main()
{
    // Vertical segment, repeated point, endpoint, tangent, just inside,
    // just outside and beyond the conservative box on either side.
    const Path path={{-10.,-10.},{-10.,10.},{-10.,10.}};
    const std::vector<Fir> trees={{{-10.,10.},2.},{{-8.,0.},2.},{{-8.00001,0.},2.},
        {{-7.99999,0.},2.},{{-12.,0.},2.},{{-100.,10.},2.},{{-10.,100.},2.}};
    Decisions hits(trees.size());
    Scatter<true,true>(path,trees,hits);
    assert(hits==Decisions({1,0,1,0,0,0,0}));
    Trial({1166u,512.,84.},true);
    for (double radius : {256.,512.,1024.})
        for (Coast::U32 seed : {31u,109u,781u,87651u,0u,4294967295u,57u,140u})
            Trial({seed,radius,84.},false);
    std::puts("BankReplay PASS");
}
