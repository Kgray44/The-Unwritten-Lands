// Standalone controlled source test. No claim of a rendered waterfall.
#include "Verdant/Zephyr/Plunge.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Leave assertions enabled
#endif
namespace P=Verdant::Zephyr::Plunge;

static P::Feed Fall()
{
    return {{-190.,0.,730.},{0.,0.,130.},{210.,0.,-850.},1.5,.72,
            {true,130.,{0.,0.,1.},{40.,0.,0.}},true};
}

static void Vetoes()
{
    const auto off=[](P::Feed f)
    {
        return P::Allow(f,{0.,390.,300.},1.,640).Max==0;
    };
    auto f=Fall();
    assert(!off(f));
    f.RateM3s=0.; assert(off(f));
    f=Fall();f.LipCm.Z=f.ImpactCm.Z;assert(off(f));
    f=Fall();f.Pool.Valid=false;assert(off(f));
    f=Fall();f.IncomingCmS.Z=95.;assert(off(f));
    f=Fall();f.Inland=false;assert(off(f)); // mouth uses the existing outlet effect
    f=Fall();f.Pool.Height-=4.;assert(off(f));
    f=Fall();
    assert(!P::Allow(f,{},0.,640).Max && !P::Allow(f,{},1.,64).Max);
    assert(P::Allow(f,{},1.,65).Max==1 && P::Allow(f,{},1.,68).Max==4);
    P::Source state;
    unsigned count=0;
    const auto submit=[&](P::Launch){++count;};
    assert(state.Emit(0.,f,{},1.,640,submit)==4);
    assert(!state.Emit(0.,f,{},1.,640,submit));
    assert(state.Emit(60.,f,{},1.,640,submit)==4 && count==8);
}

static void Direction()
{
    P::Source a,b;
    auto f=Fall(),g=f;
    g.IncomingCmS.X*=-1.;
    g.LipCm.X*=-1.;
    g.Pool.Flow.X*=-1.;
    g.Humidity=.06;
    P::Launch first[4]{};
    unsigned i=0;
    a.Emit(0.,f,{},1.,640,[&](P::Launch p){first[i++]=p;});
    assert(i==4);
    i=0;
    b.Emit(0.,g,{},1.,640,[&](P::Launch p)
    {
        const auto& q=first[i++];
        assert(p.Velocity.X<0. && p.Velocity.X==-q.Velocity.X && p.Velocity.Y==-q.Velocity.Y);
        assert(p.Velocity.Z==q.Velocity.Z && p.Velocity.Z>0.);
        if (p.Mist) assert(p.Life<q.Life && p.Opacity<q.Opacity);
        else assert(p.Life==q.Life);
    });
    assert(i==4);
}

static void Reentry()
{
    unsigned clipped=0;
    for (double v:{-15.,0.,25.,53.,70.,86.,109.})
    for (double h:{.5,3.,6.})
    for (double t:{.42,.6,.72,.94})
    {
        const double life=P::MistTime(v,h,t);
        const auto depth=[&](double age)
        {
            return h+(v+165./1.8)*(1.-std::exp(-1.8*age))/1.8-165.*age/1.8;
        };
        assert(life>0. && life<=t && depth(life)>=-1.e-6);
        if (life<t)
        {
            ++clipped;
            assert(depth(life+.001)<0.);
        }
    }
    assert(clipped>0 && clipped<84);
}

static unsigned Minute(double range)
{
    P::Source emitter;
    unsigned total=0,veils=0,peak=0;
    const auto f=Fall();
    for (int i=0;i<1440;++i)
    {
        const unsigned n=emitter.Emit(i/24.,f,{range,0.,130.},1.,640,[&](P::Launch p)
        {
            assert(p.Start.Finite() && p.Velocity.Finite() && p.Start.Z>130.);
            assert(p.Life>0 && p.Life<1.1 && p.Size<=8.);
            assert(p.Opacity>0. && p.Opacity<=(p.Mist ? .0861f : .82f));
            if (p.Mist)
            {
                const double z=p.Start.Z+(p.Velocity.Z+165./1.8)*(1.-std::exp(-1.8*p.Life))/1.8-165.*p.Life/1.8;
                assert(z>=f.Pool.Height-.0001);
            }
            veils+=unsigned(p.Mist);
        });
        total+=n;
        peak=std::max(peak,n);
    }
    std::printf("range_cm=%.0f count=%u mist=%u peak=%u\n",range,total,veils,peak);
    assert(peak<=4 && total<=1920);
    return total;
}

int main()
{
    Reentry();
    Vetoes();
    Direction();
    const auto nearCount=Minute(650.),middle=Minute(1700.),farCount=Minute(3000.);
    assert(nearCount>middle && middle>farCount && farCount>0 && Minute(3600.)==0);
}
