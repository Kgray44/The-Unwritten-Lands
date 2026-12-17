// Standalone C++17. The neck pivots through a sprint while the runner
// travels straight. Compare measured lateral travel to a rigid extension
// of the shoulders of exactly the same length at each sample.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace ExplorerDrape;
void Run(int fps,float wet,bool pack=false)
{
    Cloth cape;
    cape.Fit(112.f,83.f,wet);
    Frame f;
    f.Gust=f.HemGust=.55f;
    f.Wind={-140.f,90.f,0.f};
    f.Velocity={760.f,0.f,0.f};
    f.AcrossRun={0.f,1.f,0.f};
    f.Hips={-17.f,0.f,-52.f};
    f.Boots=true;
    f.Pack=pack;
    Tunic shirt,collar;
    f.Shirt=&shirt;
    f.Collar=&collar;
    constexpr int W=Cloth::W;
    constexpr int samples[]={10*W+10,20*W,20*W+10,20*W+20};
    double gain[4]{},rigid[4]{};
    float previous=0.f,prevAngle=0.f,prevY[4]{};
    float bendMin=1000.f,bendMax=-1000.f;
    int balance=0,between=0,steps=0;
    auto twist=[&](float a){f.SeamCos=std::cos(a);f.SeamSin=std::sin(a);};
    for (int i=0;i<fps*6;++i)
    {
        const float phase=i*12.5663706f/fps;
        const float wave=std::sin(phase);
        const float angle=(pack ? .55850536f : .34f)*wave;
        twist(angle);
        f.ShoulderTilt=2.6f*std::cos(phase);
        shirt.Clear();
        collar.Clear();
        for (int u=-18;u<=18;u+=2)
        {
            Point p={-14.f+.007f*u*u,float(u),-5.f};
            collar.Include(p.x,p.y,p.z,true);
            p=f.FromShoulders(p);
            shirt.Include(p.x,p.y,p.z,false);
        }
        shirt.Finish();
        collar.Finish();
        for (int k=0;k<2;++k)
        {
            const float sign=k ? 1.f : -1.f;
            f.Sleeves[2*k].Fit(f.FromShoulders({0,21*sign,-4}),{20*sign*wave,27*sign,-28},10);
            f.Knees[k]={-8+18*sign*wave,12*sign,-84};
            f.Ankles[k]={-22-46*std::max(0.f,sign*wave),13*sign,-128+31*std::max(0.f,sign*wave)};
            f.FitBoot(k,f.Ankles[k]+Point{8,0,-13});
        }
        balance+=90;
        const int count=balance/fps;
        balance%=fps;
        for (int j=1;j<=count;++j)
        {
            twist(previous+(angle-previous)*float(j)/count);
            cape.Advance(f,steps++==0);
        }
        if (count) previous=angle;
        twist(angle);
        Cloth::Grid display;
        if (!count)
        {
            ++between;
            const auto before=cape.Position;
            cape.BetweenSteps(f,display);
            for (int k=0;k<Cloth::N;++k) assert((before[k]-cape.Position[k]).Square()==0.f);
        }
        const auto& surface=count ? cape.Position : display;
        for (int k=0;k<W;++k)
        {
            const auto pin=f.ToShoulders(surface[k]);
            auto rest=cape.Rest[k];
            rest.z+=float(f.Rise(rest.x,rest.y));
            rest.x=std::min(rest.x,collar.Behind(rest.y,rest.z,f.Separation));
            assert((pin-rest).Square()<.0001f);
        }
        for (int k=W;k<Cloth::N;++k)
        {
            assert(std::isfinite(surface[k].Square()));
            assert(Cloth::Height(surface[k-W])-Cloth::Height(surface[k])>.55f);
            if (k%W) assert(surface[k].y>surface[k-1].y);
        }
        const float turn=angle-prevAngle;
        prevAngle=angle;
        for (int j=0;j<4;++j)
        {
            const auto p=surface[samples[j]];
            if (i>=2*fps)
            {
                gain[j]+=turn*(p.y-prevY[j]);
                rigid[j]+=turn*turn*p.x;
            }
            prevY[j]=p.y;
        }
        if (i>=2*fps)
        {
            const float bow=surface[15*W+10].x-.5f*(surface[10*W+10].x+surface[20*W+10].x);
            bendMin=std::min(bendMin,bow);
            bendMax=std::max(bendMax,bow);
        }
    }
    std::printf("%d Hz wet %.1f between %d bend %.2f cm synchronized fraction mid left center right",fps,wet,between,bendMax-bendMin);
    for (int j=0;j<4;++j) std::printf(" %.3f",gain[j]/rigid[j]);
    std::puts("");
    std::fflush(stdout);
    assert(steps==540 && between==std::max(0,fps-90)*6);
    assert(bendMax-bendMin>1.f);
    for (int j=0;j<4;++j) assert(rigid[j]<0. && std::abs(gain[j]/rigid[j])<.6);
}
}

int main()
{
    for (int fps:{24,60,120}) for (float wet:{0.f,1.f}) Run(fps,wet);
    std::puts("Pack at 32 degrees");
    Run(120,0.f,true);
    Run(120,1.f,true);
    std::puts("EMBODY_RUNNING_CAPE PASS");
}
#endif
