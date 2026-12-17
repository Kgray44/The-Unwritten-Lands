#include "../Source/UnwrittenLands/CoastRain.h"
#include <cassert>
#include <cstdio>
using namespace Coast;

int main()
{
    int saved=0, visible=0;
    for (int pitch=-90; pitch<=90; pitch+=3)
    for (int angle=-180; angle<=180; angle+=5)
    for (double distance : {90.,104.999,105.,106.,203.,490.,606.})
    for (double cone : {.1,.35,.6,.95})
    {
        const double rad=std::acos(-1.)/180.;
        const double z=std::sin(pitch*rad), dot=distance*std::cos(angle*rad)*std::cos(pitch*rad);
        const bool admit=MaySeeWater(dot,distance*distance,z,820.,cone);
        if (!admit) ++saved;
        for (double below=MinRainClearance-BeadLift; below<=820.; below+=5.)
        {
            const double along=dot-z*below, r2=distance*distance+below*below;
            if (along<MinWaterAlong || r2>820.*820. || along*along<cone*r2) continue;
            ++visible;
            assert(admit);
        }
    }
    assert(saved>0 && visible>0);
    printf("Rain bound PASS rejected=%d retained_visible=%d\n",saved,visible);
    for (int hz : {30,60,90,120,240})
    for (float density : {0.f,.125f,.5f,1.f})
    {
        float credit=0.f;
        int total=0;
        for (int frame=0;frame<10*hz;++frame)
        {
            const int hits=WaterTickets(credit,density,1.f/hz,108.f);
            assert(hits>=0 && hits<=4 && credit>=0.f && credit<1.f);
            total+=hits;
        }
        assert(std::abs(total-1080.*density)<=1.);
    }
    float credit=.25f;
    assert(WaterTickets(credit,1.f,5.f,108.f)==4);
    assert(WaterTickets(credit,0.f,.1f,108.f)==0);
    assert(WaterTickets(credit,1.f,.1f,0.f)==0);
    for (float lift : {45.f,58.f,72.f,89.f})
    for (float life : {.067f,.115f,.135f,.22f})
    for (float wave : {-80.f,0.f,80.f})
    {
        const float t=WaterLifetime(lift,life);
        const float height=1.f+(wave+lift)*t-490.f*t*t;
        assert(t>0.f && t<=life && height>=wave*t-.0001f);
        if (t<life) assert(std::abs(height-wave*t)<.0001f);
    }
    for (int used=0;used<=448;++used)
    for (int spare=0;spare<=100;++spare)
    {
        const int slots=WaterSlots(spare,used);
        assert(slots>=0 && slots<=32 && used+slots<=448 && slots<=spare);
    }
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
