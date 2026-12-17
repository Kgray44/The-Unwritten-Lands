#include "../Source/UnwrittenLands/CoastCreek.h"
#include "../Source/UnwrittenLands/CoastLandform.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace Coast;
constexpr int Width=257;
constexpr int ReadLimit=CreekRoute::Sources*(1+6*(CreekRoute::Capacity-1)+256);

// Read only requested grid vertices, in the same coordinates as Island.cpp.
double HeightCm(const Field& field, int k)
{
    assert(k>=0 && k<Width*Width);
    const double step=field.Radius/128.;
    return TerrainHeight(field,3,(k%Width-128)*step,(k/Width-128)*step)*100.;
}

void Check(const Field& field, bool reference=false)
{
    int reads=0;
    auto sample=[&](int k) { ++reads; return HeightCm(field,k); };
    for (int version : {0,1,2,LatestRecipe+1})
        assert(TraceCreek(field,version,true,sample).Count==0);
    assert(TraceCreek(field,3,false,sample).Count==0 && reads==0);
    const auto a=TraceCreek(field,3,true,sample);
    assert(reads>0 && reads<=ReadLimit);
    const int firstReads=reads;
    const auto b=TraceCreek(field,4,true,sample);
    assert(a.Count==b.Count && reads==2*firstReads);
    assert(a.Count>=0 && a.Count<=CreekRoute::Capacity);
    for (int i=0; i<a.Count; ++i)
    {
        const auto& p=a.Points[i];
        assert(p.Index==b.Points[i].Index && p.Fraction==b.Points[i].Fraction &&
               p.DistanceM==b.Points[i].DistanceM);
        assert(p.Index%Width>=8 && p.Index%Width<248 && p.Index/Width>=8 && p.Index/Width<248);
        const double z=HeightCm(field,p.Index);
        if (i==0)
        {
            assert(z>=800. && p.DistanceM==0. && p.Fraction==1.);
            continue;
        }
        const auto& previous=a.Points[i-1];
        const int dx=p.Index%Width-previous.Index%Width;
        const int dy=p.Index/Width-previous.Index/Width;
        assert(std::abs(dx)+std::abs(dy)==1 || (std::abs(dx)==1 && dy== -dx));
        const double start=HeightCm(field,previous.Index);
        const double step=field.Radius/128.*std::hypot(double(dx),double(dy));
        assert(start>0. && start>z && (start-z)<=47.*step+1.e-8);
        assert(p.Fraction>0. && p.Fraction<=1.);
        assert(std::abs(p.DistanceM-previous.DistanceM-step*p.Fraction)<1.e-8);
        if (i+1<a.Count) assert(z>0. && p.Fraction==1.);
        else
        {
            assert(z<=0. && std::abs(Mix(start,z,p.Fraction))<1.e-8 && p.DistanceM>=24.);
            for (int k=p.Index+1; k%Width!=0; ++k) assert(HeightCm(field,k)<0.);
        }
    }
    if (reference)
    {
        assert(a.Count==43);
        const auto& last=a.Points[a.Count-1];
        assert(a.Points[0].Index==116*Width+108 && last.Index==115*Width+150);
        assert(std::abs(last.Fraction-5./26.)<1.e-8);
        assert(std::abs(last.DistanceM-166.426085)<1.e-5);
        std::printf("creek points=%d distance_m=%.4f reads=%d\n",a.Count,last.DistanceM,firstReads);
    }
}
}

int main()
{
    // The generator identity changes, while the entire coarse Windward
    // surface (and therefore the route inputs) remains bit-identical.
    const Field windward{1166u,512.,84.};
    U32 oldKey=Scramble(windward.Seed^3u),newKey=Scramble(windward.Seed^4u);
    U32 drainageKey=Scramble(windward.Seed^5u);
    for (int k=0;k<Width*Width;++k)
    {
        const double z=HeightCm(windward,k);
        assert(z==TerrainHeight(windward,4,(k%Width-128)*4.,(k/Width-128)*4.)*100.);
        const U32 cm=U32(int(std::round(z)));
        oldKey=Scramble(oldKey^cm);
        newKey=Scramble(newKey^cm);
        assert(z==TerrainHeight(windward,5,(k%Width-128)*4.,(k/Width-128)*4.)*100.);
        drainageKey=Scramble(drainageKey^cm);
    }
    assert(oldKey==0x65c76b9bu && newKey==0x6670f321u);
    assert(drainageKey==0x84252641u);
    std::printf("Windward v3=%08x v4=%08x\n",oldKey,newKey);
    const Field coast{109u,512.,84.};
    Check(coast,true);
    for (U32 seed : {0u,31u,781u,4294967295u})
    for (double radius : {256.,512.,1024.})
        Check({seed,radius,84.});

    // Sinks, unsupported drops, overlong descents and inland ponds must
    // produce no partial route. These functions return centimetres.
    auto reject=[&](auto terrain)
    {
        int reads=0;
        const auto result=TraceCreek(coast,3,true,[&](int k)
        {
            assert(k>=0 && k<Width*Width);
            ++reads;
            return terrain(k%Width);
        });
        assert(result.Count==0 && reads<=ReadLimit);
    };
    reject([](int){ return 1200.; });
    reject([](int x){ return 200.*(151-x); });
    reject([](int x){ return 30.*(224-x); });
    reject([](int x){ return x>158 ? 1000. : 60.*(151-x); });
    reject([](int){ return std::numeric_limits<double>::quiet_NaN(); });
    std::puts("Creek PASS");
}
