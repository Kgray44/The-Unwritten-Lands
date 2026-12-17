#include "../Source/UnwrittenLands/CoastStep.h"
#include <cassert>
#include <cstdio>

int main()
{
    using Coast::CreekStep;
    assert(Coast::Immersion(35.)==0. && Coast::Immersion(60.)==1.);
    assert(Coast::Immersion(47.5)==.5);
    for (int count=2;count<=52;count++)
    for (int i=0;i<count;++i)
    for (double jitter:{0.,.37,1.})
    {
        assert(Coast::BowDelay(i,count,jitter,.025,0.)==.025);
        const double delay=Coast::BowDelay(i,count,jitter,.025,1.);
        assert(delay>=0. && delay<=.155001);
        if (i>=2) assert(delay>Coast::BowDelay(i-2,count,jitter,.025,1.));
        if (i%2) assert(delay==Coast::BowDelay(i-1,count,jitter,.025,1.));
    }
    // A translating inclined surface and a walker sharing its velocity.
    assert(Coast::BowRise(10.,-5.,.1,100.,-50.,20.,-.3,.2,1.)==2.);
    assert(Coast::BowRise(30.,10.,.1,100.,0.,20.,-.3,.2,1.)==6.);
    assert(Coast::BowRise(100.,0.,.1,0.,0.,0.,-1.,0.,0.)==25.);
    const auto shin=Coast::Waterline(-20.,20.,60.,65.,105.);
    assert(shin.ankle==.5 && shin.knee==.5);
    const auto thigh=Coast::Waterline(-60.,-20.,20.,25.,65.);
    assert(thigh.knee==.5 && thigh.hip==.5);
    const auto chest=Coast::Waterline(-105.,-65.,-25.,-20.,20.);
    assert(chest.pelvis==.5 && chest.chest==.5);
    double previousX=45.;
    for (int i=0;i<=1800;++i)
    {
        const double d=i*.1;
        const auto w=Coast::Waterline(10.-d,50.-d,90.-d,95.-d,135.-d);
        assert(std::abs(w.ankle+w.knee+w.hip+w.pelvis+w.chest-1.)<1.e-9);
        const double x=std::lerp(45.,w.ankle*30.+w.knee*20.+w.hip*10.+w.chest*4.,Coast::Immersion(d));
        assert(std::abs(x-previousX)<.25);
        if (d>=90.) assert(x<=4.);
        previousX=x;
    }
    // Bent leg parallel to the water must not divide by zero.
    assert(Coast::Waterline(0.,0.,22.,28.,60.).ankle==1.);
    for (double lift : {15.,45.,95.,160.,250.,416.})
    {
        const double t=Coast::Reentry(lift);
        const double z=3.+(lift+980./1.45)*(1.-std::exp(-1.45*t))/1.45-980.*t/1.45;
        assert(t>0. && t<1. && std::abs(z)<.01);
    }
    assert(Coast::WaterStrike(0.,0.,500.,0.,0.,0.).Count==0);
    assert(Coast::WaterStrike(0.,0.,500.,0.,0.,20.).Count>40);
    assert(Coast::WaterStrike(780.,0.,600.,-90.,0.,20.).Count==52);
    for (double speed : {31.,142.5,430.,600.,880.})
    for (double flow : {0.,35.,110.,180.,243.})
    {
        int previous=0;
        for (double depth : {-1.,0.,.05,1.,3.,6.,10.,15.,18.,30.,60.})
        {
            auto with=CreekStep(speed,0.,flow,0.,depth);
            auto against=CreekStep(-speed,0.,flow,0.,depth);
            auto across=CreekStep(0.,speed,flow,0.,depth);
            auto turn=CreekStep(0.,speed,0.,flow,depth);
            assert(with.Count>=previous && with.Count<=across.Count && across.Count<=against.Count);
            assert(with.Gain<=across.Gain && across.Gain<=against.Gain);
            assert(with.Count==turn.Count && with.CarryX==turn.CarryY && with.CarryY==0.);
            assert(against.Count<=52 && with.CarryX>=0. && with.CarryX<=135.0001);
            if (depth<=0.) assert(against.Count==0);
            previous=with.Count;
        }
    }
    auto wet=CreekStep(430.,0.,0.,0.,26.);
    assert(wet.Count==32 && std::abs(wet.Gain-.86)<.0001);
    const auto back=CreekStep(430.,0.,-100.,0.,26.);
    const auto down=CreekStep(430.,0.,100.,0.,26.);
    assert(back.Count>wet.Count && wet.Count>down.Count && back.CarryX<0. && down.CarryX>0.);
    const auto first=CreekStep(142.5,0.,0.,0.,26.);
    assert(CreekStep(142.5,0.,85.,0.,26.).Count<first.Count);
    assert(CreekStep(142.5,0.,-85.,0.,26.).Count>first.Count);
    std::printf("PASS step current down=%d still=%d upstream=%d\n",down.Count,wet.Count,back.Count);
}
