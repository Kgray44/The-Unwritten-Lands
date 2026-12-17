#include "../Source/UnwrittenLands/CoastBends.h"
#include "../Source/UnwrittenLands/CoastCreek.h"
#include "../Source/UnwrittenLands/CoastLandform.h"
#include <cassert>
#include <cstdio>

using namespace Coast;

double Distance(const RillPoint& q,const RillPoint& a,const RillPoint& b)
{
    const double dx=b.X-a.X, dy=b.Y-a.Y;
    const double t=std::clamp(((q.X-a.X)*dx+(q.Y-a.Y)*dy)/(dx*dx+dy*dy),0.,1.);
    return std::hypot(q.X-a.X-t*dx,q.Y-a.Y-t*dy);
}

void Check(const Field& field,const RillPoint* raw,int count)
{
    RillPoint out[BendCapacity],alias[BendCapacity];
    std::copy_n(raw,count,alias);
    const int n=BendCourse(field,raw,count,out);
    assert(n>=2 && n<=BendCapacity);
    assert(BendCourse(field,alias,count,alias)==n);
    double lo=0.,hi=0.,deviation=0.,maxTurn=0.;
    int turns=0,side=0;
    for (int i=0;i<n;++i)
    {
        const auto& b=out[i];
        assert(b.X==alias[i].X && b.Y==alias[i].Y && b.Z==alias[i].Z && b.Along==alias[i].Along);
        if (i==0 || i==n-1)
        {
            const auto& ref=raw[i==0 ? 0 : count-1];
            assert(b.X==ref.X && b.Y==ref.Y && b.Z==ref.Z);
        }
        double nearest=1.e6;
        for (int j=1;j<count;++j) nearest=std::min(nearest,Distance(b,raw[j-1],raw[j]));
        deviation=std::max(deviation,nearest);
        if (b.X>=-24. && b.X<=110.)
        {
            const double off=b.Y+28.;
            lo=std::min(lo,off); hi=std::max(hi,off);
            if (std::abs(off)>1.)
            {
                const int next=off>0. ? 1 : -1;
                if (side && side!=next) ++turns;
                side=next;
            }
        }
        if (!i) continue;
        const auto& a=out[i-1];
        const double len=std::hypot(b.X-a.X,b.Y-a.Y);
        assert(len>=1. && len<=2. && a.Z>b.Z);
        assert(std::abs(b.Along-a.Along-len)<1.e-8);
        assert(Distance({0.,0.,0.,0.},a,b)>=10.5);
        if (i>1)
        {
            const auto& c=out[i-2];
            const double dot=(b.X-a.X)*(a.X-c.X)+(b.Y-a.Y)*(a.Y-c.Y);
            maxTurn=std::max(maxTurn,std::acos(std::clamp(dot/(len*(a.Along-c.Along)),-1.,1.)));
        }
        for (int j=0;j<i;++j)
            if (b.Along-out[j].Along>8.) assert(std::hypot(b.X-out[j].X,b.Y-out[j].Y)>=6.);
    }
    std::printf("seed=%u input=%d output=%d span=%.2f..%.2f turns=%d dev=%.2f length=%.2f angle=%.2f\n",
                field.Seed,count,n,lo,hi,turns,deviation,out[n-1].Along,maxTurn*57.29578);
    assert(deviation<=7. && maxTurn<.364 && hi-lo>5. && turns>=4);
}

int main()
{
    Field field{1166u,512.,84.};
    auto height=[&](int k){return 100.*TerrainHeight(field,3,(k%257-128)*4.,(k/257-128)*4.);};
    const auto route=TraceCreek(field,3,true,height);
    assert(route.Count>2);
    RillPoint raw[CreekRoute::Capacity];
    for (int i=0;i<route.Count;++i)
    {
        const auto& p=route.Points[i];
        const int k=p.Index;
        auto& b=raw[i];
        b={(k%257-128)*4.,(k/257-128)*4.,height(k)*.01,p.DistanceM};
        if (i)
        {
            const auto& a=raw[i-1];
            b={Mix(a.X,b.X,p.Fraction),Mix(a.Y,b.Y,p.Fraction),Mix(a.Z,b.Z,p.Fraction),b.Along};
        }
    }
    Check(field,raw,route.Count);
    const RillPoint straight[]={{-60.,-28.,27.,0.},{140.,-28.,0.,200.}};
    Check(field,straight,2);
    Check({31u,512.,84.},straight,2);
    RillPoint bad[]={{-40.,0.,10.,0.},{40.,0.,0.,80.}},out[BendCapacity];
    assert(!BendCourse(field,bad,2,out));
    bad[1].Z=11.;
    assert(!BendCourse(field,bad,2,out));
    assert(!BendCourse(field,nullptr,2,out));
    const RillPoint crossed[]={{10.,10.,12.,0.},{90.,90.,8.,std::hypot(80.,80.)},
                               {10.,90.,5.,80.+std::hypot(80.,80.)},
                               {90.,10.,0.,80.+2.*std::hypot(80.,80.)}};
    assert(!BendCourse(field,crossed,4,out));
    std::puts("Bends PASS");
}
