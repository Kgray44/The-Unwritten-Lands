#pragma once
#include "WildAwareness.h"
#include "WildTravel.h"

namespace Wilds::Dart
{
// Survey-frame centimetres. Only the host chooses legs. Every observer
// samples those same endpoints on the server clock, including offscreen.
// Mirrors the pose's distinct center and endpoint limits (10.8 and
// 9.8 cm), with extra clearance for interpolation between probes.
inline constexpr double BodyM=.115,TipM=.101;
struct Foot { double X,Y,Z,Speed,Still; };
struct Point { double X,Y; };
inline double Square(double x) {return x*x;}
inline double Range(Point a,Point b) {return std::hypot(a.X-b.X,a.Y-b.Y);}
inline Point At(Point a,Point b,double t) {return {Coast::Mix(a.X,b.X,t),Coast::Mix(a.Y,b.Y,t)};}

template<class Leg>
Drift Sample(const Leg& move,double now,Drift ordinary)
{
    if (!move.Mode || (move.Mode==2 && now>=move.Start+move.Duration)) return ordinary;
    const double t=std::clamp((now-move.Start)/move.Duration,0.,1.);
    const auto p=At({move.X,move.Y},{move.ToX,move.ToY},t*t*(3.-2.*t));
    if (move.Mode==3) return {p.X,p.Y,0.};
    const double length=std::hypot(move.ToX-move.X,move.ToY-move.Y);
    const double thrust=(move.ToX-move.X)/std::max(.01,length)*Ramp(0.,.14,t)*(1.-Ramp(.78,1.,t));
    const double tail=move.Mode==2 ? ordinary.Travel*Ramp(.78,1.,t) : 0.;
    return {p.X,p.Y,Coast::Mix(move.Turn,thrust,Ramp(0.,.14,t))+tail};
}

// No segment through a second wader. Inside the protected distance even
// its first tangent must be neutral or opening. Allow escape from contact.
template<class Feet>
bool Clear(Point a,Point b,const Feet& feet,double clearance)
{
    const double dx=b.X-a.X,dy=b.Y-a.Y;
    for (const auto& p:feet)
    {
        if (std::abs(p.Z)>=275.) continue;
        const double along=(p.X-a.X)*dx+(p.Y-a.Y)*dy;
        if (along<=0.) continue;
        const auto q=At(a,b,std::min(1.,along/std::max(.000001,dx*dx+dy*dy)));
        if (Square(p.X-q.X)+Square(p.Y-q.Y)<Square(clearance)) return false;
    }
    return true;
}

template<class Wet>
bool Corridor(Point a,Point b,const Wet& wet)
{
    // Check the connected water along the whole body path, including
    // turning space at both ends. The live pose still checks nose and tail.
    const int n=std::max(1,int(std::ceil(Range(a,b)/18.)));
    const double length=std::max(.01,Range(a,b));
    const double dx=(b.X-a.X)/length,dy=(b.Y-a.Y)/length;
    if (!wet(a.X-dx*16.,a.Y-dy*16.,TipM) || !wet(b.X+dx*16.,b.Y+dy*16.,TipM)) return false;
    for (int i=0;i<=n;++i)
    {
        const auto q=At(a,b,double(i)/n);
        for (double s:{0.,-17.,17.}) if (!wet(q.X-s*dy,q.Y+s*dx,s==0.?BodyM:TipM)) return false;
    }
    return true;
}

struct Change {bool Alarm=false,Updated=false;};

// Mode 0 follows Swim, 1 escapes then holds, 2 rejoins the future swim
// continuously, 3 is a checked stop with a short retry if surrounded.
template<class Leg,class Feet,class Wet,class SwimAt>
Change Guide(Leg& move,double now,Drift current,double up,double down,
             const Feet& feet,bool wary,double variation,const Wet& wet,const SwimAt& normal)
{
    const Point here{current.Along,current.Across},end{move.ToX,move.ToY};
    double nearest=1.e9;
    for (const auto& p:feet)
    {
        const double d=Range(here,{p.X,p.Y});
        if (Notice(Trout,{.0001*d*d,.01*p.Z,p.Speed,p.Still},wary)==Cue::Water)
            nearest=std::min(nearest,d);
    }
    const bool alarm=nearest<1.e9;
    const auto set=[&](int mode,Point to,double duration)
    {
        move.Mode=mode;
        move.X=here.X; move.Y=here.Y; move.ToX=to.X; move.ToY=to.Y;
        move.Turn=current.Travel; move.Start=now; move.Duration=duration;
        return Change{alarm,true};
    };
    const bool running=move.Mode && now<move.Start+move.Duration;
    if (running && move.Mode==1 && Clear(here,end,feet,400.)) return {alarm,false};
    if (running && move.Mode==2 && !alarm && Clear(here,end,feet,170.)) return {};
    if (running && move.Mode==3) return {alarm,false};
    if (!alarm)
    {
        if (!move.Mode) return {};
        if (move.Mode==2 && !running) {move.Mode=0;return {false,true};}
        if (running) return set(3,here,.23);
        if (now<move.Start+move.Duration+1.2) return {};
        // Pick the same future point on the ordinary path on both peers.
        // A visitor may still occupy the old route after the alarm fades.
        double duration=1.3;
        for (int i=0;i<3;++i)
        {
            const auto next=normal(now+duration);
            const Point goal{next.Along,next.Across};
            const double required=Range(here,goal)/114.;
            if (required>duration) {duration=required+.6; continue;}
            if (Clear(here,goal,feet,175.) && Corridor(here,goal,wet))
                return set(2,goal,duration);
            break;
        }
        return set(3,here,.4);
    }
    // Reconsider pressure on every sense tick, even while the school
    // remains alarmed. Never infer an escape direction from pool depth.
    const double run=285.+54.*variation;
    Point best=here;
    double score=0.;
    const auto tryGoal=[&](Point goal)
    {
        const double length=Range(here,goal);
        if (length<4. || !Clear(here,goal,feet,400.)) return;
        double gap=1.e9;
        for (const auto& p:feet)
            if (std::abs(p.Z)<275.) gap=std::min(gap,Range(goal,{p.X,p.Y}));
        const double merit=gap+.15*length;
        if (merit>score && Corridor(here,goal,wet)) {score=merit;best=goal;}
    };
    for (double sign:{-1.,1.})
    {
        const double edge=sign>0.?down:-up;
        if (sign*(edge-here.X)<=0.) continue;
        const double distance=std::min(run,std::abs(edge-here.X));
        tryGoal({here.X+sign*distance,here.Y});
        if (Range(here,best)<36. && distance>20.) tryGoal({here.X+sign*distance*.42,here.Y});
        if (Range(here,best)<15. && distance>65.) tryGoal({here.X+sign*25.,here.Y});
    }
    if (Range(here,best)<45.)
    {
        // A wader can pin a fish against a surveyed end. Fan toward
        // the wet side only when the entire transverse route is clear.
        for (double side:{-1.,1.})
        {
            tryGoal({here.X,side*93.});
            if (Range(here,best)<45.) tryGoal({here.X,side*38.});
            if (Range(here,best)<18.) tryGoal({here.X,side*16.});
        }
    }
    if (score<=0.) return set(3,here,.32);
    return set(1,best,std::max(.19,Range(here,best)/310.));
}
}
