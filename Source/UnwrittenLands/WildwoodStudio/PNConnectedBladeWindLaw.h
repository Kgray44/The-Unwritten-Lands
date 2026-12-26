#pragma once
#include <algorithm>
#include <cmath>
namespace WildwoodStudio::PNConnectedBladeWindLaw {
inline constexpr double ReviewedGainRangeMps=6.;
struct Setting {bool Valid=false,Saturated=false;double SpeedMps=0.,DirectionDegrees=0.,Strength=0.;};
// Vendor strength is a bounded visual gain, not a physical wind speed.
inline Setting Map(double X,double Y,double LastDirection){
 if(!std::isfinite(X)||!std::isfinite(Y)||!std::isfinite(LastDirection))return {};
 const double Speed=std::hypot(X,Y);if(!std::isfinite(Speed))return {};
 const double Degrees=Speed==0.?LastDirection:std::fmod(std::atan2(Y,X)*180./3.14159265358979323846+360.,360.);
 return {true,Speed>ReviewedGainRangeMps,Speed,Degrees,std::min(Speed,ReviewedGainRangeMps)/ReviewedGainRangeMps};
}
}
