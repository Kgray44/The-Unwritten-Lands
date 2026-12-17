#include "../Source/UnwrittenLands/CoastLandform.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace
{
using namespace Coast;

void Arrival(const Field& field)
{
    const double step = field.Radius/128.;
    for (double y : {-step,0.,step})
    {
        double previous = 9.;
        int crossings = 0;
        double waterline = 0.;
        bool deep = false;
        for (int i=0; i<=128; ++i)
        {
            const double x=i*step;
            const double z=TerrainHeight(field,3,x,y);
            if (previous>0. && z<=0.)
            {
                ++crossings;
                waterline=x-step*z/(z-previous);
            }
            if (previous> -1.45 && i>0)
                assert(std::abs(z-previous)/step<.47);
            if (z < -5. && i>=40 && i<118) deep=true;
            previous=z;
        }
        assert(crossings==1 && waterline>=58. && waterline<170. && deep);
    }
    // All eight co-op arrival probes are inside the original dry apron.
    for (int i=0; i<8; ++i)
    {
        const double x=-2.5*(i/3), y=2.5*((i+1)%3-1);
        const double z=TerrainHeight(field,3,x,y);
        assert(z==field.Height(x,y) && z>8.);
    }
}

struct Counts
{
    int broad=0, shortBeach=0, benches=0, scarps=0, rocks=0;
};

// Measure actual shoreline-to-3 m transects and find an uninterrupted
// downhill route on the reference grid. This adds no streams to the game.
void Transects(const Field& field, const std::vector<double>& grid)
{
    constexpr int n=257;
    const double step=field.Radius/128.;
    auto Sample=[&](double x, double y)
    {
        const double u=x/step+128., v=y/step+128.;
        if (u<0. || u>=256. || v<0. || v>=256.) return -24.;
        const int k=int(v)*n+int(u);
        const double a=u-int(u), b=v-int(v);
        return a+b<=1. ? grid[k]*(1.-a-b)+grid[k+1]*a+grid[k+n]*b
            : grid[k+n+1]*(a+b-1.)+grid[k+1]*(1.-b)+grid[k+n]*(1.-a);
    };
    std::vector<int> widths, drainage;
    for (int j=1; j<256; ++j)
    for (int i=1; i<256; ++i)
    {
        const int k=j*n+i;
        if (grid[k]<=0.) continue;
        for (int edge : {-1,1,-n,n})
        {
            if (grid[k+edge]>0.) continue;
            const double t=grid[k]/(grid[k]-grid[k+edge]);
            const double x=(i-128.+(edge%n)*t)*step;
            const double y=(j-128.+(edge/n)*t)*step;
            if (LandformAt(field,x,y,0.).Sand<.84) continue;
            const double dx=Sample(x+step,y)-Sample(x-step,y);
            const double dy=Sample(x,y+step)-Sample(x,y-step);
            const double norm=std::hypot(dx,dy);
            if (norm<.01) continue;
            for (int m=1; m<=96; ++m)
            {
                const double h=Sample(x+dx*m/norm,y+dy*m/norm);
                if (h<=0.) break;
                if (h>=3.) { widths.push_back(m); break; }
            }
        }
        // Follow real edges of the collision triangulation. Avoid the steep
        // faces for this first experiment, and reject sinks above sea level.
        if (i%4 || j%4 || grid[k]<8.) continue;
        std::vector<int> path{k};
        while (grid[path.back()]>0.)
        {
            const int p=path.back();
            int next=p;
            double grade=0.;
            for (int edge : {-1,1,-n,n,1-n,n-1})
            {
                const double drop=(grid[p]-grid[p+edge])/(step*(std::abs(edge)==n-1 ? std::sqrt(2.) : 1.));
                if (drop>grade) { grade=drop; next=p+edge; }
            }
            if (grade<=0. || grade>.47) break;
            path.push_back(next);
        }
        if (grid[path.back()]<=0. && path.size()>drainage.size()) drainage=path;
    }
    std::sort(widths.begin(),widths.end());
    assert(widths.size()>16 && widths.front()<=16 && widths.back()>=40);
    std::printf("sand transects=%zu p10=%dm p50=%dm p90=%dm\n",
                widths.size(),widths[widths.size()/10],widths[widths.size()/2],widths[9*widths.size()/10]);
    std::printf("downhill vertices=%zu",drainage.size());
    for (std::size_t i=0; i<drainage.size(); ++i)
    {
        if (i%8 && i+1!=drainage.size()) continue;
        const int k=drainage[i];
        std::printf(" (%.0f,%.0f,%.2f)",(k%n-128)*step,(k/n-128)*step,grid[k]);
    }
    std::puts("");
}

U32 Grid(const Field& field, Counts& counts, bool transects=false)
{
    U32 hash = Scramble(field.Seed^3u);
    std::vector<double> grid;
    if (transects) grid.reserve(257*257);
    int dry=0, wet=0;
    const double step=field.Radius/128.;
    for (int j=-128; j<=128; ++j)
    for (int i=-128; i<=128; ++i)
    {
        const double x=i*step, y=j*step;
        const double z=TerrainHeight(field,3,x,y);
        if (transects) grid.push_back(z);
        assert(std::isfinite(z) && std::abs(z*100.-std::round(z*100.))<1.e-8);
        if (i*i+j*j>=125*125) assert(z== -24.);
        if (x*x+y*y<=100.) assert(z==field.Height(x,y));
        if (i%7==0 && j%5==0)
        {
            const double original=field.Height(x,y);
            assert(TerrainHeight(field,1,x,y)==original && TerrainHeight(field,2,x,y)==original);
        }
        z>0. ? ++dry : ++wet;
        hash = Scramble(hash ^ U32(std::lround(z*100.)));
        const auto shore = LandformAt(field,x,y,z);
        if (z<=-6. || z>=31.)
        {
            assert(shore.Sand==0. && shore.Rock==0. && shore.Cliff==0. && shore.Shelf==0.);
            continue;
        }
        for (double score : {shore.Sand,shore.Rock,shore.Cliff,shore.Shelf})
            assert(score>=0. && score<=1.);
        assert(shore.Cliff<=shore.Rock && shore.Shelf<=shore.Rock);
        if (z<0. || z>20.) continue;
        const double dx=(TerrainHeight(field,3,x+step,y)-TerrainHeight(field,3,x-step,y))/(2.*step);
        const double dy=(TerrainHeight(field,3,x,y+step)-TerrainHeight(field,3,x,y-step))/(2.*step);
        const double grade=std::sqrt(dx*dx+dy*dy);
        if (shore.Sand>.75 && grade<.085) ++counts.broad;
        if (shore.Sand>.75 && grade>.19) ++counts.shortBeach;
        if (shore.Shelf>.65 && grade<.13) ++counts.benches;
        if (shore.Cliff>.65 && grade>.85) ++counts.scarps;
        if (shore.Rock>.8 && shore.Cliff<.25) ++counts.rocks;
    }
    assert(dry>5000 && wet>5000);
    if (transects) Transects(field,grid);
    return hash;
}
}

int main()
{
    for (U32 seed=0; seed<24; ++seed)
    for (double radius : {256.,512.,1024.})
    for (double relief : {10.,84.,150.})
        Arrival({Scramble(seed),radius,relief});

    Counts total;
    U32 previous=0;
    for (U32 seed : {31u,109u,781u,4294967295u})
    {
        const Field field{seed,512.,84.};
        Counts again;
        const U32 hash=Grid(field,total,seed==109u);
        assert(hash==Grid(field,again) && hash!=previous);
        previous=hash;
        std::printf("seed=%u hash=%08x low_sand=%d steep_sand=%d shelf=%d cliff=%d rock=%d\n",
                    seed,hash,again.broad,again.shortBeach,again.benches,again.scarps,again.rocks);
    }
    assert(total.broad>100 && total.shortBeach>100 && total.benches>100 &&
           total.scarps>100 && total.rocks>100);
    std::puts("Landform PASS");
}
