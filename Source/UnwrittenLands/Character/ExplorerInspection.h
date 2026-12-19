#pragma once

#include <algorithm>
#include <cmath>

// Centimetres and horizontal degrees. The existing 24 keyboard bearings
// remain intact. Pointer/stick input supplies the continuous remainder.
namespace ExplorerInspection
{
struct Shot
{
    double Face=0., Shoulders=0., Boots=0., Brim=0.;
    double Height=0., Yaw=0.;
};

struct Orbit
{
    double Drag=0., Stops[4]{};
    Shot Current;
    bool Ready=false;

    struct Range
    {
        double Default, Near, Far;
        double Limit(double Zoom) const
        {
            return std::clamp(Zoom,std::log2(Default/Far),std::log2(Default/Near));
        }
    };
    double WidthRatio=1.6;

    static Range Bounds(int Region,double Aspect,bool Hat)
    {
        // Leave space under a near toe. Widen narrow viewports to keep
        // the crown and brim inside the right edge and off the controls.
        if (Region==0) return {238.,228.,294.};
        if (Region==1) return {119.,82.,167.};
        if (Region==3) return {94.,82.,124.};
        if (Hat) return {std::clamp(104./Aspect,64.,85.),std::clamp(99./Aspect,58.,82.),99.};
        return {std::clamp(69./Aspect,44.,65.),32.,76.};
    }

    void Adjust(int Region,double Degrees,double Zoom,bool Hat=false)
    {
        if (Region<0 || Region>=4 || !std::isfinite(Degrees) || !std::isfinite(Zoom)) return;
        Drag=std::remainder(Drag+std::remainder(Degrees,360.),360.);
        // Do not bank wheel travel at either limit. Reversing the wheel
        // must change the target immediately, including under a brim.
        Stops[Region]=Bounds(Region,WidthRatio,Hat).Limit(Stops[Region]+Zoom);
    }

    void Reset(int Region)
    {
        Drag=0.;
        if (Region>=0 && Region<4) Stops[Region]=0.;
    }

    Shot Update(int Region,int Bearing,double Aspect,bool Hat,double Delta,bool Immediate)
    {
        if (Region<0 || Region>=4 || Bearing<0 || Bearing>=24 ||
            !std::isfinite(Aspect) || Aspect<=0. || !std::isfinite(Delta)) return Current;
        const double Dt=std::clamp(Delta,0.,.10);
        const bool Cut=Immediate || !Ready;
        // Filter parameters, never the collision-corrected camera. A blocked
        // endpoint therefore cannot pull the next view through the wall.
        const double FrameRate=Cut ? 1. : -std::expm1(-Dt/.093);
        const double TurnRate=Cut ? 1. : -std::expm1(-Dt/.036);
        const auto Blend=[FrameRate](double& Value,double Goal)
        {
            Value+=(Goal-Value)*FrameRate;
            if (std::abs(Value-Goal)<.00001) Value=Goal;
        };
        Blend(Current.Face,Region==2 ? 1. : 0.);
        Blend(Current.Shoulders,Region==1 ? 1. : 0.);
        Blend(Current.Boots,Region==3 ? 1. : 0.);
        Blend(Current.Brim,Region==2 && Hat ? 1. : 0.);
        WidthRatio=Aspect;
        const auto Size=Bounds(Region,Aspect,Hat);
        Stops[Region]=Size.Limit(Stops[Region]);
        Blend(Current.Height,std::clamp(Size.Default*std::exp2(-Stops[Region]),Size.Near,Size.Far));
        const double Arc=std::remainder(15.*Bearing+Drag-Current.Yaw,360.);
        Current.Yaw=std::remainder(Current.Yaw+Arc*TurnRate,360.);
        Ready=true;
        return Current;
    }
};
}
