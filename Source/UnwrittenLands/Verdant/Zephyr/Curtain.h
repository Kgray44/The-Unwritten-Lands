#pragma once
#include "Wash.h"

// Survey-only foam redistribution. The survey publishes a static stage, no
// discharge. Never forward this display contact to FromFall or USpindrift.
namespace Verdant::Zephyr::Curtain
{
using Wading::Point;
using Wading::Ease;
inline constexpr int Limit=8;
inline int Slot(int i,int count)
{
    const int n=std::min(count,Limit);
    if (i<0 || i>=count) return -1;
    const int k=(2*i+1)*n/(2*count);
    return i==(2*k+1)*count/(2*n) ? k : -1;
}

// Let relatively clear gaps develop as each packet descends. The phase
// belongs to the track and moving packet, never to a screen coordinate.
inline double Film(double headM,double lostM,double phase,int packet)
{
    if (!(headM>.35 && lostM>0.)) return 1.;
    const double depth=Ease(.16,.83,lostM/headM);
    const double clump=Ease(.32,.91,.5+.5*std::sin(43.*phase+1.93*packet));
    return 1.-depth*Ease(.35,10.5,headM)*(.06+.67*clump);
}

struct Contact
{
    Point P{},Axis{};
    double Moment{},Drive{};
};

// Existing wet 97-point path, island cm and cumulative seconds. Require
// a steep descent followed by a real flattening late in the wet path.
template<class Path,class Clock>
Contact Find(const Path& path,const Clock& clock,double headM)
{
    if (!(headM>.35 && std::isfinite(headM))) return {};
    const auto at=[&](int i){return Point{path[i].X,path[i].Y,path[i].Z};};
    const auto top=at(0);
    if (!top.Finite()) return {};
    for (int i=4;i<=92;++i)
    {
        const auto p=at(i),a=p-at(i-4),b=at(i+4)-p;
        const double dt=clock[i]-clock[i-4];
        if (!(p.Finite() && a.Finite() && b.Finite() && dt>.0001 && clock[i+4]>clock[i] &&
              top.Z-p.Z>70.*headM && -a.Z>.57*std::sqrt(a.Length2()) &&
              -b.Z<.40*std::sqrt(b.Length2()) && b.Z<10.)) continue;
        const double run=std::hypot(b.X,b.Y);
        if (!(run>1. && clock[i]>0. && std::isfinite(dt))) continue;
        const double drive=Ease(.35,11.,headM)*Ease(180.,1180.,-a.Z/dt);
        if (drive>.08) return {p,{b.X/run,b.Y/run,0.},clock[i],drive};
    }
    return {};
}

struct Puff
{
    Point Centre{},Across{},Rise{};
    double Alpha{};
};

struct Lane
{
    Contact Toe{};
    Point P{},Velocity{};
    double Age{},Life{},Side{},Previous=-1.;
    unsigned Cycle{};
    bool Active{};

    // The clock wraps exactly once per track cycle. Hidden, stale and
    // blocked samples do not regenerate until the next toe crossing.
    template<class Clearance>
    Puff Step(double age,double dt,Point wind,double gust,Clearance&& clear)
    {
        if (!(Toe.Drive>0. && age>=0. && std::isfinite(age) && dt>0. && dt<=.125 &&
              wind.Finite() && std::isfinite(gust)))
        {
            Active=false;
            return {};
        }
        const bool crossing=age<dt && (Previous<0. || age<Previous);
        Previous=age;
        if (crossing)
        {
            const double wave=std::sin(Toe.Moment*91.+(++Cycle)*2.39996323);
            Side=wave;
            const Point cross{-Toe.Axis.Y,Toe.Axis.X,0.};
            P=Toe.P+Point{0.,0.,6.};
            Velocity=Toe.Axis*(48.+54.*Toe.Drive)+cross*(52.*Side)+
                Point{0.,0.,82.+70.*Toe.Drive+16.*wave};
            Age=0.;
            Life=.40+.21*Toe.Drive+.055*wave;
            dt=age;
            Active=true;
        }
        if (!Active || Age+dt>=Life || std::abs(Age+dt-age)>.002)
        {
            Active=false;
            return {};
        }
        wind.Z=0.;
        const auto drift=wind*(std::min(1.,12./std::max(.01,std::hypot(wind.X,wind.Y)))*
            (31.+12.*std::clamp(gust,0.,1.)));
        // Same closed-form relaxation and gravity as Spindrift's fine
        // spray. Integrate changing wind instead of moving old positions.
        const int steps=std::clamp(int(std::ceil(dt*24.)),1,3);
        const double h=dt/steps;
        const double xy=-std::expm1(-4.7*h),z=-std::expm1(-1.8*h);
        double gap=0.;
        for (int n=0;n<steps;++n)
        {
            Point v=Velocity-drift;
            v.Z=0.;
            const double w=Velocity.Z+165./1.8;
            P=P+drift*h+v*(xy/4.7);
            P.Z+=w*z/1.8-(165./1.8)*h;
            Velocity=Velocity-v*xy;
            Velocity.Z-=w*z;
            gap=clear(P);
            if (!(gap>0. && std::isfinite(gap)))
            {
                Active=false;
                return {};
            }
        }
        Age+=dt;
        const double t=Age/Life;
        const double size=(8.+15.*t)*(.65+.35*Toe.Drive);
        const Point cross{-Toe.Axis.Y,Toe.Axis.X,0.};
        const double fade=Ease(0.,.19,t)*(1.-Ease(.46,1.,t))*Ease(0.,size,gap);
        return {P,cross*size,Point{0.,0.,std::min(.8*size,.9*gap)}+drift*.012,
                (.055+.105*Toe.Drive)*fade};
    }
};
}
