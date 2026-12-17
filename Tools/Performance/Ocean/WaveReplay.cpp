// Compile against Source/UnwrittenLands and the isolated WaveBasis.py output.
#include "CoastSwash.h"
#include "WaveTrial.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>
#include <vector>

struct Query
{
    double X, Y, Time, Depth, Gain, Chop, Reach;
    bool Spread;
};

template<bool Prepared>
auto Read(const Query& q)
{
    if constexpr (Prepared)
        return Trial::ShorePoint(q.X,q.Y,q.Time,q.Depth,q.Gain,q.Chop,q.Spread,q.Reach);
    else
        return Coast::ShorePoint(q.X,q.Y,q.Time,q.Depth,q.Gain,q.Chop,q.Spread,q.Reach);
}

void Compare(const Query& q)
{
    const auto a=Read<false>(q);
    const auto b=Read<true>(q);
    assert(a.Wet==b.Wet && a.Height==b.Height && a.VX==b.VX && a.VY==b.VY && a.VZ==b.VZ);
    assert(a.SlopeX==b.SlopeX && a.SlopeY==b.SlopeY && a.OffsetX==b.OffsetX && a.OffsetY==b.OffsetY);
}

template<bool Prepared>
double Time(const std::vector<Query>& route, std::vector<double>& output)
{
    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
    for (std::size_t i=0;i<route.size();++i)
    {
        const auto s=Read<Prepared>(route[i]);
        output[i]=s.Height+s.VX+s.VY+s.VZ+s.SlopeX+s.SlopeY+s.OffsetX+s.OffsetY+double(s.Wet);
    }
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}

int main()
{
    constexpr auto nan=std::numeric_limits<double>::quiet_NaN();
    for (bool spread : {false,true})
    {
        for (double depth : {-1.2,-.3,0.,.01,.7,1.1,2.1,3.9,4.,12.,200.,nan})
        for (double gain : {-.1,0.,.4,1.,2.,3.,nan})
        for (double chop : {0.,.65,1.,2.})
        for (double reach : {0.,1.})
            Compare({1.,-2.,3.,depth,gain,chop,reach,spread});
        Compare({nan,-2.,3.,2.,1.,1.,1.,spread});
        Compare({1.,-2.,nan,2.,1.,1.,1.,spread});

        std::vector<Query> route;
        for (int i=0;i<4096;++i)
        {
            auto u=[i](unsigned layer){return Coast::Unit(1166,i,3,layer);};
            const double depth=(i%2 ? 5.*u(0)-1. : 4.+26.*u(0));
            route.push_back({1024.*u(1)-512.,1024.*u(2)-512.,i/60.,depth,2.*u(3),u(4),1.,spread});
            Compare(route.back());
        }
        std::vector<double> a(route.size()), b(route.size());
        Time<false>(route,a);
        Time<true>(route,b);
        std::printf("bands=%d points=%zu\n",spread?16:3,route.size());
        for (int i=0;i<8;++i)
        {
            const double first=i%2 ? Time<true>(route,b) : Time<false>(route,a);
            const double second=i%2 ? Time<false>(route,a) : Time<true>(route,b);
            assert(a==b);
            std::printf("%s full_ms=%.6f prepared_ms=%.6f\n",i%2?"BA":"AB",i%2?second:first,i%2?first:second);
        }
    }
    std::puts("WaveReplay PASS");
}
