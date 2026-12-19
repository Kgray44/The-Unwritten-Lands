#include "../../Source/UnwrittenLands/Verdant/Terra/Valley.h"
#include "../../Source/UnwrittenLands/CoastRill.h"
#include <cassert>
#include <cstdio>
#include <limits>

// Exercise the real saved Cove course. Its last row has just one candidate
// but still participates in the cost calculation.
int main()
{
    const Coast::Field f{1166u,512.,84.};
    const auto world=Terra::Valley::GenerateCove(f);
    assert(world.Valid() && world.Digest==0x13780f7cu && world.Course.Count==46);
    const auto height=[&](int k){return world.HeightCm(k);};
    const auto ground=[&](double x,double y)
    {
        const auto q=Coast::RillFace(x/4.,y/4.);
        const int k=(q.Y+128)*257+q.X+128;
        return q.At(height(k),height(k+q.Step),height(k+257*q.Step))*.01;
    };
    Coast::RillPoint source[Coast::CreekRoute::Capacity]{},result[Coast::BendCapacity]{};
    for(int i=0;i<world.Course.Count;++i)
    {
        const auto& a=world.Course.Points[i];
        const int k=a.Index;
        auto& p=source[i];
        p={(k%257-128)*4.,(k/257-128)*4.,height(k)*.01,a.DistanceM};
        if (!i) continue;
        const auto& last=source[i-1];
        p.X=Coast::Mix(last.X,p.X,a.Fraction);
        p.Y=Coast::Mix(last.Y,p.Y,a.Fraction);
        p.Z=Coast::Mix(last.Z,p.Z,a.Fraction);
    }
    for(bool poison:{true,false})
    {
        bool reached=false;
        const int count=Coast::FitCourse(f,source,world.Course.Count,result,
            [&](const Coast::RillPoint* line,double* offsets,int n)
            {
                reached=true;
                assert(offsets[0]==0. && offsets[n-1]==0.);
                if (poison) offsets[n-1]=std::numeric_limits<double>::quiet_NaN();
                return Coast::Bends::Drain(line,offsets,n,ground);
            });
        assert(reached && count==(poison ? 0 : 130));
    }
    std::puts("Cove fixed endpoints PASS, invalid outlet rejected, 130 fitted points restored");
}

