#pragma once
#include "FlightState.h"
#include "NaturalFlight.h"

namespace Kestrel
{
// Carry the *existing* heading error across a discontinuous, accepted
// native trajectory change. This is a post-movement observation, never a
// new acceleration, bank command, pitch command, speed cap or turn assist.
// Small ordinary course changes remain with PlayerControl's rate limiter.
struct NativeCourseTransport
{
    bool Applied=false;
    Attitude Wing{};
    double DeltaYaw=0.,PriorError=0.,ResultError=0.,BeforeSpeed=0.,AfterSpeed=0.;
};
inline NativeCourseTransport TransportNativeCourse(Attitude Wing,Vec BeforeMs,Vec AfterMs,double Dt,double FlightAge,bool BlockingHit)
{
    NativeCourseTransport R;R.Wing=Wing;
    if(!ValidAttitude(Wing)||!BeforeMs.Finite(200.)||!AfterMs.Finite(200.)||!std::isfinite(Dt)||Dt<=0.||Dt>.125||
       !std::isfinite(FlightAge)||LaunchYawFollow(FlightAge)<1.)return R;
    R.BeforeSpeed=std::hypot(BeforeMs.x,BeforeMs.y);R.AfterSpeed=std::hypot(AfterMs.x,AfterMs.y);
    // An uninformative nearly-static course must never jerk the pilot around.
    if(R.BeforeSpeed<5.||R.AfterSpeed<3.)return R;
    const double OldYaw=std::atan2(BeforeMs.y,BeforeMs.x),NewYaw=std::atan2(AfterMs.y,AfterMs.x);
    R.DeltaYaw=Wrap(NewYaw-OldYaw);R.PriorError=Wrap(Wing.Yaw-OldYaw);
    const double HorizontalImpulse=std::hypot(AfterMs.x-BeforeMs.x,AfterMs.y-BeforeMs.y);
    // A normal 120Hz/60Hz bank turn cannot meet these thresholds. A
    // native contact notification admits the recorded sharp redirect;
    // without one, require both severe speed loss AND course change,
    // so an ordinary strong free-air turn cannot use this path.
    const double MinDelta=(BlockingHit?25.:35.)*Pi/180.;
    if(std::abs(R.DeltaYaw)<std::max(MinDelta,3.0*Dt)||HorizontalImpulse<3.||
       (!BlockingHit&&R.AfterSpeed>R.BeforeSpeed*.65))return R;
    R.Wing.Yaw=Wrap(Wing.Yaw+R.DeltaYaw);
    R.ResultError=Wrap(R.Wing.Yaw-NewYaw);
    R.Applied=true;
    return R;
}
}
