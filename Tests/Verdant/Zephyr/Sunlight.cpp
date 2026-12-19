// Standalone geometry and movement controls for the daylight pass.
// Projection thresholds are engineering diagnostics. Check rendered film separately.
#include "Verdant/Zephyr/Blade.h"
#include "Verdant/Zephyr/Underlight.h"
#include "CoastGust.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Run the daylight controls with assertions
#endif

namespace Z=Verdant::Zephyr;
using Z::Kind;

static Z::Flake Source(Kind kind)
{
    Z::Flake f;
    f.Type=kind;
    f.Length=kind==Kind::Tuft ? .025 : kind==Kind::Dust ? .004 : .005;
    f.Tint=.5;
    f.PhaseRad=.84;
    f.P=f.Anchor={2.,0.,kind==Kind::Tuft ? .84 : 1.42};
    f.Life=5.;
    f.SunAccess=.91;
    if (kind==Kind::Tuft) f.Velocity.Z=.35;
    return f;
}

static void Relief(Kind kind)
{
    const Z::Sunbeam dim{{.8,0.,.6},0.},lit{{.8,0.,.6},1.};
    unsigned readable[3]{};
    double bright=0.,shade=0.;
    auto f=Source(kind);
    f.P.Z=1.58;
    // Observe every orientation from actual standing height. Verify the
    // light response never moves or enlarges a vertex.
    for (int n=0;n<96;++n)
    {
        f.Age=double(n)/24.;
        f.Angle=Z::Tau*n/96.;
        const auto a=Z::Blade(f,1.,dim),b=Z::Blade(f,1.,lit);
        for (int i=0;i<=Z::Rim;++i)
        {
            assert((a[i].Point-b[i].Point).Squared()==0.);
            assert(std::abs(b[i].Normal.Squared()-1.)<1.e-8);
            assert((b[i].Point-f.P).Squared()<f.Length*f.Length);
            assert(b[i].RGB.X<=1. && b[i].RGB.Y<=1. && b[i].RGB.Z<=1.);
            shade+=a[i].RGB.Squared();
            bright+=b[i].RGB.Squared();
            if (i) assert((b[i].Point-b[0].Point).Cross(b[i%Z::Rim+1].Point-b[0].Point).Squared()>1.e-21);
        }
        for (int j=0;j<3;++j)
        {
            const Z::V eye{1.-j,0.,1.65};
            const Z::Framing lens{eye,{1.,0.,0.},{0.,1.,0.},{0.,0.,1.},1.};
            readable[j]+=lens.Contains(b);
        }
    }
    std::printf("kind=%d onePixelAt1m=%u/96 2m=%u/96 3m=%u/96 vertexRGBenergyRatio=%.3f\n",
                int(kind),readable[0],readable[1],readable[2],bright/shade);
    assert(bright>shade && readable[0]==96 && readable[1]>=70);
}

static void Flight(Kind kind)
{
    auto calm=Source(kind),moving=calm,lee=calm;
    lee.Shelter=.9;
    double high=moving.P.Z,lateral=0.;
    for (int n=0;n<72;++n)
    {
        const auto front=Coast::Air(float(moving.P.X),float(moving.P.Y),float(n)/24.f);
        const Z::Breeze wind{{4.,0.,0.},front.Front};
        Z::Move(moving,wind,1./24.);
        Z::Move(lee,wind,1./24.);
        Z::Move(calm,{},1./24.);
        assert(calm.P.X==calm.Anchor.X && calm.P.Y==calm.Anchor.Y);
        high=std::max(high,moving.P.Z);
        lateral=std::max(lateral,std::abs(moving.P.Y-moving.Anchor.Y));
    }
    assert(moving.P.X>lee.P.X && lee.P.X>calm.P.X && lateral>.01);
    if (kind==Kind::Tuft) assert(high>1.1 && high>calm.P.Z);
    std::printf("kind=%d downwind=%.3fm lee=%.3fm lateral=%.3fm highest=%.3fm\n",
                int(kind),moving.P.X-moving.Anchor.X,lee.P.X-lee.Anchor.X,lateral,high);
}

static void Gale()
{
    constexpr unsigned samples=1024;
    for (auto kind:{Kind::Tuft,Kind::Pollen,Kind::Dust,Kind::Grit})
    {
        Z::Patch patch{.12,.86,.72,.41,17.,.22,.18,24.};
        if (kind==Kind::Dust) {patch.Shade=.52;patch.Meadow=.06;}
        if (kind==Kind::Grit) {patch.Bedrock=.75;patch.Exposure=.82;}
        const auto count=[&](double speed,double shelter,double rain=0.)
        {
            patch.Shelter=shelter;
            const Z::Breeze air{{speed,0.,0.},.82,rain,0.};
            unsigned admitted=0;
            for (unsigned i=0;i<samples;++i)
            {
                const auto result=Z::Activity(patch,air,true,false,kind==Kind::Tuft ? .68 : .23,(i+.5)/samples);
                if (result) { assert(*result==kind); ++admitted; }
            }
            return admitted;
        };
        const unsigned edge=count(12.,0.),mid=count(15.,0.),storm=count(18.,0.);
        const unsigned shoulder=count(std::sqrt(40.)*2.1,0.);
        const unsigned lee=count(18.,.5);
        assert(edge==samples && mid==samples/2 && storm==0 && lee==samples);
        assert(shoulder<edge && shoulder>mid && count(17.,0.)<mid);
        assert(count(12.001,0.)==edge && count(15./.64,.5)==mid);
        assert(!count(70.,1.) && !count(.6,.8) && !count(13.,.3,.5));
        std::printf("kind=%d admitted/1024 exposed 12=%u front=%u 15=%u 18=%u sheltered18=%u\n",
                    int(kind),edge,shoulder,mid,storm,lee);
    }
    auto existing=Source(Kind::Tuft);
    Z::Move(existing,{{24.,0.,0.},.83},1./24.);
    assert(existing.Active() && existing.P.X>existing.Anchor.X);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
#ifdef _MSC_VER
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0,_WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    Gale();
    static_assert(Z::Pool::Budget==24 && Z::Rim==16 && Z::Stride==17);
    for (auto kind:{Kind::Dust,Kind::Pollen,Kind::Tuft})
    {
        Relief(kind);
        Flight(kind);
    }
    Z::Patch verge{.12,.86,.72,.41,17.,.22,.18,24.};
    const Z::Breeze breeze{{3.,0.,0.},.58};
    assert(Z::Activity(verge,breeze,true,false,.6)==Kind::Tuft);
    assert(Z::Activity(verge,breeze,true,false,.3)==Kind::Pollen);
    assert(!Z::Activity(verge,breeze,false,false,.3));
    assert(!Z::Activity(verge,{},true,false,.6));
    assert(!Z::Activity(verge,{{3.,0.,0.},.58,.8,.87},true,false,.6));
    verge.Shade=.4;
    verge.Sun=.45;
    assert(Z::Activity(verge,breeze,true,false,.3)==Kind::Pollen);
    verge.Shade=.52;
    verge.Meadow=.06;
    assert(Z::Activity(verge,breeze,true,false,.3)==Kind::Dust);
    assert(!Z::Activity(verge,{{3.,0.,0.},.58,0.,.1},true,false,.3));
    verge.Sun=.14;
    assert(!Z::Activity(verge,breeze,true,false,.3));
    std::puts("PASS daylight controls");
}
