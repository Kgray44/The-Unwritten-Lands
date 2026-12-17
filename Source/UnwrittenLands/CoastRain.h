#pragma once

#include "CoastGust.h"

namespace Coast
{
// Camera-space half extents in cm. The lens budget is calculated once per
// view. Soil and water splashes retain their original world-space size.
struct SplashQuad
{
    double Width,Length,Opacity;
};

inline double ShoulderScale(double halfFovDegrees)
{
    return std::tan(halfFovDegrees*.017453292519943295)*.0032;
}

// Use the same angular reference as body impacts. Allow part of the
// magnification when inspecting a narrow field of view.
inline double StreakBudget(double shoulderScale)
{
    return shoulderScale>=.0032 ? shoulderScale : std::sqrt(.0032*shoulderScale);
}

struct StreakResponse
{
    double Scale,Opacity;
};

// A smooth knee preserves the shape of thin marks. Scale both axes to
// retain wind slant, foreshortening and aspect without changing flight.
inline StreakResponse ProjectStreak(double halfQuad,double budget)
{
    const double start=budget*(.0026/.0032);
    if (halfQuad<=start) return {1.,1.};
    const double excess=halfQuad-start;
    const double room=budget-start;
    const double scale=(start+excess*room/(room+excess))/halfQuad;
    return {scale,.65+.35*scale};
}

inline SplashQuad ProjectSplash(bool body,double along,double scale,double size,double speed)
{
    const double stretch=1.+speed*.009;
    if (!body) return {size,size*stretch,1.};
    const double budget=along*scale;
    const double width=std::min(size,budget);
    return {width,std::min(width*stretch,2.*budget),.56+.44*width/size};
}

// The front leads the shower. When a shower passes, the last rain stops
// before the sky fully clears. From is the snapshot at the last command.
inline float RainRamp(float from,float to,float age)
{
    const double t=to>from ? Ramp(.27,.94,age) : Ramp(.0,.63,age);
    return float(Mix(from,to,t));
}

// Normalized surface water. Wetting and evaporation have different time
// constants. Integrate the changing front from a transition snapshot, then
// solve the settled tail directly. No dependence on client frame rate.
inline double SurfaceWater(double initial,float from,float to,double elapsed,double duration)
{
    if (elapsed<=0.) return initial;
    auto Advance=[](double wet,double intensity,double seconds)
    {
        const double supply=intensity/8.;
        const double rate=supply+(1.-intensity)/45.;
        return Mix(supply/rate,wet,std::exp(-seconds*rate));
    };
    if (from==to) return Advance(initial,to,elapsed);
    duration=std::max(duration,1.);
    const double front=std::min(duration,elapsed);
    // Fixed bins keep completed terms stable across frames and reversals.
    const double width=duration/64.;
    double wet=initial;
    for (int i=0;i<64 && i*width<front;++i)
    {
        const double seconds=std::min(width,front-i*width);
        const float strength=RainRamp(from,to,float((i*width+seconds*.5)/duration));
        wet=Advance(wet,strength,seconds);
    }
    return Advance(wet,to,elapsed-front);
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
