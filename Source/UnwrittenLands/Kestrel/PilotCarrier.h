#pragma once
#include "FlightState.h"
namespace Kestrel {
// The visual carrier uses flight yaw and bank but never effective pitch.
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
    const Attitude V{Wing.Yaw,0.,Wing.Bank*Openness};
    const auto B=Basis(V);
    return {true,V,B,B.Chord*(-20.)+B.Normal*(60.+LiftCm)};
}
}
