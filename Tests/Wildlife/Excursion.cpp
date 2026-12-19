#include "../../Source/UnwrittenLands/Wildlife/WildExcursion.h"
#include <cassert>
#include <cstdio>

using namespace Wilds;
using namespace Wilds::Excursion;

int main()
{
    assert(!Pair(314.,0.) && Pair(315.,910.) && !Pair(700.,911.) && !Pair(756.,10.));
    assert(SurveyDue(31,0,.7,false,false) && !SurveyDue(31,0,.7,true,false));
    assert(!SurveyDue(31,0,.7,false,true) && !SurveyDue(31,0,.17,false,false));
    int portals=0,returns=0;
    for (int i=0;i<360;++i)
    {
        const double angle=i*Bark::Circle/360.;
        const auto grip=Portal(angle);
        if (!grip) continue;
        ++portals;
        assert(Bark::Clear(*grip));
        assert(std::abs(std::remainder(grip->Angle-angle,Bark::Circle))<.96);
        const auto high=Recovery(*grip);
        assert(high && high->Height>=94. && Bark::ClearPath(*grip,*high) && Bark::ClearPath(*high,*grip));
        const auto p=Bark::Surface(grip->Angle,grip->Height,true);
        assert(std::abs(std::hypot(p.X-4.,p.Y+2.)-16.)<1.e-9);
        for (int j=0;j<32;++j)
        {
            const Bark::Hold start{angle+.35*j,56.+j*2.};
            const auto low=Portal(angle,start);
            if (!low) continue;
            ++returns;
            assert(Bark::ClearPath(start,*low) && Bark::ClearPath(*low,start));
        }
    }
    assert(portals>200 && returns>100);
    const Hare::XY a{-113.,0.},b{186.,0.};
    std::array<Hare::XY,2> people{{{50.,21.},{310.,-9.}}};
    assert(Flight(a,b,people,false,false)==-1);
    std::swap(people[0],people[1]);
    assert(Flight(a,b,people,false,false)==-1);
    people[0].X=-60.;
    assert(!Flight(a,b,people,false,false));
    people[1].X=-110.;
    assert(Flight(a,b,people,true,false)==1);
    assert(!Flight(a,b,people,false,true));
    people={{{42.,0.},{-65.,0.}}};
    assert(!Flight(a,b,people,false,false));
    assert(Merit({0.,42.},people)>0. && Merit({42.,42.},people)<0.);
    for (double now:{1.,1.1,1.2,1.3})
    {
        assert(!RetryDue(now,1.32,false,13,13));
        assert(!RetryDue(now,1.32,false,13,5));
        assert(RetryDue(now,1.32,true,13,13));
        assert(RetryDue(now,1.32,false,13,15));
    }
    assert(RetryDue(1.32,1.32,false,13,13));
    // Ridge, stem 876190236785. At the original endpoint, measured
    // normal Z was .937 outward but only .910 facing the return grip.
    assert(Pad([](double offset,bool back){return offset>0. || !back;})==12.);
    assert(Pad([](double offset,bool){return offset>=20.;})==22.);
    assert(!Pad([](double,bool back){return !back;}));
    int legs=0;
    for (bool fleeing:{true,false}) for (int cm=50;cm<=980;++cm)
    {
        double gap=cm;
        for (int j=0;j<32 && gap>0.;++j)
        {
            const auto step=Step(gap,fleeing,PathUnit(cm,j,233u));
            assert(step>0. && step<=gap && step<=73.);
            gap-=step;
            ++legs;
        }
        assert(gap==0.);
    }
    for (double height:{5.5,8.,14.})
    {
        double last=0.;
        for (int i=-5;i<=205;++i)
        {
            const auto arc=At(.002*i,.4,height);
            const auto reverse=At(.4-.002*i,.4,height);
            assert(arc.Travel>=last && arc.Travel<=1. && arc.Lift>=0. && arc.Lift<=height);
            assert(std::abs(arc.Travel+reverse.Travel-1.)<1.e-9 && std::abs(arc.Lift-reverse.Lift)<1.e-9);
            if (i<=0 || i>=200) assert(!arc.Effort && !arc.Lift);
            last=arc.Travel;
        }
    }
    std::printf("PASS portals %d/360, return grips %d, step endpoints %d, pursuit, two observers, loops, arc continuity\n",
                portals,returns,legs);
}
