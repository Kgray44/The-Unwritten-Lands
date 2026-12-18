#include "../Source/UnwrittenLands/CoastLandform.h"
#include "../Source/UnwrittenLands/CoastCreek.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace
{
using namespace Coast;
constexpr int gridWidth=257;
struct RidgeStats
{
    int High=0,Sharp=0;
    double Peak=0.,Worst=0.,Energy=0.;
};

RidgeStats Measure(const std::vector<double>& z)
{
    RidgeStats result;
    for (int j=1;j<gridWidth-1;++j)
    for (int i=1;i<gridWidth-1;++i)
    {
        const int k=i+gridWidth*j;
        if (z[k]<40.) continue;
        ++result.High;
        result.Peak=std::max(result.Peak,z[k]);
        // Opposed pairs on the three actual triangle-edge axes. The
        // second difference vanishes on a plane, even on a steep slope.
        double fold=0.;
        for (int edge : {1,gridWidth,gridWidth-1})
            fold=std::max(fold,2.*z[k]-z[k-edge]-z[k+edge]);
        result.Worst=std::max(result.Worst,fold);
        result.Energy+=fold*fold;
        if (fold>3.) ++result.Sharp;
    }
    return result;
}

void Check(const Field& field,bool reference)
{
    std::vector<double> before(gridWidth*gridWidth),after(gridWidth*gridWidth);
    const double step=field.Radius/128.;
    U32 hash=Scramble(field.Seed^3u);
    U32 oldDigest=Scramble(field.Seed^5u),newDigest=Scramble(field.Seed^7u);
    for (int k=0;k<gridWidth*gridWidth;++k)
    {
        const double x=(k%gridWidth-128)*step,y=(k/gridWidth-128)*step;
        const double old=before[k]=TerrainHeight(field,5,x,y);
        const double next=after[k]=TerrainHeight(field,7,x,y);
        assert(next==TerrainHeight(field,6,x,y));
        oldDigest=Scramble(oldDigest^U32(std::lround(100.*old)));
        newDigest=Scramble(newDigest^U32(std::lround(100.*next)));
        assert(std::isfinite(next) && std::abs(100.*next-std::round(100.*next))<1.e-8);
        if (old<=25. || (x*x+y*y<=100.) || (x>=0. && y==0.)) assert(old==next);
        assert((old>0.)==(next>0.));
        if (k%29==0)
        {
            assert(next==TerrainHeight(field,7,x,y));
            for (int v : {1,2}) assert(TerrainHeight(field,v,x,y)==field.Height(x,y));
            for (int v : {3,4}) assert(TerrainHeight(field,v,x,y)==old);
        }
        hash=Scramble(hash^U32(std::lround(100.*old)));
    }
    if (!reference) return;
    if (field.Seed==1166u)
    {
        assert(oldDigest==0x84252641u && newDigest==0x84a44bd3u);
        std::printf("Windward digest %08x -> %08x\n",oldDigest,newDigest);
#ifdef WINDWARD_MAP
        for (int k=0;k<gridWidth*gridWidth;++k)
            std::printf("grid %ld %ld\n",std::lround(100.*before[k]),std::lround(100.*after[k]));
#endif
    }
    // Pin an existing pre-v6 reference independently of code-path equality.
    if (field.Seed==31u) assert(hash==0x54207c44u);
    const auto a=Measure(before),b=Measure(after);
    std::printf("seed=%u crest m %.2f -> %.2f worst fold m %.2f -> %.2f sharp %d -> %d\n",
                field.Seed,a.Peak,b.Peak,a.Worst,b.Worst,a.Sharp,b.Sharp);
    assert(b.Peak>.83*a.Peak && b.High>.88*a.High);
    assert(b.Energy<.65*a.Energy && b.Worst<.72*a.Worst && b.Sharp<a.Sharp);

    // Reference coves should drain through the same edges at the same
    // heights, down to the fractional final crossing into open water.
    const auto previous=TraceCreek(field,5,true,[&](int k){return before[k]*100.;});
    const auto current=TraceCreek(field,7,true,[&](int k){return after[k]*100.;});
    assert(previous.Count>=2 && previous.Count==current.Count);
    for (int i=0;i<previous.Count;++i)
    {
        const auto& p=previous.Points[i];
        const auto& q=current.Points[i];
        assert(p.Index==q.Index && p.Fraction==q.Fraction && p.DistanceM==q.DistanceM);
        assert(before[p.Index]==after[p.Index]);
    }
}
}

int main()
{
    for (auto seed : {1166u,31u,109u,456u,781u,3328u})
        Check({seed,512.,84.},true);
    Check({1166u,256.,150.},false);
    Check({1166u,1024.,10.},false);
    std::puts("Ridge PASS");
}
