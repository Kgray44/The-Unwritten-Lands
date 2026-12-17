// Standalone C++20, /O2 /W4 /WX /fp:precise. Given the same fwidth, compare
// Tools/NeedleSprays.py SURFACE (including ForestDetail.py FIR's bark) at
// 44029fa with two zero-weight branches. No derivative, GPU or timing claims.
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace
{
using U32 = std::uint32_t;
using RGB = std::array<float,3>;
struct UV { float x,y; };
struct Input
{
    float u,t,variation;
    RGB restCm,tint,palette;
    float width,density,transmission,contrast;
};
struct Output
{
    // BaseColor, BackScatter, FiberNormal, CanopyCoverage.
    std::array<float,10> channels{};
    bool skipped=false;
    bool kept() const { return channels[9]>=.5f; } // Needles.py
};

void require(bool test,const char* reason)
{
    if (!test) { std::fprintf(stderr,"FAIL %s\n",reason); std::exit(1); }
}
float sat(float x) { return std::clamp(x,0.f,1.f); }
float frac(float x) { return x-std::floor(x); }
float mix(float a,float b,float t) { return a+t*(b-a); }
float smooth(float a,float b,float x)
{
    const float t=sat((x-a)/(b-a));
    return t*t*(3.f-2.f*t);
}
float fineWeight(UV f) { return sat(1.68f-83.f*(f.x+.24f*f.y)); }
float groupWeight(UV f) { return sat(1.52f-15.f*(f.x+1.3f*f.y)); }
float sharpWeight(UV f) { return 1.f-smooth(.21f,.88f,f.x*27.f+f.y*8.f); }

float corner(int x,int y)
{
    U32 h=((U32(x)&15u)*0x8da6b343u)^(U32(y)*0xd8163841u)^0x71c59a0du;
    h=(h^(h>>16))*0x7feb352du;
    h=(h^(h>>15))*0x846ca68bu;
    return float(h>>8)/16777216.f;
}

Output surface(const Input& p,UV f,bool trial)
{
    const float growth=std::sin(p.restCm[0]*.01f*2.37f+p.restCm[1]*.01f*(-3.91f)
                                +p.restCm[2]*.01f*2.68f+p.variation*6.28f);
    const float u=p.u,t=p.t;
    const bool needle=p.palette[1]>p.palette[0];
    const auto finish=[&](bool skipped,float coverage,float shade,RGB dye,float stem,float nx,float ny)
    {
        Output out;
        out.skipped=skipped;
        constexpr RGB scatter{.58f,.54f,.34f};
        for (size_t i=0;i<3;++i)
        {
            const float light=p.tint[i]*(.86f+.27f*p.variation);
            const float color=p.palette[i]*shade*dye[i]*light;
            out.channels[i]=sat(color);
            if (needle) out.channels[i+3]=sat(color*scatter[i]*sat(p.transmission)*(1.f-sat(stem)));
        }
        const float inv=1.f/std::sqrt(nx*nx+ny*ny+1.f);
        out.channels[6]=nx*inv;
        out.channels[7]=ny*inv;
        out.channels[8]=inv;
        out.channels[9]=coverage;
        return out;
    };

    if (needle)
    {
        const float x=u-.5f,r=std::abs(x);
        const float fine=fineWeight(f),group=groupWeight(f);
        const float envelope=sat(4.f*t*(1.f-t)),width=std::clamp(p.width,.6f,1.5f);
        const float axis=sat(1.18f-56.f*r);
        if (trial && fine==0.f && group==0.f)
        {
            const float tip=(.030f+envelope*(.240f+.033f*growth))*width-r;
            const float coverage=sat(.5f+std::max(axis-.29f,std::min(4.3f*tip,.19f)));
            return finish(true,coverage,.70f+.17f*t+.11f*growth,{.77f,.90f,.86f},0.f,.23f*x,0.f);
        }

        const float seed=p.variation+.43f*(x>=0.f ? 1.f : 0.f);
        const float pitch=t*(7.8f+1.7f*p.variation)-r*(4.3f+2.2f*t)+.35f*growth+seed;
        const float sx=frac(std::floor(pitch)*.618034f+seed*3.2f);
        const float sy=frac(std::floor(pitch)*.291221f+seed*7.61f);
        const float cross=frac(pitch)-.5f+.18f*(sx-.5f),d=std::abs(cross);
        const float reach=.030f+envelope*(.240f+.17f*(sy-.5f)*group+.033f*growth);
        const float tip=reach*width-r;
        const float tuft=std::min(4.3f*tip-d*.59f,.40f+.15f*(sx-.5f)-.47f*r-d);
        const float edge=mix(4.3f*tip,tuft,group);
        const float strand=std::abs(frac(r*(39.f+11.f*sy)-d*(1.64f+.8f*sx)+seed)-.5f);
        const float rib=sat(1.15f-16.f*d);
        const float gap=p.density+.072f-.42f*d+.16f*rib-strand;
        const float coverage=sat(.5f+std::max(axis-.29f,std::min(edge,mix(.19f,gap,fine))));
        const float grain=group*(.32f*(sy-.5f)-.26f*d)+fine*(.27f-1.02f*strand);
        const float stem=(axis+.41f*rib)*group;
        const RGB dye{mix(.77f,1.f,sat(stem)),mix(.90f,.45f,sat(stem)),mix(.86f,.26f,sat(stem))};
        return finish(false,coverage,.70f+.17f*t+.11f*growth+grain,dye,stem,.23f*x,.61f*cross*group);
    }

    const float sharp=sharpWeight(f);
    if (trial && sharp==0.f)
        return finish(true,1.f,1.f,{.73f,.79f,.78f},0.f,0.f,0.f);

    const float a=u*16.f+.42f*growth,b=t*3.9f+(.53f*growth+p.variation*13.f);
    const int i=int(std::floor(a)),j=int(std::floor(b));
    const float wx=smooth(0.f,1.f,frac(a)),wy=smooth(0.f,1.f,frac(b));
    const float plate=mix(mix(corner(i,j),corner(i+1,j),wx),
                          mix(corner(i,j+1),corner(i+1,j+1),wx),wy);
    const float ridge=frac(u*27.f+1.47f*plate+.29f*std::sin(t*17.f+growth*2.f)+.31f*growth)-.5f;
    const float split=frac(t*8.1f+plate*1.21f+.24f*growth)-.5f;
    const float cut=1.f-smooth(.024f,.158f,std::abs(ridge));
    const float shelf=(1.f-smooth(.012f,.09f,std::abs(split)))*smooth(.28f,.64f,plate);
    const float pores=std::abs(frac(ridge*3.f+split*.38f)-.5f)-.25f;
    const float relief=sharp*sat(p.contrast);
    const float value=1.f+relief*(.13f-.58f*cut-.35f*shelf+.52f*pores*sharp+.49f*(plate-.5f));
    const float silver=smooth(.49f,.89f,plate+.13f*growth)*sharp;
    const RGB dye{mix(.73f,.94f,silver),mix(.79f,1.14f,silver),mix(.78f,1.22f,silver)};
    return finish(false,1.f,value,dye,0.f,-ridge*(1.f-smooth(.04f,.23f,std::abs(ridge)))*3.6f*relief,
                  .25f*shelf*relief);
}

#ifdef CHECK_GENERATED
#include "Vectors.h"
#include "Surface.inl"
#endif

struct Counts
{
    int cases=0,skips=0,skipKept=0,zeroSigns=0,nearTilt=0,farTilt=0,clipTies=0;
    int fineOnly=0,groupOnly=0;

    void check(const Input& p,UV f)
    {
        ++cases;
        const Output ref=surface(p,f,false),test=surface(p,f,true);
#ifdef CHECK_GENERATED
        compareBodies(p,f,ref);
#endif
        require(ref.kept()==test.kept(),"opacity decision");
        for (size_t i=0;i<ref.channels.size();++i)
        {
            const float a=ref.channels[i],b=test.channels[i];
            if (!std::isfinite(a) || a!=b)
            {
                std::fprintf(stderr,"FAIL case=%d channel=%zu fwidth=(%.9g,%.9g) ref=%.9g test=%.9g\n",
                             cases,i,f.x,f.y,a,b);
                std::exit(1);
            }
            zeroSigns+=int(a==0.f && std::signbit(a)!=std::signbit(b));
        }
        const bool needle=p.palette[1]>p.palette[0];
        const bool fine=fineWeight(f)>0.f,group=groupWeight(f)>0.f;
        require(!ref.skipped && test.skipped==(needle ? !fine && !group : sharpWeight(f)==0.f),"branch selection");
        fineOnly+=int(needle && fine && !group);
        groupOnly+=int(needle && group && !fine);
        const bool tilt=test.channels[6]!=0.f || test.channels[7]!=0.f;
        if (test.skipped)
        {
            ++skips;
            skipKept+=int(test.kept());
            farTilt+=int(tilt);
            clipTies+=int(test.channels[9]==.5f);
            if (!needle) require(!tilt && test.channels[8]==1.f,"flat bark");
        }
        else nearTilt+=int(tilt);
    }
    void report(const char* label) const
    {
        require(skips>0 && skips<cases && nearTilt>0,"both paths and retained detail");
        std::printf("%s samples=%d skipped=%d skip_kept=%d skip_clipped=%d skip_ties=%d "
                    "fine_only=%d group_only=%d signed_zero_channels=%d\n",
                    label,cases,skips,skipKept,skips-skipKept,clipTies,fineOnly,groupOnly,zeroSigns);
    }
};

// Locate an actual FP32 positive/zero pair. Smoothstep can round to one
// before its nominal endpoint. Probe adjacent floats on both UV axes.
float boundary(float (*weight)(UV),bool vertical)
{
    const auto probe=[&](float v) { return weight(vertical ? UV{0.f,v} : UV{v,0.f}); };
    U32 lo=0,hi=std::bit_cast<U32>(1.f);
    while (hi-lo>1u)
    {
        const U32 mid=lo+(hi-lo)/2u;
        if (probe(std::bit_cast<float>(mid))>0.f) lo=mid;
        else hi=mid;
    }
    const float v=std::bit_cast<float>(hi);
    require(probe(std::nextafter(v,0.f))>0.f && probe(v)==0.f,"fade transition");
    return v;
}
}

