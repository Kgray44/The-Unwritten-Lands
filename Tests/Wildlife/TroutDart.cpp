// Same sensing, pressure decisions, sampled legs and idle path as the host.
#include "../../Source/UnwrittenLands/Wildlife/TroutDart.h"
#include <cassert>
#include <cstdio>
#include <vector>
#ifdef NDEBUG
#error This test requires assertions.
#endif
using namespace Wilds;
namespace D=Wilds::Dart;
struct Leg
{
    int Mode=0;
    double X=0.,Y=0.,ToX=0.,ToY=0.,Start=0.,Duration=1.,Turn=0.;
};
using Feet=std::vector<D::Foot>;
static D::Point Point(Drift d){return {d.Along,d.Across};}
int main()
{
    const auto wet=[](double x,double y,double){return std::abs(x)<=650. && std::abs(y)<=120.;};
    const auto idle=[](double time){return Swim(19223,0,time,625.,625.);};
    int cases=0;
    for (int i=0;i<120;++i)
    {
        const double now=i*.913;
        const auto start=idle(now);
        for (double speed:{0.,1.5,6.5})
        for (double side:{-1.,1.})
        {
            Leg leg;
            Feet feet{{start.Along+side*15.,start.Across,-11.,speed,speed?0.:99.}};
            const auto decision=D::Guide(leg,now,start,625.,625.,feet,false,.4,wet,idle);
            assert(decision.Alarm && decision.Updated && leg.Mode==1);
            assert((leg.ToX-start.Along)*side<=0.);
            const auto first=D::Sample(leg,now,start);
            assert(D::Range(Point(first),Point(start))<.001);
            const D::Point pressure{feet[0].X,feet[0].Y};
            double previous=15.;
            for (int j=1;j<=40;++j)
            {
                const auto t=now+j*leg.Duration/40.;
                const auto p=Point(D::Sample(leg,t,idle(t)));
                const double gap=D::Range(p,pressure);
                assert(gap+.001>=previous && wet(p.X,p.Y,D::BodyM));
                previous=gap;
            }
            assert(previous>=45.);
            ++cases;
        }
    }
    // Direct contact, sustained pressure, approach from the far side
    // during the same alarm, then leave a walker on the former route.
    Leg state;
    Feet people{{0.,0.,-12.,0.,90.}};
    auto center=[](double){return Drift{0.,0.,0.};};
    auto first=D::Guide(state,0.,center(0.),625.,625.,people,false,.5,wet,center);
    assert(first.Alarm && state.Mode==1 && std::abs(state.ToX)>280.);
    const double direction=std::copysign(1.,state.ToX);
    auto mid=D::Sample(state,.4,center(0.));
    people[0].X=mid.Along+direction*62.;
    auto again=D::Guide(state,.4,mid,625.,625.,people,true,.3,wet,center);
    assert(again.Alarm && again.Updated && direction*(state.ToX-mid.Along)<-200.);
    assert(D::Range(Point(D::Sample(state,.4,mid)),Point(mid))<.001);
    for (int k=5;k<125;++k)
    {
        const auto t=k*.1;
        auto fish=D::Sample(state,t,center(t));
        D::Guide(state,t,fish,625.,625.,people,true,.3,wet,center);
        assert(direction*(people[0].X-fish.Along)>=61.);
    }
    // Both sides occupied, no longitudinal exit. Take a wet lateral line.
    Feet split{{-65.,0.,0.,0.,120.},{65.,0.,0.,0.,120.}};
    Leg flank;
    D::Guide(flank,0.,center(0.),300.,300.,split,true,.6,wet,center);
    assert(flank.Mode==1 && flank.ToX==0. && std::abs(flank.ToY)>80.);
    std::reverse(split.begin(),split.end());
    Leg reversed;
    D::Guide(reversed,0.,center(0.),300.,300.,split,true,.6,wet,center);
    assert(flank.ToY==reversed.ToY);
    // Pinned at the last surveyed station. Never reverse across the walker.
    for (double sign:{-1.,1.})
    {
        Leg pin;
        const Drift tip{sign*625.,0.,0.};
        Feet close{{sign*599.,0.,0.,0.,60.}};
        auto c=D::Guide(pin,0.,tip,625.,625.,close,true,.6,wet,center);
        assert(c.Alarm && pin.Mode==1 && pin.ToX==tip.Along && std::abs(pin.ToY)>80.);
        auto blocked=[](double,double,double){return false;};
        Leg stop;
        c=D::Guide(stop,0.,tip,625.,625.,close,true,.6,blocked,center);
        assert(c.Alarm && stop.Mode==3 && stop.X==stop.ToX && stop.Y==stop.ToY);
        assert(D::Sample(stop,.18,tip).Travel==0.);
        D::Guide(stop,.4,tip,625.,625.,close,true,.6,wet,center);
        assert(stop.Mode==1);
    }
    // A dry interruption or a person anywhere on the line disqualifies it.
    assert(!D::Corridor({0.,0.},{320.,0.},[](double x,double,double){return x<120. || x>160.;}));
    assert(!D::Clear({0.,0.},{340.,0.},Feet{{183.,0.,0.,0.,0.}},145.));
    Leg hold;
    people={{0.,0.,-10.,0.,200.}};
    bool wary=false;
    for (int k=0;k<=200;++k)
    {
        double t=k*.1;
        auto fish=D::Sample(hold,t,center(t));
        const auto result=D::Guide(hold,t,fish,625.,625.,people,wary,.8,wet,center);
        wary=result.Alarm;
        if (k>=10) assert(std::abs(fish.Along)>250.);
    }
    people.clear();
    D::Point last=Point(D::Sample(hold,20.,center(20.)));
    for (int k=201;k<=320;++k)
    {
        double t=k*.1;
        const auto fish=D::Sample(hold,t,center(t));
        D::Guide(hold,t,fish,625.,625.,people,false,.8,wet,center);
        assert(D::Range(last,Point(fish))<19.);
        last=Point(fish);
    }
    assert(!hold.Mode && last.X==0.);
    std::printf("PASS %d contacts, stationary 20s, mid-leg redirection, opposite ends, split walkers, bank gap, retry and continuous recovery\n",cases);
}
