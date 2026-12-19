#include "../../Source/UnwrittenLands/Wildlife/WildAwareness.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace Wilds;
    for (int k=0;k<int(Count);++k)
    {
        const auto species=Species(k);
        const double radius=Catalogue[k].AlertRadius*(species==Gull?1.8:1.);
        const double vertical=species==Gull?13.1:.9;
        auto player=[&](double relativeRange,double speed,bool wary=false)
        {
            const double r=relativeRange*radius;
            return Notice(species,{r*r,vertical,speed},wary);
        };
        assert(player(2.5,6.5)==Cue::None);
        assert(player(1.2,0.)==Cue::None);
        assert(player(1.2,0.,true)!=Cue::None);
        assert(player(1.2,6.5)!=Cue::None);
        assert(Perceived(player(.7,0.),false));
        assert(Perceived(player(.7,0.),true)==(species==Trout));
        assert(Perceived(player(.1,5.),true)==(species!=Gull));
        assert(Notice(species,{1.,35.,7.},true)==Cue::None);
        assert(Notice(species,{.5,.1,std::numeric_limits<double>::quiet_NaN()},false)==Cue::None);
        Alarm response;
        // The second walker can cause an alarm while the first looks away.
        const auto distant=player(8.,0.), local=player(.6,1.);
        response.Set(1.,Perceived(distant,false) || Perceived(local,false),species);
        assert(response.At(2.,species)==1.);
        response.Set(2.,Perceived(local,false) || Perceived(distant,false),species);
        assert(response.Epoch==1.);
        response.Set(2.,Perceived(distant,false),species);
        assert(response.At(2.5,species)>0. && response.At(6.7,species)==0.);
    }
    // A trunk can hide a distant observer. It no longer silences a nearby walk.
    assert(Notice(Squirrel,{9.,-.45,1.55},false)==Cue::Footfall);
    assert(Notice(Squirrel,{25.,-.45,1.55},false)==Cue::Sight);
    assert(!Perceived(Notice(Squirrel,{9.,-.45,0.,10.},false),true));
    assert(Notice(Squirrel,{2.25,-.45,.18},false)==Cue::Footfall);
    assert(Notice(Squirrel,{49.,-.45,6.5},false)==Cue::Footfall);
    assert(!Perceived(Notice(Squirrel,{4.,-3.2,4.},false),true));
    Alarm flee{0.,0.,1.};
    double last=0.;
    for (int i=0;i<=1000;++i)
    {
        const double t=.001*i;
        const double alert=flee.At(t,Rabbit);
        const auto step=RabbitResponse(alert,false),held=RabbitResponse(alert,true);
        assert(step.Travel>=last && step.Travel<=1. && held.Travel==0.);
        if (t>=.15 && t<=.25) assert(step.Listen==1. && step.Travel==0.);
        if (t>=.96) assert(step.Travel==1. && held.Listen==1.);
        if (i) assert((step.Travel-last)*3000.<9.);
        last=step.Travel;
        auto interrupted=flee;
        interrupted.Set(t,false,Rabbit);
        const auto resume=RabbitResponse(interrupted.At(t,Rabbit),false);
        assert(step.Travel==resume.Travel && step.Listen==resume.Listen);
        assert(interrupted.At(t+4.7,Rabbit)==0.);
    }
    assert(Notice(Gull,{2.*2.,16.,0.},false)==Cue::Sight);
    assert(Notice(Gull,{36.*36.,16.,0.},false)==Cue::None);
    assert(RefugeBlocked(2.8,.4,.5,0.) && RefugeBlocked(4.6,-1.2,.3,0.));
    assert(!RefugeBlocked(-1.,0.,.5,0.) && !RefugeBlocked(3.,1.6,.4,0.));
    assert(!RefugeBlocked(3.,0.,2.4,0.) && !RefugeBlocked(8.,0.,0.,0.));
    for (int speed=0;speed<=12;++speed)
    {
        double distance=12.;
        while (Notice(Rabbit,{distance*distance,.1,double(speed)},false)==Cue::None) distance-=.01;
        assert(RefugeBlocked(distance,0.,.1,speed));
        assert(!RefugeBlocked(-distance,0.,.1,speed));
    }
    for (int k=0;k<=Rabbit;++k)
    {
        const auto type=Species(k);
        for (int speed=0;speed<32;++speed)
            assert(AlertDistance(type,speed,true)<=AlertDistance(type,6.5,true));
    }
    assert(Notice(Count,{0.,0.,0.},false)==Cue::None);
    std::printf("PASS all 10 definitions, slow/fast approach, height, occlusion, second walker, hysteresis, recovery and occupied lane\n");
}