int main()
{
    Counts needles,bark;
    U32 state=1166u;
    const auto unit=[&]() { state=1664525u*state+1013904223u; return float(state>>8)/16777216.f; };
    const auto both=[&](Input p,UV f)
    {
        p.palette={.17f,.53f,.32f};
        needles.check(p,f);
        p.palette={.46f,.31f,.19f};
        bark.check(p,f);
    };
    for (int i=0;i<65536;++i)
    {
        const float scale=(i%3==0 ? .002f : i%3==1 ? .041f : .16f);
        const UV dx{unit()*scale,-unit()*scale},dy{-unit()*scale,unit()*scale};
        const UV f{std::abs(dx.x)+std::abs(dy.x),std::abs(dx.y)+std::abs(dy.y)};
        const Input p{unit(),unit(),unit(),
                      {unit()*102400.f-51200.f,unit()*102400.f-51200.f,unit()*8400.f},
                      {.45f+unit(),.53f+unit(),.61f+unit()},{},
                      .35f+unit()*1.5f,unit(),unit()*1.4f-.2f,unit()*1.4f-.2f};
        both(p,f);
    }
    const float edge=.5f-(.030f+.240f);
    for (const auto weight : {fineWeight,groupWeight,sharpWeight})
    for (bool vertical : {false,true})
    {
        const float v=boundary(weight,vertical);
        for (float width : {.5f,1.f,1.7f})
        for (float u : {0.f,std::nextafter(edge,0.f),edge,std::nextafter(edge,1.f),.5f,1.f})
        for (float t : {0.f,.5f,1.f})
        for (float step : {std::nextafter(v,0.f),v,std::nextafter(v,1.f)})
            both({u,t,0.f,{},{.71f,1.23f,.82f},{},width,.465f,.57f,.85f},
                 vertical ? UV{0.f,step} : UV{step,0.f});
    }
    require(needles.fineOnly && needles.groupOnly && needles.farTilt && needles.clipTies &&
            needles.skipKept>0 && needles.skipKept<needles.skips,"needle coverage and independent fades");
    require(bark.skips==bark.skipKept && !bark.farTilt,"opaque bark");
    needles.report("needles");
    bark.report("bark");
    std::puts("PASS 10 finite FP32 channels and clip decisions matched numerically");
}
