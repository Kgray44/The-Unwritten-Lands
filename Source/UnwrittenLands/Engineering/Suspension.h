#pragma once
#include "Strand.h"

namespace Ingenuity::Flex
{
// Air in rig-local cm/s. Quadratic drag on the projected area, capped
// for extreme samples. CdA/m is in m²/kg. The rider never drives a shaft.
inline Point Drag(Point Relative,double AreaPerKg)
{
    const double Speed=Relative.Size();
    if (!(Speed>0. && Speed<1.e6 && AreaPerKg>0.)) return {};
    return Relative*std::min(.006125*AreaPerKg*Speed,480./Speed);
}
inline Point LineAcceleration(Point Wind,Point Axis,double AreaPerKg)
{
    const auto L=Axis.Size();
    if (L>1.e-8) Wind=Wind-Axis*(Axis.Dot(Wind)/(L*L));
    return Point{0.,0.,-980.665}+Drag(Wind,AreaPerKg);
}

// A spherical pendulum with a moving suspension length. World axes are
// unimportant here. Work in the rig frame. The host supplies lift height.
// The cone is a mechanical stop inside the cleared equipment envelope.
struct Hanger
{
    Point Axis{0.,0.,-1.},Velocity{};
    double Radius=0.,RestTime=0.;
    bool Sleeping=false;
    Point LastWind{};
    void Nudge(Point CmS)
    {
        Velocity=Velocity+CmS-Axis*CmS.Dot(Axis);
        Sleeping=false; RestTime=0.;
    }
    void Advance(double Seconds,double Cm,Point Wind,double AreaPerKg,double MaxTravel,double DragRate)
    {
        if (!(Seconds>=0. && Seconds<=3600. && Cm>=1. && Cm<600. && MaxTravel>0. &&
            AreaPerKg>0. && DragRate>=0. && Wind.Dot(Wind)<1.e8)) return;
        if (Sleeping && Cm==Radius && Wind==LastWind) return;
        if (Wind!=LastWind || Cm!=Radius) {Sleeping=false; RestTime=0.;}
        LastWind=Wind;
        const double Time=std::min(Seconds,.2);
        const int Count=std::max(1,int(std::ceil(Time*120.-1.e-6)));
        const double Dt=Time/Count,Decay=std::exp(-DragRate*Dt);
        const double Prior=Radius>0. ? Radius : Cm;
        for (int I=1;I<=Count;++I)
        {
            const double L=I==Count ? Cm : Prior+(Cm-Prior)*I/Count;
            if (Radius>0.) Velocity=Velocity*std::clamp(Radius/L,.8,1.25);
            Radius=L;
            const auto F=Point{0.,0.,-980.665}+Drag(Wind-Velocity,AreaPerKg);
            const auto Tangent=F-Axis*F.Dot(Axis);
            Velocity=Velocity*Decay+Tangent*Dt;
            auto Next=Axis+Velocity*(Dt/L);
            Axis=Next*(1./Next.Size());
            // Absorb only outward motion at the guard. Tangential sway
            // along the edge remains possible.
            const double S=std::hypot(Axis.X,Axis.Y);
            const double Limit=std::min(.36,MaxTravel/L);
            if (S>Limit || Axis.Z>=0.)
            {
                const Point Side=S>0. ? Point{Axis.X/S,Axis.Y/S,0.} : Point{1.,0.,0.};
                Axis=Side*Limit+Point{0.,0.,-std::sqrt(1.-Limit*Limit)};
                const Point Out=Side*(-Axis.Z)+Point{0.,0.,Limit};
                Velocity=Velocity-Out*std::max(0.,Velocity.Dot(Out));
            }
            Velocity=Velocity-Axis*Velocity.Dot(Axis);
            RestTime=Velocity.Dot(Velocity)<.01 && Cm==Prior ? RestTime+Dt : 0.;
            if (RestTime>.45)
            {
                Velocity={}; Sleeping=true;
                if (Wind==Point{}) Axis={0.,0.,-1.};
                break;
            }
        }
    }
    Point Offset() const {return (Axis+Point{0.,0.,1.})*Radius;}
};

// A reversible test blower in the private Entry map. It affects air drag
// only. A field installation samples the island and never uses this input.
struct Blower
{
    int Setting=0;
    double Speed=0.;
    void Cycle() {Setting=Setting==0 ? 1 : Setting>0 ? -1 : 0;}
    bool Changing() const {return Speed!=Setting*650.;}
    Point Advance(double Dt)
    {
        const double Target=Setting*650.;
        if (Changing() && Dt>0.)
        {
            Speed=Target+(Speed-Target)*std::exp(-6.*Dt);
            if (std::abs(Speed-Target)<.1) Speed=Target;
        }
        return {-.28*std::abs(Speed),Speed,0.};
    }
};
}
