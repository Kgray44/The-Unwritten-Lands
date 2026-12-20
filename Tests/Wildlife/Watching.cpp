// Player walking, stopping and resuming against the production SI model.
// No rendering or UE collision. Sight lines are supplied by this fixture.
#include "../../Source/UnwrittenLands/Wildlife/WildAwareness.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace Wilds;
    static_assert(SightHeightCm(false,68.,35.)==148.); // request not yet applied
    static_assert(SightHeightCm(true,68.,35.)==103.);  // also while uncrouch is blocked
    static_assert(SightHeightCm(true,30.,35.)==30.);
    static_assert(SightHeightCm(true,92.,64.)==StandingSightCm);
    static_assert(SightHeightCm(false,92.,64.)==StandingSightCm);
    assert(SightHeightCm(true,68.,std::numeric_limits<double>::quiet_NaN())==68.);
    const Encounter slow{16.,-.17,.19,0.};
    assert(Notice(Rabbit,slow,false)==Cue::Sight);
    // A low stationary wall at the half-way point is 70 cm high.
    const auto visible=[&](bool low)
    {
        return Perceived(Notice(Rabbit,slow,false),.5*(17.+SightHeightCm(low,68.,35.))<70.);
    };
    assert(visible(false) && !visible(true));
    assert(Perceived(Notice(Rabbit,{.25,-.17,1.,0.},false),true)); // close footfall
    assert(Perceived(Notice(Trout,{.25,.1,0.,5.},false),true));   // wading
    assert(RefugeBlocked(1.6,.1,.1,.1));                        // neither posture frees a lane
    assert(StillAtAnchor(.03,.015*.015));
    assert(!StillAtAnchor(.12,0.) && !StillAtAnchor(.0,.08*.08));
    assert(!StillAtAnchor(.01,-1.) && !StillAtAnchor(0.,std::numeric_limits<double>::quiet_NaN()));
    assert(WatchingDistance(Count,9.,true)==0.);
    int samples=0;
    for (auto type:{Gull,Thrush,Copper,Lantern,Trout,Rabbit})
    {
        const auto r=AlertDistance(type,0.,false);
        auto signal=[type,r](double relative,double speed,double still,bool wary)
        {
            const double range=r*relative;
            return Notice(type,{range*range,type==Gull?-13.1:-.2,speed,still},wary);
        };
        // A pause at a respectful viewing distance lets the animal return.
        // The animal should not fire another alarm simply because it settled.
        Alarm alarm;
        int transitions=0;
        double last=WatchingDistance(type,0.,true);
        for (int frame=0;frame<=160;++frame)
        {
            const double t=frame*.125;
            const bool nearby=signal(.84,frame?0.:4.3,t,alarm.Target>0.)!=Cue::None;
            transitions+=int(nearby!=(alarm.Target>0.));
            alarm.Set(t,nearby,type);
            if (t<=1.7) assert(nearby);
            if (t>=11.) assert(alarm.At(t,type)==(type==Gull?1.:0.));
            // Close contact is protected. Reversing a pause or a second walker
            // approaching immediately restores a full response at this range.
            assert(signal(.30,0.,t,false)!=Cue::None);
            assert(signal(.84,.8,t,false)!=Cue::None);
            assert(WatchingDistance(type,t,true)<=last+1.e-12);
            last=WatchingDistance(type,t,true);
            assert(last>WatchingDistance(type,t,false));
            ++samples;
        }
        assert(transitions==(type==Gull?1:2));
        // A moving companion matters whichever controller is considered first.
        auto quiet=signal(.84,0.,20.,false);
        auto walking=signal(.84,3.,0.,false);
        assert((quiet==Cue::None)==(type!=Gull));
        for (bool reverse:{false,true})
        {
            const auto first=reverse?walking:quiet;
            const auto second=reverse?quiet:walking;
            auto renewed=alarm;
            renewed.Set(20.1,Perceived(first,false)||Perceived(second,false),type);
            assert(renewed.At(21.1,type)==1.);
        }
        // A teleport resets the anchor. Speed alone could miss this.
        assert(signal(.84,0.,0.,false)!=Cue::None);
        if (type!=Gull && type!=Trout)
            assert(signal(.30,0.,20.,false)==Cue::Sight);
    }
    // Simulate W down the clearing, then stay 5 m from the rabbit.
    // The same stationary feet remain at least 5 m from its entire lane.
    Alarm path;
    int edges=0;
    double release=-1.;
    for (int i=0;i<=160;++i)
    {
        double t=i*.125;
        double speed=t<3. || t>=15.?4.3:0.;
        const double x=std::max(0.,3.-t)*4.3+3.75-std::max(0.,t-15.)*4.3;
        const double y=3.3;
        const double step=RabbitResponse(path.At(t,Rabbit),false).Travel*3.;
        const double still=speed>0.?0.:t-3.;
        auto at=[&](double a,double b)
        {
            return Notice(Rabbit,{a*a+b*b,-.17,speed,still},path.Target>0.)!=Cue::None;
        };
        const bool exposed=at(x,y)||at(x+.418*step,y+.908*step);
        if (exposed!=(path.Target>0.))
        {
            ++edges;
            if (!exposed && t<15.) release=t;
        }
        path.Set(t,exposed,Rabbit);
        if (t>=13.5 && t<15.) assert(path.At(t,Rabbit)==0.);
        if (t==15.) assert(exposed && edges==3);
        if (t==16.) assert(path.At(t,Rabbit)==1.);
    }
    assert(release>7. && release<9.);
    std::printf("PASS %d observer samples, six live definitions, offscreen companion, stationary clearance, first quiet release %.3f s after stop, renewed approach\n",samples,release-3.);
}
