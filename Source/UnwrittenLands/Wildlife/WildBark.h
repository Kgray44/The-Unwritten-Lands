#pragma once
#include "WildTravel.h"

namespace Wilds::Bark
{
// Centimetres on the authored SM_FirNanite lower bole. Same rings and
// triangle diagonal as Tools/Fir.py and GroveArt.py. No asset edits.
constexpr double Circle=6.283185307179586;
struct Point
{
    double X,Y,Z;
    Point operator+(Point p) const {return {X+p.X,Y+p.Y,Z+p.Z};}
    Point operator-(Point p) const {return {X-p.X,Y-p.Y,Z-p.Z};}
    Point operator*(double s) const {return {X*s,Y*s,Z*s};}
};
inline Point Ring(double a,double z,double radius)
{
    const double grain=std::sin(11.*a+.012*z+std::sin(4.*a))+.6*std::cos(7.*a-.019*z);
    const double r=radius*(1.+.061*grain+.055*std::cos(5.*a));
    return {3.+1.7*std::sin(.013*z)+r*std::cos(a),-2.+2.*std::sin(.018*z)+r*std::sin(a),z};
}
inline Point Surface(double angle,double z,bool shared=false)
{
    // Wildwood uses Arbor's existing-proxy shaft for upright spruce,
    // maple and birch. Follow the common lower bole in cm instead of
    // inheriting the stock fir's root flare and asymmetric bark rings.
    if (shared) return {4.+16.*std::cos(angle),-2.+16.*std::sin(angle),z};
    // All samples stay well below the first flexible part of the tree.
    constexpr double heights[]={16.,42.,83.,141.,203.};
    constexpr double radius[]={20.,17.,16.,15.7,15.};
    z=std::clamp(z,16.,203.);
    int i=0;
    while (i<3 && z>heights[i+1]) ++i;
    const double k=angle*(32./Circle),left=std::floor(k);
    const double u=k-left,v=(z-heights[i])/(heights[i+1]-heights[i]);
    const double a=left*(Circle/32.),b=(left+1.)*(Circle/32.);
    const auto B=Ring(b,heights[i],radius[i]),C=Ring(a,heights[i+1],radius[i+1]);
    if (u+v<=1.) return Ring(a,heights[i],radius[i])*(1.-u-v)+B*u+C*v;
    return Ring(b,heights[i+1],radius[i+1])*(u+v-1.)+B*(1.-v)+C*(1.-u);
}

struct Hold {double Angle,Height;};
// Ground flares end at 34. The crown begins above 150. Exclude
// short projecting limbs from Fir._foot in this height interval.
constexpr Hold stubs[]={{.18,66.4},{2.11,79.6},{4.51,97.9},{.91,113.4},
                         {3.24,130.5},{5.81,144.1}};
inline bool Clear(Hold p)
{
    if (p.Height<56. || p.Height>128.) return false;
    for (const auto stub:stubs)
        if (std::abs(p.Height-stub.Height)<16. &&
            std::abs(std::remainder(p.Angle-stub.Angle,Circle))<.61) return false;
    return true;
}
inline Hold Between(Hold a,Hold b,double t)
{
    return {a.Angle+t*std::remainder(b.Angle-a.Angle,Circle),Coast::Mix(a.Height,b.Height,t)};
}
inline bool ClearPath(Hold a,Hold b)
{
    if (!Clear(a) || !Clear(b)) return false;
    // Clip the unwrapped route to each branch's height band. Even a
    // grazing intersection between two time samples remains blocked.
    if (a.Height>b.Height) std::swap(a,b);
    const double dz=std::max(.000001,b.Height-a.Height);
    const double da=std::remainder(b.Angle-a.Angle,Circle);
    for (const auto stub:stubs)
    {
        const double low=std::max(0.,(stub.Height-16.-a.Height)/dz);
        const double high=std::min(1.,(stub.Height+16.-a.Height)/dz);
        if (low>high) continue;
        const double mid=a.Angle+.5*(low+high)*da;
        if (std::abs(std::remainder(mid-stub.Angle,Circle))<.61+.5*(high-low)*std::abs(da))
            return false;
    }
    return true;
}
inline double Length(Hold a,Hold b)
{
    return std::hypot(b.Height-a.Height,17.*std::remainder(b.Angle-a.Angle,Circle));
}

// A trunk can hide a running player halfway through a scramble. Finish
// that climb, listen at the upper grip, then test a nearby foothold.
// Use the last sensed alarm, never the location of a hidden player.
inline double WatchUntil(uint32_t key,double lost)
{
    // The alarm epoch already travels with the host's movement. A
    // second approach gets a fresh interval even on the same trunk.
    return lost+5.+1.6*PathUnit(key,int64_t(lost),557u);
}

inline double Listen(uint32_t key,double lost,double now,double alarm)
{
    if (lost<0.) return alarm;
    const double end=WatchUntil(key,lost);
    return std::max(alarm,Ramp(0.,.42,now-lost)*(1.-Ramp(end-.8,end,now)));
}

inline bool Cautious(uint32_t key,double lost,double now,bool threat)
{
    if (threat || lost<0.) return false;
    const double end=WatchUntil(key,lost);
    return now>=end && now<=end+1.;
}

struct Move {Hold To; double Distance;};
inline Move Choose(uint32_t key,uint32_t attempt,Hold here,Hold last,bool threat,
                   bool shelter,double away,bool dense=false,bool cautious=false)
{
    Move result{here,0.};
    double best=-1.e6;
    const auto seed=Scramble(key^Scramble(attempt));
    for (uint32_t i=0;i<24;++i)
    {
        const double u=PathUnit(seed,i,267u);
        const double v=PathUnit(seed,i,127u);
        // Search the adjacent bark after a scare. Try both sides in
        // the existing budget, even in a narrow gap between two stubs.
        const bool checkGrip=cautious && !threat;
        const double turn=checkGrip ? (i%2 ? -1. : 1.)*(.18+1.26*u) :
            std::remainder(i*2.39996323+u-.5,Circle);
        const double z=checkGrip ? here.Height-12.+24.*v : 56.+72.*v;
        const Hold next{std::remainder((threat?away:here.Angle)+turn,Circle),z};
        const double distance=Length(here,next);
        if (distance<11. || Length(last,next)<8. || !ClearPath(here,next)) continue;
        const double cover=std::cos(next.Angle-away)-std::cos(here.Angle-away);
        const double rise=next.Height-here.Height;
        // An approaching player sends the squirrel higher or around
        // the trunk. It can stay hidden when already safely out of reach.
        if (threat && (rise< -4. || (rise<8. && cover<.25) || cover<-.35)) continue;
        if (shelter && !threat && rise<5.) continue;
        if (cautious && !threat && (rise< -12. || distance>28.)) continue;
        const double merit=threat?27.*cover+.95*rise+8.*u:
            shelter?rise+10.*u:38.*u-.48*std::abs(distance-27.);
        if (merit>best) {best=merit;result={next,distance};}
    }
    // At the top of a safe climb, an exposed squirrel can sidestep
    // around the shaft. Keep the same grip and branch clearance rules.
    if (dense && threat && result.Distance==0. && std::cos(here.Angle-away)<-.45)
    {
        const double bend=.12*Unit(seed);
        for (double arc:{1.84+bend,-1.84-bend,1.23-bend,-1.23+bend,.74,-.74,.66,-.66})
        for (double dz:{0.,8.,-4.})
        {
            const Hold next{std::remainder(here.Angle+arc,Circle),here.Height+dz};
            const double gain=std::cos(next.Angle-away)-std::cos(here.Angle-away);
            if (gain<.20 || Length(last,next)<8. || !ClearPath(here,next)) continue;
            const double merit=27.*gain+.95*dz;
            if (merit>best) {best=merit;result={next,Length(here,next)};}
        }
    }
    return result;
}

inline double Steps(double length) {return std::max(1.,std::ceil(length/8.));}
inline double FootTime(double step,double cycles,bool offset)
{
    const double half=offset?.5:0.;
    const double whole=std::floor(step+half);
    const double phase=step+half-whole;
    return std::clamp((whole-half+Ramp(.22,.78,phase))/cycles,0.,1.);
}
// Unroll short chords of the real bark through the instance scale. Do
// this once on the host when changing grip, never per vertex or frame.
struct Metric {double Travel,Heading;};
inline Metric Measure(Hold a,Hold b,double sx,double sy,double sz,bool shared=false)
{
    auto prior=Surface(a.Angle,a.Height,shared);
    double around=0.,travel=0.;
    for (int i=1;i<=8;++i)
    {
        const auto p=Between(a,b,i*.125);
        const auto here=Surface(p.Angle,p.Height,shared);
        const auto d=here-prior;
        const double x=sx*d.X,y=sy*d.Y;
        travel+=std::hypot(x,y,sz*d.Z);
        const double tx=-sx*std::sin(p.Angle),ty=sy*std::cos(p.Angle);
        around+=(x*tx+y*ty)/std::hypot(tx,ty);
        prior=here;
    }
    return {travel,std::atan2(around,(b.Height-a.Height)*sz)};
}
struct Course
{
    Hold At;
    double Facing,Effort,Step,Turn;
};
// Turn while gripping the bark, then drive a series of climbing bounds.
// A threat can interrupt any point of the previous course.
inline Course Sample(Hold a,Hold b,double startFacing,double elapsed,double duration,Metric metric)
{
    const double heading=metric.Heading;
    const double t=std::clamp(elapsed/std::max(.01,duration),0.,1.);
    const double turn=Ramp(0.,.26,t);
    const double move=Ramp(.26,1.,t);
    const double length=metric.Travel;
    const double face=startFacing+turn*std::remainder(heading-startFacing,Circle);
    return {Between(a,b,move),length<.01?startFacing:face,
        length<.01?0.:Ramp(.11,.26,t)*(1.-Ramp(.82,1.,t)),
        move*Steps(length),turn};
}
}
