#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>
namespace Quartermaster
{
struct CoilPoint { double X=0,Y=0,Z=0; };
struct CoilPresentation {bool Valid=false;double LengthCm=0,OuterRadiusCm=0,HalfWidthCm=0,RopeRadiusCm=0;std::vector<CoilPoint> Points;};
// Presentation of a single known line, not mutable inventory or invented stock.
// A circular helix uses its real recorded length with spaced adjacent turns.
inline CoilPresentation CoilFor(int LineMillimeters,double RadiusMm=110.,double DiameterMm=8.)
{
    constexpr double Pi=3.14159265358979323846;
    if(LineMillimeters<100||LineMillimeters>100000||!std::isfinite(RadiusMm)||RadiusMm<25||RadiusMm>300||!std::isfinite(DiameterMm)||DiameterMm<3||DiameterMm>35||DiameterMm>=RadiusMm)return {};
    const double R=RadiusMm*.1,Pitch=DiameterMm*.105,Length=LineMillimeters*.1,Rope=DiameterMm*.05;
    const double TurnLength=std::hypot(2.*Pi*R,Pitch),Turns=Length/TurnLength;
    const auto Count=static_cast<std::size_t>(std::ceil(Turns*40.));if(!Count||Count>8192)return {};
    CoilPresentation Out;Out.Valid=true;Out.LengthCm=Length;Out.RopeRadiusCm=Rope;Out.OuterRadiusCm=R+Rope;Out.HalfWidthCm=Turns*Pitch*.5+Rope;
    Out.Points.reserve(Count+1);
    for(std::size_t I=0;I<=Count;++I){double T=double(I)/double(Count)*Turns;Out.Points.push_back({(T-Turns*.5)*Pitch,R*std::cos(T*2.*Pi),R*std::sin(T*2.*Pi)});}
    return Out;
}
}
