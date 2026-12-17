// Independent fixed-step wind, fold and contact check, in centimetres.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace ExplorerDrape;
struct Stats
{
    float Low=1.e6f, High=-1.e6f, HingeLow=1.e6f, HingeHigh=-1.e6f;
    int Folds=0;
    void Observe(const Cloth& cape,bool reversal)
    {
        const auto& p=cape.Position;
        constexpr int w=Cloth::W;
        for (int i=w;i<Cloth::N;++i)
        {
            assert(std::isfinite(p[i].Square()) && p[i].Square()<180.f*180.f);
            if (reversal && (p[i].z>=p[i-w].z || (i%w && p[i].y<=p[i-1].y))) ++Folds;
        }
        if (reversal) return;
        constexpr int k=Cloth::N-1-w/2;
        const float middle=p[k-5*w].x-.5f*(p[k].x+p[k-10*w].x);
        HingeLow=std::min(HingeLow,middle);
        HingeHigh=std::max(HingeHigh,middle);
        Low=std::min(Low,p[k].x);
        High=std::max(High,p[k].x);
    }
};

static Stats Run(bool aero,float wet)
{
    Frame f;
    f.Aerodynamics=aero;
    f.Gust=f.HemGust=.55f;
    Cloth cape;
    cape.Fit(112.f,83.f,wet);
    cape.Advance(f,true);
    Stats sample;
    for (int i=0;i<1080;++i)
    {
        f.Wind=i<540 ? Point{-780,135,0} : i<900 ? Point{1190,-210,0} : Point{-640,410,0};
        cape.Advance(f);
        if (i>=270) sample.Observe(cape,i>=540);
    }
    std::printf("aero=%d wet=%.1f hem travel %.3f cm bend range %.3f cm reversed edges %d\n",
        int(aero),wet,sample.High-sample.Low,sample.HingeHigh-sample.HingeLow,sample.Folds);
    return sample;
}
}

int main()
{
    using namespace ExplorerDrape;
    Tunic shirt;
    shirt.Clear();
    for (int i=-24;i<=24;++i)
    {
        for (int j=-78;j<=3;++j)
            shirt.Include(j<-55 ? -34.f : -17.f,float(i),float(j),j>=-15);
        shirt.Include(10.f,float(i),3.f,true);
    }
    shirt.Finish();
    assert(shirt.Outward(0,0,1,0,1,1) >= 2.99f);
    assert(shirt.Outward(0,0,6,0,1,1)==0.f);
    assert(shirt.Outward(11,0,-4,1,0,1)==0.f);
    assert(shirt.Outward(-14,0,-4,-1,0,1)>=3.99f);
    assert(shirt.Behind(0,-68,1)<=-35);
    Frame f;
    f.Shirt=&shirt;
    f.Wind={1280,100,0};
    Cloth cape;
    cape.Fit(112.f,83.f,0.f);
    for (int i=0;i<360;++i)
    {
        cape.Advance(f,i==0);
        for (const auto& v:cape.Position) assert(v.x<=f.BackLimit(v.y,v.z)+.0001f);
    }
    const auto original=Run(false,0.f), dry=Run(true,0.f), wet=Run(true,1.f);
    std::fflush(stdout);
    assert(dry.Folds==0 && wet.Folds==0);
    assert(dry.High-dry.Low>original.High-original.Low+1.f);
    assert(dry.HingeHigh-dry.HingeLow>original.HingeHigh-original.HingeLow+1.f);
    assert(dry.HingeHigh-dry.HingeLow>wet.HingeHigh-wet.HingeLow);
    std::puts("PASS moving folds, wet damping, reversal and one-sided shirt contact");
}
#endif
