#pragma once
#include "FlightState.h"
namespace Kestrel {
// The visual carrier follows flight yaw/bank and a restrained fraction of
// the rate-limited aerodynamic pitch. Flaps articulate independently.
// Both the wing and pilot share this frame; the native collision capsule
// remains upright. The wing root is transformed about the same body pivot.
struct PilotCarrier
{
    bool Valid=false;
    Attitude Visual{};
    Frame Axes{};
    Vec Root{};
};
inline PilotCarrier Carrier(Attitude Wing,double Openness,double LiftCm)
{
    if(!ValidAttitude(Wing)||!std::isfinite(Openness)||Openness<0||Openness>1||!std::isfinite(LiftCm))return {};
    constexpr double UpLimit=8.*Pi/180.,DownLimit=22.*Pi/180.;
    const Attitude V{Wing.Yaw,std::clamp(Wing.Pitch*(Wing.Pitch<0.?.50:.32),-DownLimit,UpLimit)*Openness,Wing.Bank*Openness};
    const auto B=Basis(V);
    return {true,V,B,B.Chord*(-20.)+B.Normal*(60.+LiftCm)};
}
}
