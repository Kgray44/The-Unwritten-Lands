#pragma once
#include "../Engineering/LineDrive.h"

namespace GrappleMovement::Travel
{
namespace Line=Ingenuity::LineV1;
// A field shot carries one finite launch assist. It cannot be refreshed
// by braking, lowering, or changing focus. No workshop cell is refilled.
// The installed gear ratio, inertia, drum, cord and catch limits still apply.
inline constexpr double ChargeJ=64000.;
inline Line::Profile Boost(Line::Profile P)
{
    P.PowerW*=16.;
    P.StallNm*=3.;
    P.FreeRadS*=5.;
    P.AccelMs2*=6.;
    return P;
}

// The assisted harness counters sideways gravity while suspended. The
// line still lifts the full axial weight. Passive drag arrests inward
// momentum that a unilateral cable cannot stop when the drum brakes.
inline void Guide(Line::Frame& F,double Minimum)
{
    if (F.A.Motion!=Line::Mobility::Free) return;
    const auto D=(F.B.Mount.WorldCm-F.A.Mount.WorldCm)*.01;
    const double Range=D.Size();
    if (Range<1.e-6) return;
    const auto Axis=D*(1./Range);
    const double Gravity=std::abs(F.A.AccelerationMs2.Z);
    if (Axis.Dot(F.GroundNormal)>1.e-6) F.GroundNormal={};
    const auto Up=F.GroundNormal;
    const auto Along=Axis-Up*Axis.Dot(Up);
    const double Factor=Along.Size();
    if (Factor<1.e-6) return;
    const auto Forward=Along*(1./Factor);
    const auto V=F.A.VelocityMs;
    const double In=V.Dot(Forward);
    // A low pin stops the feet below it. Slow along the floor before
    // the line becomes perpendicular and loses its mechanical advantage.
    const bool Floor=Up!=Line::Point{};
    const double Room=std::max(0.,Floor ? Range*Factor-.25 : Range-Minimum);
    // Keep enough distance for a 16 m/s² stop with one substep of margin.
    const double Limit=std::min(9.,std::sqrt((Floor ? 12. : 32.)*Room)*.88);
    F.WindLimitMs=std::max(.18,Limit)*Factor;
    const bool Wind=F.Intent==Line::Command::Wind && Room>1.e-5;
    const double Weight=std::max(.5,Gravity*Forward.Z);
    const double Resistance=Wind ? (Floor ? 9. : 20.) : 48.;
    const double Drag=In>0. && (!Wind || (Limit<9. && In>=Limit-.25)) ?
        std::min(In/F.Seconds,Resistance) : 0.;
    F.A.AccelerationMs2=Forward*(-std::max(Weight,Drag))-
        (V-Forward*In)*std::min(18.,1./F.Seconds)-Up*Gravity;
}

// Ballistic exit after reaching a ledge. Inputs and output are in cm.
// The host must verify actual clearance along the entire arc.
struct Exit
{
    double Up=0.,Seconds=0.;
    bool Valid() const {return Seconds>0.;}
};
inline Exit Ledge(double Rise,double Gravity)
{
    if (!(Rise>=15. && Rise<=280. && Gravity>=100. && Gravity<=3000.)) return {};
    const double Speed=std::sqrt(2.*Gravity*(Rise+45.));
    return {Speed,(Speed+std::sqrt(2.*Gravity*45.))/Gravity};
}
}
