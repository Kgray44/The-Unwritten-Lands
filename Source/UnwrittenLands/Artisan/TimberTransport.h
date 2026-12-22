#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
namespace Artisan
{
struct LogLoad{double DryKg=0,VolumeM3=0,WaterRatio=0,DiameterM=.30;};
enum class CarrierKind:std::uint8_t{Drag,Sled,Roller,Cart};
enum class HaulStatus:std::uint8_t{Ready,Blocked,Traction,BrakeRequired,Sinks,TooShallow,Invalid};
struct HaulSite
{
    double SlopeRadians=0,StaticFriction=0,KineticFriction=0,TractionN=0,BrakeN=0,DistanceM=0;
    bool RouteClear=false,SupportQualified=false;
};
struct HaulForecast
{
    HaulStatus Status=HaulStatus::Invalid;
    double WetKg=0,StaticPullN=0,SteadyPullN=0,BrakeN=0,WorkJ=0,NormalN=0;
};
inline bool ValidLog(LogLoad L){
    const auto In=[](double x,double lo,double hi){return std::isfinite(x)&&x>=lo&&x<=hi;};
    return In(L.DryKg,.1,100000)&&In(L.VolumeM3,.0001,100)&&In(L.WaterRatio,0,2)&&In(L.DiameterM,.03,3)&&
        In(L.DryKg/L.VolumeM3,100,2000);
}
// Static and kinetic resistance estimate for a single surveyed slope.
// Actual hauling uses Ingenuity's shared line/contact solver and QM custody.
inline HaulForecast EstimateHaul(LogLoad L,HaulSite S,CarrierKind C)
{
    const auto In=[](double x,double l,double h){return std::isfinite(x)&&x>=l&&x<=h;};
    constexpr double Gravity=9.81;
    if(!ValidLog(L)||!In(S.SlopeRadians,-1.2,1.2)||!In(S.StaticFriction,0,2)||
       !In(S.KineticFriction,0,S.StaticFriction)||!In(S.TractionN,0,1e6)||!In(S.BrakeN,0,1e6)||
       !In(S.DistanceM,.01,10000)||static_cast<unsigned>(C)>static_cast<unsigned>(CarrierKind::Cart))return {};
    if(!S.RouteClear||!S.SupportQualified)return {HaulStatus::Blocked};
    HaulForecast H;H.WetKg=L.DryKg*(1+L.WaterRatio);H.NormalN=H.WetKg*Gravity*std::cos(S.SlopeRadians);
    const auto Grade=H.WetKg*Gravity*std::sin(S.SlopeRadians);
    // Authored idealized fixture coefficients; actual roller/cart conditions
    // must be independently supported and terrain-qualified by the owner.
    auto MuS=S.StaticFriction,MuK=S.KineticFriction;
    if(C==CarrierKind::Sled){MuS*=.7;MuK*=.7;}
    else if(C==CarrierKind::Roller){MuS=std::min(MuS,.07);MuK=std::min(MuK,.035);}
    else if(C==CarrierKind::Cart){MuS=std::min(MuS,.05);MuK=std::min(MuK,.025);}
    H.StaticPullN=std::max(0.,Grade+MuS*H.NormalN);
    H.SteadyPullN=std::max(0.,Grade+MuK*H.NormalN);
    H.BrakeN=std::max(0.,-Grade-MuK*H.NormalN);
    H.WorkJ=H.SteadyPullN*S.DistanceM;
    H.Status=H.BrakeN>S.BrakeN?HaulStatus::BrakeRequired:H.StaticPullN>S.TractionN?HaulStatus::Traction:HaulStatus::Ready;
    return H;
}
struct FloatForecast{HaulStatus Status=HaulStatus::Invalid;double ImmersedFraction=0,DraftM=0,ReserveKg=0;};
// Horizontal cylindrical section approximation. It supplies a floatability
// estimate, not a water force, rafting or Confluence clearance result.
inline FloatForecast FloatLog(LogLoad L,double WaterDensity,double DepthM,bool ChannelQualified)
{
    if(!ValidLog(L)||!std::isfinite(WaterDensity)||WaterDensity<900||WaterDensity>1200||
       !std::isfinite(DepthM)||DepthM<0||DepthM>100)return {};
    if(!ChannelQualified)return {HaulStatus::Blocked};
    const auto Wet=L.DryKg*(1+L.WaterRatio);const auto Capacity=L.VolumeM3*WaterDensity;
    if(Wet>=Capacity)return {HaulStatus::Sinks,1,L.DiameterM,Capacity-Wet};
    const auto Fraction=Wet/Capacity;constexpr double Pi=3.14159265358979323846;
    double Lo=0,Hi=1;
    for(int i=0;i<40;++i){
        const auto H=(Lo+Hi)*.5;const auto C=1-2*H;
        const auto F=(std::acos(C)-C*std::sqrt(std::max(0.,1-C*C)))/Pi;
        if(F<Fraction)Lo=H;else Hi=H;
    }
    const auto Draft=L.DiameterM*(Lo+Hi)*.5;
    return {DepthM<Draft+.01?HaulStatus::TooShallow:HaulStatus::Ready,Fraction,Draft,Capacity-Wet};
}
}
