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
        (V-Forward*In)*std::min(V.Z>0. && Room>1. ? 2.8 : 18.,1./F.Seconds)-Up*Gravity;
}

// Redirect the lift across a taut cord. This gives the capsule clearance
// above the ray without lengthening the rope or advancing the drum.
inline Line::Point Lift(Line::Point ToHook,Line::Point Velocity,double Speed)
{
    const double Length=ToHook.Size();
    if (!(Length>1.e-6 && Speed>0.)) return {};
    const auto D=ToHook*(1./Length);
    const auto Across=Line::Point{0.,0.,1.}-D*D.Z;
    const double Size=Across.Size();
    // Vertical suspension permits a normal upward jump into slack.
    // A taut anchor directly beneath the body cannot supply that motion.
    if (Size<.12) return D.Z>0. ? Line::Point{0.,0.,std::max(0.,Speed-Velocity.Z)} : Line::Point{};
    const auto Up=Across*(1./Size);
    return Up*std::max(0.,Speed-Velocity.Dot(Up));
}

// Ballistic exit after reaching a ledge. Inputs and output are in cm.
// The host must verify actual clearance along the entire arc.
struct Exit
{
    double Up=0.,Seconds=0.;
    bool Valid() const {return Seconds>0.;}
};
// A downward surface shot must stop reeling before the harness enters
// the floor. Check the whole free-flight landing in the movement owner.
inline Exit Landing(double Rise,double Run,double Gravity)
{
    if (!(Rise>=-180. && Rise<=70. && Run>0. && Run<=390. && Gravity>=100. && Gravity<=3000.)) return {};
    const double Peak=std::max(0.,Rise)+54.;
    const double Up=std::sqrt(2.*Gravity*Peak);
    const double Time=(Up+std::sqrt(2.*Gravity*(Peak-Rise)))/Gravity;
    if (Run>Time*595.) return {};
    return {Up,Time};
}
inline Exit Ledge(double Rise,double Gravity)
{
    if (!(Rise>=15. && Rise<=280. && Gravity>=100. && Gravity<=3000.)) return {};
    const double Speed=std::sqrt(2.*Gravity*(Rise+45.));
    return {Speed,(Speed+std::sqrt(2.*Gravity*45.))/Gravity};
}
}
