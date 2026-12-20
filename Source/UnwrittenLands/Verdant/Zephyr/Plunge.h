#pragma once
#include "Wash.h"
#include "../../CoastStep.h"

// One shot generator per existing Spindrift component. Only the waterfall
// owner may supply a resolved, wet, inland impact. No waterfall search,
// water integration, object lookup, extra draw pass or persistent particles.
namespace Verdant::Zephyr::Plunge
{
using Wading::Point;
using Wading::Ease;
struct Feed
{
    Point LipCm,ImpactCm,IncomingCmS;
    double RateM3s{},Humidity{};
    Wading::Water Pool;
    bool Inland{};
};

struct Launch
{
    Point Start,Velocity;
    float Age,Life,Size,Opacity,Carry,Shear;
    bool Mist;
};

struct Budget
{
    unsigned Max{};
    double Interval{},Strength{},Fade{};
};

inline Budget Allow(const Feed& f,Point eye,double density,int spare)
{
    if (!f.Inland || !f.Pool.Usable() || !eye.Finite() || !f.LipCm.Finite() ||
        !f.ImpactCm.Finite() || !f.IncomingCmS.Finite() || !std::isfinite(f.RateM3s) ||
        !(f.RateM3s>0. && f.Humidity>=0. && f.Humidity<=1. && density>0.) ||
        std::abs(f.Pool.Height-f.ImpactCm.Z)>2. || spare<=64) return {};
    const double height=f.LipCm.Z-f.Pool.Height;
    const double closing=(f.Pool.Flow-f.IncomingCmS).Dot(f.Pool.Normal);
    if (!(height>35. && closing>85. && f.IncomingCmS.Z<0.)) return {};
    const double distance2=(eye-f.ImpactCm).Length2();
    if (distance2>=3600.*3600.) return {};
    // Energy and ranges are bounded presentation controls. They are not
    // a second prediction of discharge or impact velocity.
    const double head=Ease(35.,580.,height),rate=Ease(.01,1.4,f.RateM3s);
    const double strength=std::min(1.,density)*std::sqrt(rate*Ease(85.,780.,closing))*(.36+.64*head);
    const double fade=1.-Ease(2400.*2400.,3600.*3600.,distance2);
    if (strength*fade<.035) return {};
    const unsigned band=distance2<1200.*1200. ? 4u : distance2<2400.*2400. ? 2u : 1u;
    const unsigned n=1u+unsigned(strength>.24)+unsigned(strength>.5)+unsigned(strength>.8);
    return {std::min({unsigned(spare-64),band,n}),(.125+.26*(1.-strength))*(band==1 ? 2. : 1.),
            strength,fade};
}

// Spindrift integrates vertical mist velocity with 165 cm/s^2 and drag
// 1.8/s. Match that same path at the impact datum. No ongoing water query.
// Bisect only when the planned lifetime would submerge the wisp centre.
inline double MistTime(double speed,double height,double duration)
{
    const auto z=[&](double t)
    {
        constexpr double terminal=165./1.8;
        return height+(speed+terminal)*(-std::expm1(-1.8*t)/1.8)-terminal*t;
    };
    if (z(duration)>=0.) return duration;
    double lo=0.,hi=1.; // max proposed duration is 0.94 s
    for (int i=0;i<10;++i)
    {
        const double mid=(lo+hi)*.5;
        if (z(mid)>=0.) lo=mid;
        else hi=mid;
    }
    return lo;
}

struct Source
{
    double Next{},Last=-1.;
    std::uint32_t Sequence=0x4914aef1u;
    double Draw()
    {
        Sequence=1664525u*Sequence+1013904223u;
        return (Sequence>>8)*(1./16777216.);
    }
    // Retire the old selection before publishing its successor. Spindrift
    // holds drops at Age <= 0 until release. Leave detached spray in flight
    // and keep the common gate across reach, water and visibility changes.
    template<class Batch>
    void Retire(Batch& drops,bool worldChanged)
    {
        drops.RemoveAll([worldChanged](const auto& d)
        {
            return d.FallStrike && (worldChanged || d.Age<=0.f);
        });
        if (worldChanged) *this=Source{};
    }
    // At most one nearby lip per opportunity. The caller lends an existing
    // wet sample and the free *quad* count after higher-priority contacts.
    template<class Submit>
    unsigned Emit(double time,const Feed& f,Point eye,double density,int spare,Submit&& submit)
    {
        if (!(time>=0. && std::isfinite(time))) return 0;
        // A late packet or corrected server time cannot start a new world.
        if (time<=Last || time<Next) return 0;
        const auto b=Allow(f,eye,density,spare);
        if (!b.Max) return 0;
        Last=time;
        Next=time+b.Interval*(1.+.34*Draw());
        Point axis{f.IncomingCmS.X,f.IncomingCmS.Y,0.};
        if (axis.Length2()<1.) axis={f.ImpactCm.X-f.LipCm.X,f.ImpactCm.Y-f.LipCm.Y,0.};
        if (axis.Length2()<1.) axis={f.Pool.Flow.X,f.Pool.Flow.Y,0.};
        if (axis.Length2()<1.)
        {
            // A vertical drop into still water has no preferred side.
            const double a=6.283185307179586*Draw();
            axis={std::cos(a),std::sin(a),0.};
        }
        else axis=axis*(1./std::sqrt(axis.Length2()));
        const Point lateral{-axis.Y,axis.X,0.};
        const auto normal=f.Pool.Normal;
        const double strength=b.Strength;
        const double extent=(6.+22.*strength);
        const double bias=2.*Draw()-1.;
        for (unsigned i=0;i<b.Max;++i)
        {
            const bool mist=i==0 && strength>.36;
            const double side=2.*Draw()-1.;
            const Point rim=axis*(.13+.57*Draw())+lateral*(.8*side+.2*bias);
            const Point tangent=rim-normal*normal.Dot(rim);
            Point start=f.ImpactCm+normal*3.+tangent*(extent*Draw());
            start.Z=std::max(f.Pool.Height+.5,start.Z);
            const double lift=(mist ? 53.+56.*Draw() : 95.+186.*Draw())*(.47+.53*strength);
            const double push=(mist ? 56. : 140.)*(.28+.72*strength);
            const Point v=normal*lift+tangent*push+f.Pool.Flow*.34;
            const double h=start.Z-f.Pool.Height;
            const double life=mist ? MistTime(v.Z,h,.42+.28*Draw()+.24*f.Humidity) :
                Coast::Reentry(std::max(0.,v.Z),h);
            const double alpha=b.Fade*strength*(mist ? .051+.035*f.Humidity : .54+.27*Draw());
            submit(Launch{start,v,-float(.03*Draw()),float(life),
                   float(mist ? 4.+4.*Draw() : .55+1.08*Draw()),float(alpha),
                   float(mist ? .75 : .16),float(.19*side),mist});
        }
        return b.Max;
    }
};
}
