#pragma once
#include <algorithm>
#include <cmath>
namespace Kestrel {
// Diagnostic landing-site screen, not a release/aircraft flight solver.
// Units: m/s, m, dimensionless ground slopes. Native movement remains owner.
enum class FlareReject {None,Invalid,Headwind,Crosswind,DryRunout,Clearance,Sink,RisingAir,LandingCoverage,Uphill,SideSlope,Obstacles,Count};
// Canonical island-local lattice; three half-cell refinements are visited
// only if a preceding lattice had no admitted calm landing candidate.
// Fixed complete search order makes selection independent of pawn spawn drift.
struct FlareGridOffset {double X,Y;};
inline constexpr int CalmFlareLattices=4;
inline constexpr FlareGridOffset CalmFlareOffset(int phase){
    return {(phase&1)!=0?.5:0.,(phase&2)!=0?.5:0.};
}
struct LandingScreen {double HeadwindMs=0.,CrosswindMs=0.,ClearanceM=0.,MeanSinkMs=0.,MeanRisingMs=0.,PeakRisingMs=0.,PeakUphill=0.,PeakSideSlope=0.,MeanUphill=0.;bool Dry=false;int RisingCount=0,LandingCount=0,GentleSites=0;bool Calm=false;};
struct SwoopRunway {int Checkpoints,LandingFirst,LandingLast;double PostRecoveryTrimDeg,LaunchDeckCm,DryShoulderCm,PreTriggerRiseMaxCm;};
inline constexpr SwoopRunway SwoopCorridor(bool high){
    // Native 259 recovered both dives into actual climbs but overshot dry terrain.
    // Use a lower solid-deck launch with enough measured height to reach 20/40 m/s,
    // and survey a longer, wider dry corridor. Native 260 regular swoop passed;
    // high reached 40m/s with 120m remaining then overran atmospheric coverage.
    // The 15m lower high deck retains a margin over the 80m pull-up floor.
    // Native 312 travelled 482m before shore recovery on the new efficient wing;
    // its 350m screen was insufficient. Keep the demonstrated 600m high-dive
    // lane unchanged, and screen a 550m actual dry regular-swoop runout.
    // 328 physically recovered and landed, but its deliberate post-pull
    // W hold at -17deg left only 2.97s of stable native descent. Trim to
    // -14deg with the ordinary key release; retain the same 3s gate.
    return high ? SwoopRunway{60,24,60,-14.,25500.,600.,2000.} : SwoopRunway{55,38,55,-3.,8000.,600.,0.};
}
inline double DriftPredictionCm(double distanceM,double crosswindMs){
    if(!std::isfinite(distanceM)||!std::isfinite(crosswindMs)||distanceM<0.)return 0.;
    return .5*crosswindMs*100.*distanceM/12.; // bounded survey assumption, not trajectory truth
}
// Matched ordinary cruise must advance down its dry selected lane, rather
// than drift nearly perpendicular to it. Probe-only weather admission.
inline FlareReject ScreenCruiseAlignment(double headwind,double crosswind){
    if(!std::isfinite(headwind)||!std::isfinite(crosswind))return FlareReject::Invalid;
    if(headwind<.5||headwind>6.75)return FlareReject::Headwind;
    if(std::abs(crosswind)>3.)return FlareReject::Crosswind;
    return FlareReject::None;
}
inline double CruiseAlignmentPenalty(double headwind,double crosswind){
    // Prefer lower crosswind; avoid the strongest possible headwind where
    // two otherwise comparable native terrain lanes qualify.
    return 12.*std::abs(crosswind)+6.*std::max(0.,headwind-5.5);
}
inline FlareReject ScreenFlare(const LandingScreen& a){
    for(double n:{a.HeadwindMs,a.CrosswindMs,a.ClearanceM,a.MeanSinkMs,a.MeanRisingMs,a.PeakRisingMs,a.PeakUphill,a.PeakSideSlope,a.MeanUphill})if(!std::isfinite(n))return FlareReject::Invalid;
    if(a.Calm){if(std::abs(a.HeadwindMs)>.001||std::abs(a.CrosswindMs)>.001)return FlareReject::Invalid;}else if(a.HeadwindMs<.5)return FlareReject::Headwind;
    if(std::abs(a.CrosswindMs)>2.5)return FlareReject::Crosswind;
    if(!a.Dry)return FlareReject::DryRunout;
    if(a.ClearanceM<7.)return FlareReject::Clearance;
    if(a.MeanSinkMs>.7)return FlareReject::Sink;
    if(a.RisingCount!=20||a.MeanRisingMs>.60||a.PeakRisingMs>1.5)return FlareReject::RisingAir;
    if(a.PeakUphill>.40)return FlareReject::Uphill;
    if(a.PeakSideSlope>.32)return FlareReject::SideSlope;
    if(a.LandingCount!=30||a.GentleSites<15)return FlareReject::LandingCoverage;
    return FlareReject::None;
}
}
