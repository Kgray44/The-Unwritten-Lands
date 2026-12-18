#pragma once

#include "GazeMotion.h"

namespace FreeGaze
{
// Local presentation hints from the occupied seat. Support is a measured
// world-space unit normal, never a hull rotation applied to aim.
struct FSeatSample
{
    double X=0., Y=0., Z=1., Weight=0., Drop=0., Pull=0.;
    bool Valid() const
    {
        return std::isfinite(X+Y+Z+Weight+Drop+Pull) &&
            std::abs(X*X+Y*Y+Z*Z-1.)<=.002 && Z>=.35 &&
            Weight>=0. && Weight<=1. && Drop>=0. && Drop<=76. && std::abs(Pull)<=1.;
    }
};

// A seated eye can be at 100% first person while still looking sideways.
// Finish that turn at ordinary field of view before starting magnification.
inline double AlignedOptics(FBlend& Lens, const FBlend& Eye, bool Raised, double Dt,
                            double Duration, bool Snap, double PriorEye, double Yaw, double Pitch)
{
    // Zero blend duration is an immediate lens change, even at zero Dt.
    if (Raised && PriorEye>=1. && (Yaw!=0. || Pitch!=0.)) return Lens.Weight();
    return AdvanceOptics(Lens,Eye,Raised,Dt,Duration,Snap);
}

inline double AlignLook(double& Yaw, double& Pitch, const FBlend& Eye, double Dt,
                        double Duration, double Rate, bool Snap)
{
    // After the switch is over, only the free-look return preference
    // controls alignment. The remaining inward blend distance is zero.
    return AlignToEye(Yaw,Pitch,Eye,Dt,Eye.Weight()>=1. ? 1. : Duration,Rate,Snap);
}

inline double HeldPitch(double Current, double Delta)
{
    return std::clamp(Current+Delta,std::min(Current,-84.),std::max(Current,75.));
}

struct FSeatMotion
{
    double Weight=0., Drop=0., X=0., Y=0., Stroke=0.;
    double Transfer=0.;
    void Advance(const FSeatSample& Source, double Dt, bool Cut, double Stabilization=1.)
    {
        const auto S=Source.Valid() ? Source : FSeatSample{};
        if (Cut || !(Dt>=0. && Dt<=.5))
        {
            *this={};
            Weight=S.Weight;
            Drop=S.Weight*S.Drop;
            return;
        }
        if (Weight==0. && S.Weight==0.) return;
        // A settings change cannot roll the world by three degrees in one tick.
        const double Target=std::isfinite(Stabilization) ? std::clamp(1.-Stabilization,0.,1.) : 0.;
        Transfer+=std::clamp(Target-Transfer,-4.*Dt,4.*Dt);
        const double Board=Alpha(11.,Dt), Wave=Alpha(4.,Dt);
        Weight+=(S.Weight-Weight)*Board;
        Drop+=(S.Weight*S.Drop-Drop)*Board;
        X+=(S.Weight*S.X-X)*Wave;
        Y+=(S.Weight*S.Y-Y)*Wave;
        Stroke+=(S.Weight*S.Pull-Stroke)*Alpha(8.,Dt);
        if (S.Weight==0. && Weight<.0001) *this={};
    }
    // World-relative damping preserves immediate horizontal look. With
    // the level horizon setting the vessel contributes no tilt at all.
    struct FTilt { double Pitch=0., Roll=0.; };
    FTilt Tilt(double ForwardX,double ForwardY,double Motion) const
    {
        if (Weight<=0. || !(Motion>0.) || Transfer<=0.) return {};
        const double Amount=std::clamp(Motion,0.,1.)*Transfer;
        const double Fore=-(X*ForwardX+Y*ForwardY);
        const double Side=Y*ForwardX-X*ForwardY;
        return {std::clamp(Fore*6.,-2.,2.)*Amount,std::clamp(Side*8.,-3.,3.)*Amount};
    }
};
}
