#include "../Source/UnwrittenLands/CoastRain.h"
#include <cassert>
#include <cstdio>
using namespace Coast;

int main()
{
    int n=0;
    for (double fov : {22.5,30.,45.,55.})
    for (double cm : {46.1,60.,84.,99.,126.,325.,520.,900.})
    for (double size : {.71,1.14,1.64})
    for (double speed : {0.,78.,144.,320.,490.})
    for (bool body : {false,true})
    {
        const auto q=ProjectSplash(body,cm,ShoulderScale(fov),size,speed);
        const double distance=cm*std::tan(fov*std::acos(-1.)/180.);
        assert(q.Width>0. && q.Width<=size && q.Length>0. && q.Length<=size*(1.+.009*speed));
        assert(q.Opacity>=.56 && q.Opacity<=1.+1.e-12);
        if (body)
        {
            assert(q.Width/distance<=.00320001 && q.Length/distance<=.00640001);
        }
        else
        {
            assert(q.Width==size && q.Length==size*(1.+speed*.009) && q.Opacity==1.);
        }
        ++n;
    }
    const auto q=ProjectSplash(true,84.,ShoulderScale(22.5),1.64,144.);
    const double px=1014./(84.*std::tan(std::acos(-1.)/8.));
    printf("Splash PASS n=%d inspection=%.2f x %.2f px alpha=%.3f\n",n,px*q.Width,px*q.Length,q.Opacity);
}
