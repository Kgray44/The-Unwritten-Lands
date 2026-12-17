#pragma once
#include "CoastField.h"

// Continuous fields in wind-relative metres. Keep Tools/WindField.py in sync.
// There is no simulation tick, random draw, or per-instance replicated state.
namespace Coast
{
struct AirSample
{
    float Front, Eddy, Ripple;
};

inline float AirCell(float x,float y,U32 salt)
{
    const int i=int(std::floor(x)), j=int(std::floor(y));
    const float a=x-i, b=y-j;
    const float u=a*a*(3.f-2.f*a), v=b*b*(3.f-2.f*b);
    auto Corner=[salt](int ix,int iy)
    {
        const U32 k=Scramble(U32(ix)*0x8da6b343u ^ U32(iy)*0xd8163841u ^ salt);
        return float(k>>8)*(1.f/8388608.f)-1.f;
    };
    const float top=Corner(i,j)*(1.f-u)+Corner(i+1,j)*u;
    const float bottom=Corner(i,j+1)*(1.f-u)+Corner(i+1,j+1)*u;
    return top+(bottom-top)*v;
}

inline AirSample Air(float along,float across,float t)
{
    const float bank=AirCell((along-11.8f*t+.23f*across)/47.f,
                             (across+1.43f*t-.11f*along)/31.f,0x83bd9051u);
    const float eddy=AirCell((along-8.2f*t-.31f*across)/16.7f+.41f*bank,
                             (across-1.17f*t+.22f*along)/11.3f,0x12fabc37u);
    const float rip=AirCell((along-5.35f*t+.56f*across)/5.3f+.32f*eddy,
                            (across+.63f*t-.28f*along)/3.7f+.28f*bank,0xb9247239u);
    return {float(Ramp(.15,.85,.5f+.40f*bank+.26f*eddy+.12f*rip)),eddy,rip};
}
}
