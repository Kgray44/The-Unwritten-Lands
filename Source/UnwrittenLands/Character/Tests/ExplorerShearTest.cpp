// Standalone C++17. Synthetic gusts during a run, landing and a low seat.
// Check every substep, including those between displayed frames.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cassert>
#include <chrono>
#include <cstdio>

namespace
{
using namespace ExplorerDrape;
struct Trial
{
    int Frames=0, Reversed=0, Steps=0, Rising=0;
    float Minimum=1.e6f, Lowest=1.e6f, Peak=0.f;
    double Cpu=0.;
    void Observe(const Cloth& cloth,const Frame& f)
    {
        const auto& p=cloth.Position;
        constexpr int W=Cloth::W;
        ++Steps;
        for (int i=W;i<Cloth::N;++i)
        {
            assert(std::isfinite(p[i].Square()));
            Lowest=std::min(Lowest,p[i].z-f.Floor);
            Peak=std::max(Peak,p[i].Square());
            if (i%W==0) continue;
            const Point a=p[i-W-1],b=p[i-W],c=p[i-1],d=p[i];
            auto h=[](Point v){return Cloth::Height(v);};
            const float signedArea=.5f*std::min(
                (h(a)-h(c))*(b.y-a.y)+(c.y-a.y)*(h(b)-h(a)),
                (h(b)-h(c))*(d.y-b.y)+(c.y-b.y)*(h(d)-h(b)));
            Minimum=std::min(Minimum,signedArea);
            if (signedArea<=0.f || h(d)>=h(b) || c.y>=d.y) ++Reversed;
            if (d.z>b.z+.25f) ++Rising;
        }
    }

    void Drive(int rate,float wet)
    {
        using Clock=std::chrono::steady_clock;
        Cloth cape;
        Frame f;
        cape.Fit(112.f,83.f,wet);
        f.Boots=true;
        f.Gust=.55f;
        f.HemGust=.87f;
        int ticks=0;
        bool reset=true;
        for (int i=0;i<14*rate;++i)
        {
            ++Frames;
            const float t=float(i)/rate;
            const float seat=std::clamp(std::min(t-7.f,13.f-t),0.f,1.f);
            const float drive=t<4.f ? 760.f : 0.f;
            f.Floor=-149.f+85.f*seat;
            f.Wind={t<5.f ? -515.f : 1140.f,690.f*std::sin(t*2.f),0};
            f.YawRate=(t<6.f ? 6.f : 1.4f)*std::sin(5.f*t);
            f.Velocity={drive,0,t>2.f && t<3.f ? 490.f*(5.f-2.f*t) : 0.f};
            f.ShoulderTilt=4.f*std::sin(8.f*t);
            f.CapLift[1]=6.f*(1.f+std::sin(6.f*t));
            f.Sea=t>5.4f && t<6.5f ? -97.f : -300.f;
            f.Hips={-8.f*seat,0.f,-52.f};
            for (int s=0;s<2;++s)
            {
                const float sign=s ? 1.f : -1.f;
                const float pace=t<4.f ? sign*std::sin(11.f*t) : 0.f;
                f.Ankles[s]={pace*38.f+seat*(s ? 45.f : 20.f),sign*15.f,f.Floor+9.f};
                f.Knees[s]={pace*11.f+25.f*seat,sign*13.f,-92.f+63.f*seat};
                f.FitBoot(s,f.Ankles[s]+Point{14.f,0.f,-7.f});
            }
            ticks+=90;
            while (ticks>=rate)
            {
                ticks-=rate;
                const auto clock=Clock::now();
                cape.Advance(f,reset);
                reset=false;
                Cpu+=std::chrono::duration<double,std::micro>(Clock::now()-clock).count();
                Observe(cape,f);
            }
        }
    }
};
}

int main()
{
    Trial sample;
    for (int fps : {24,60,120})
        for (float wet : {0.f,1.f})
            sample.Drive(fps,wet);
    std::printf("frames=%d steps=%d reversed cells=%d min projected area=%.6f cm2 floor=%.3f cm reach=%.2f cm mean wall us/step=%.2f\n",
        sample.Frames,sample.Steps,sample.Reversed,sample.Minimum,sample.Lowest,std::sqrt(sample.Peak),sample.Cpu/sample.Steps);
    std::fflush(stdout);
    assert(sample.Steps==7560 && sample.Lowest>1.99f && sample.Peak<180.f*180.f);
    std::printf("Upturned segments over 2.5 mm: %d\n",sample.Rising);
    assert(sample.Rising>0 && sample.Reversed==0 && sample.Minimum>.0001f);
    std::puts("EMBODY_SHEAR PASS 24, 60 and 120 Hz inputs, 90 Hz solver");
}
#endif
