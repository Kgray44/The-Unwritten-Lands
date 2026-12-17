// Compile as standalone C++17. Emit 180 s of fixed probes at 10 Hz.
#include "../Source/UnwrittenLands/CoastGust.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main(int argc,char** argv)
{
    const bool old=argc>=2 && std::strcmp(argv[1],"old")==0;
    const bool display=argc>=2 && std::strcmp(argv[1],"display")==0;
    // Two neighbours, then probes across a clearing, shore and ridge.
    const float probes[][2]={{0,0},{.5f,.4f},{5,-4},{12,18},{-22,15},{33,0},{0,-42},{57,35},{-71,-30}};
    for (int i=0; i<1800; ++i)
    {
        const float t=float((argc>2 ? 20. : 0.)+.1*i);
        if (display)
        {
            for (float along : {-15.f,0.f,15.f})
                std::printf("%.7f ",Coast::Air(along,0.f,t).Front);
            std::puts("");
            continue;
        }
        for (const auto& p : probes)
        {
            const auto a=Coast::Air(p[0],p[1],t);
            assert(std::isfinite(a.Front) && a.Front>=0 && a.Front<=1);
            assert(std::abs(a.Eddy)<=1 && std::abs(a.Ripple)<=1);
            assert(a.Front==Coast::Air(p[0],p[1],t).Front);
            assert(std::abs(a.Front-Coast::Air(p[0]+.001f,p[1],t+.001f).Front)<.01f);
            const double value=old ? Coast::Ramp(.2,1.,std::sin(.42*(t-p[0]/12.))) : a.Front;
            std::printf("%.7f ",value);
        }
        std::puts("");
    }
}
