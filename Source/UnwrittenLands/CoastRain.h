#pragma once

#include "CoastGust.h"

namespace Coast
{
// The front leads the shower. When a shower passes, the last rain stops
// before the sky fully clears. From is the snapshot at the last command.
inline float RainRamp(float from,float to,float age)
{
    const double t=to>from ? Ramp(.27,.94,age) : Ramp(.0,.63,age);
    return float(Mix(from,to,t));
}

// Coordinates in metres, projected onto the authored wind axes. Travel
// already integrates changing wind, including stops. The pattern must not
// turn or jump when the host adjusts the wind speed.
inline float Shower(float along,float across,float travel)
{
    const float x=along-.71f*travel;
    const float body=AirCell(x/114.f,across/81.f,0x72ac83b1u);
    const float edge=AirCell((x+across*.27f)/41.f+.5f*body,across/37.f,0x6961425du);
    return .22f+.78f*float(Ramp(-.74,.34,body+.34f*edge));
}

// Wrap a moving world position in a volume around the observer. Interior
// drops keep their position when the camera turns, walks or changes lenses.
inline double NearEye(double point,double eye,double radius)
{
    const double span=radius*2.;
    return point-span*std::floor((point-eye+radius)/span);
}
}
