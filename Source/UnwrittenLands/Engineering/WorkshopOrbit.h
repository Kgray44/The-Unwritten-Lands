#pragma once
#include "Forge.h"

namespace Ingenuity::Forge
{
// Camera coordinates are in the same centimetre frame as the live cabinet.
// The pivot stays on the tooling plane. Dolly towards the item under the
// pointer while keeping its image position stable until a travel limit.
struct WorkshopOrbit
{
    static constexpr double Front=590., Lift=23.;
    static double Range() { return std::hypot(Front,Lift); }
    Vec Pivot{0.,0.,140.};
    double Distance=Range(),Azimuth=0.,Elevation=std::atan2(Lift,Front);

    Vec Eye() const
    {
        const double Flat=Distance*std::cos(Elevation);
        return Pivot+Vec{-Flat*std::cos(Azimuth),Flat*std::sin(Azimuth),Distance*std::sin(Elevation)};
    }
    void Turn(double Across,double Up)
    {
        Azimuth=std::clamp(Azimuth+Across,-.98,.98);
        Elevation=std::clamp(Elevation+Up,-.42,.70);
        Constrain();
    }
    void Slide(double RightCm,double UpCm)
    {
        Pivot.Y+=RightCm;
        Pivot.Z+=UpCm;
        Constrain();
    }
    void Zoom(double Steps,Vec Anchor)
    {
        const double Before=Distance;
        Distance=std::clamp(Before*std::exp2(-Steps*.22),170.,Range());
        Constrain();
        if (Distance<Before)
        {
            const auto Delta=Anchor-Pivot;
            Pivot=Pivot+Delta*(1.-Distance/Before);
        }
        else if (Distance>Before)
        {
            const Vec Centre{0.,0.,140.};
            Pivot=Pivot+(Centre-Pivot)*((Distance-Before)/(Range()-Before));
        }
        Constrain();
    }
private:
    void Constrain()
    {
        Pivot.X=0.;
        Pivot.Y=std::clamp(Pivot.Y,-245.,245.);
        Pivot.Z=std::clamp(Pivot.Z,3.,277.);
        // Stay in front of the deepest crank and safely above the shoes.
        Distance=std::max(Distance,156./(std::cos(Azimuth)*std::cos(Elevation)));
        Elevation=std::max(Elevation,std::asin(std::clamp((38.-Pivot.Z)/Distance,-1.,1.)));
        // Raising the eye above a low pivot can reduce its horizontal
        // clearance. Recheck the front after the floor constraint. This
        // only extends the radius when the resulting elevation is positive,
        // so it cannot lower the eye below the cleared floor.
        Distance=std::max(Distance,156./(std::cos(Azimuth)*std::cos(Elevation)));
    }
};
}
