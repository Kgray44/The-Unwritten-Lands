#pragma once
#include <algorithm>
#include <cmath>
namespace Kestrel {
// Diagnostic landing-site screen, not a release/aircraft flight solver.
// Units: m/s, m, dimensionless ground slopes. Native movement remains owner.
enum class FlareReject {None,Invalid,Headwind,Crosswind,DryRunout,Clearance,Sink,RisingAir,LandingCoverage,Uphill,SideSlope,Obstacles,Count};
struct LandingScreen {double HeadwindMs=0.,CrosswindMs=0.,ClearanceM=0.,MeanSinkMs=0.,MeanRisingMs=0.,PeakRisingMs=0.,PeakUphill=0.,PeakSideSlope=0.,MeanUphill=0.;bool Dry=false;int RisingCount=0,LandingCount=0,GentleSites=0;bool Calm=false;};
struct SwoopRunway {int Checkpoints,LandingFirst,LandingLast;double PostRecoveryTrimDeg;};
inline constexpr SwoopRunway SwoopCorridor(bool high){
    // Native 257: low touchdown lane at ~170m, high reached 483m airborne.
    // Use inland real terrain and a deliberate post-recovery descent rather
    // than the previous 100m survey and near-level glide beyond the island.
    return high ? SwoopRunway{45,24,45,-17.} : SwoopRunway{24,10,24,-3.};
}
inline double DriftPredictionCm(double distanceM,double crosswindMs){
    if(!std::isfinite(distanceM)||!std::isfinite(crosswindMs)||distanceM<0.)return 0.;
    return .5*crosswindMs*100.*distanceM/12.; // bounded survey assumption, not trajectory truth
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
