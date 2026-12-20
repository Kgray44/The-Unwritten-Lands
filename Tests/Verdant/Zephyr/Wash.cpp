// Standalone MSVC /std:c++20 /EHsc /O2 /ISource/UnwrittenLands. Keep asserts.
#include "Verdant/Zephyr/Wash.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Enable assertions in the wading fixture
#endif

namespace W=Verdant::Zephyr::Wading;
using W::Point;
using W::Water;
using W::Stage;

static unsigned Step(W::Trail& trail,Water surface,double speed,double strike=0.,
                     double depth=12.,double wet=1.,double time=0.,unsigned side=0)
{
    const Point body{speed,0.,0.};
    return trail.Contact(time,side,{0.,0.,surface.Height},body,body,strike,depth,1.,wet,surface);
}

static void Contacts()
{
    W::Trail trail;
    Water creek{true,280.,{0.,0.,1.},{155.,0.,0.}};
    assert(!Step(trail,{},350.));
    assert(!Step(trail,creek,350.,0.,0.));
    assert(!Step(trail,creek,350.,0.,12.,0.));
    assert(!Step(trail,creek,0.));
    assert(!Step(trail,creek,155.,0.,12.,1.,.2));
    assert(!trail.Live);
    assert(Step(trail,creek,0.,590.,12.,1.,.4)==4);
    assert(!Step(trail,creek,0.,590.,12.,1.,.4));
    assert(trail.Slots[2].State==Stage::Mist);
    // A single crossing just below the surface must survive the weight
    // already applied by the shared contact owner. No second deep impact.
    W::Trail entry;
    const Point line{0.,0.,creek.Height};
    const double partial=W::Ease(0.,3.5,.55);
    assert(entry.Contact(0.,1,line,{},{},315.,.55,partial,1.,creek)>0);
    assert(!entry.Contact(.02,1,line,{},{},0.,7.,1.,1.,creek));
    assert(!entry.Contact(.5,1,line,{},{},315.,0.,1.,1.,creek));
    assert(!entry.Contact(.6,1,line,{},{},315.,15.,1.,0.,creek));
    W::Trail slow;
    assert(Step(slow,Water{true,0.},50.)==1);
    assert(!Step(slow,Water{true,0.},50.,0.,12.,1.,.04));
    assert(Step(slow,Water{true,0.},50.,0.,12.,1.,.3)==1);
    W::Trail ankle,knee,reverse;
    creek.Flow.X=-155.;
    assert(Step(ankle,creek,200.)==1 && Step(knee,creek,200.,0.,62.)==1);
    assert(ankle.Slots[0].Velocity.Z>knee.Slots[0].Velocity.Z);
    assert(ankle.Slots[0].Velocity.X<0.);
    creek.Flow.X=155.;
    assert(Step(reverse,creek,-200.)==1 && reverse.Slots[0].Velocity.X>0.);
    assert(std::abs(ankle.Slots[0].Velocity.X+reverse.Slots[0].Velocity.X)<1.e-7);
    assert(!Step(ankle,creek,-200.,0.,12.,1.,.02));
    W::Trail full;
    for (unsigned i=0;i<20;++i) Step(full,creek,-200.,0.,12.,1.,double(i));
    assert(full.Live==W::Trail::Limit-4);
    assert(Step(full,creek,-200.,570.,12.,1.,20.)==4);
    assert(full.Live==W::Trail::Limit);
}

static void Flight()
{
    W::Trail trail;
    const Water calm{true,110.};
    assert(Step(trail,calm,350.,515.)==4);
    for (int i=0;i<3;++i)
    {
        auto a=trail.Slots[i],b=a;
        const Point wind{0.,740.,0.};
        W::Trail::Fly(a,.1,wind);
        for (int n=0;n<6;++n) W::Trail::Fly(b,1./60.,wind);
        assert((a.P-b.P).Length2()<1.e-16 && (a.Velocity-b.Velocity).Length2()<1.e-16);
    }
    auto exposed=trail,sheltered=trail;
    for (int i=0;i<3;++i)
    {
        W::Trail::Fly(exposed.Slots[i],.1,{0.,740.,0.});
        W::Trail::Fly(sheltered.Slots[i],.1,{});
    }
    const auto offset=[&](int i){return exposed.Slots[i].P.Y-sheltered.Slots[i].P.Y;};
    assert(offset(2)>offset(1) && offset(1)>offset(0) && offset(0)>0.);
    // A crest catches the entire sheet. Only the heavy bead can float.
    Water wave{true,160.,{.6,0.,.8},{95.,0.,10.}};
    const auto sample=[&](Point){return wave;};
    const auto submit=[](const auto&,double,double){return true;};
    const auto hit=trail.Advance(1./60.,{},{},sample,submit);
    assert(hit.Returned==4 && hit.Live==2 && hit.Submitted==2);
    const auto& p=trail.Slots[0];
    assert(p.State==Stage::Adrift && p.P.Z==wave.Height+.55);
    const auto start=p.P;
    wave.Height-=3.;
    wave.Flow.X=-190.;
    trail.Advance(.04,{},{},sample,submit);
    assert(p.P.X>start.X && p.Velocity.X==-190. && p.P.Z==wave.Height+.55);
    trail.Advance(.04,{},{},sample,submit);
    assert(p.P.X<start.X);
    wave.Valid=false;
    const auto dry=trail.Advance(.04,{},{},sample,submit);
    assert(dry.Dry==2 && dry.Live==0 && !trail.Live);
}

static void Minute(double hz)
{
    W::Trail trail;
    unsigned peak=0,queries=0,events=0,returns=0,quiet=0;
    const double dt=1./hz;
    for (int i=0;i<int(60*hz);++i)
    {
        const double t=i*dt;
        Water river{t<54.,110.+4.*std::sin(t*3.),{0.,0.,1.},{t<30. ? -125. : 165.,0.,12.*std::cos(t*3.)}};
        const double speed=t<4. || t>50. ? 0. : (t<30. ? 315. : -340.);
        for (unsigned side=0;side<2;++side)
            events+=Step(trail,river,speed,i==int(8*hz) ? 460. : 0.,27.,1.,t,side);
        unsigned samples=0,free=2;
        const auto report=trail.Advance(dt,{0.,0.,260.},{0.,430.,0.},
            [&](Point){++samples;return river;},
            [&](const W::Particle& p,double radius,double opacity)
            {
                assert(p.P.Finite() && p.Velocity.Finite() && radius>0. && radius<7.);
                assert(opacity>=0. && opacity<=1.);
                if (!free) return false;
                --free;
                return true;
            });
        assert(samples==report.Probes && samples<=W::Trail::Limit && report.Live<=W::Trail::Limit);
        assert(report.Submitted<=2 && report.Submitted+report.Clipped==report.Live);
        if (t<4. || t>52.) assert(!report.Live && !samples);
        queries+=samples;
        returns+=report.Returned;
        peak=std::max(peak,report.Live);
        quiet+=!report.Live;
    }
    assert(events && returns && quiet && !trail.Live);
    std::printf("wash %.0f Hz births=%u returned=%u peak=%u probes=%u quiet=%u\n",hz,events,returns,peak,queries,quiet);
}

int main()
{
    Contacts();
    Flight();
    Minute(24.);
    Minute(60.);
    std::puts("PASS controlled wading");
}
