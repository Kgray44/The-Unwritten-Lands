#pragma once

#include "CoastField.h"
#include <array>

namespace Coast
{
struct RillPoint
{
    double X,Y,Z,Along;
};
inline constexpr int BendCapacity=512;

namespace Bends
{
inline RillPoint Sample(const RillPoint* path,int count,int& cursor,double at)
{
    while (cursor+2<count && path[cursor+1].Along<at) ++cursor;
    const auto& a=path[cursor];
    const auto& b=path[cursor+1];
    const double t=(at-a.Along)/(b.Along-a.Along);
    return {Mix(a.X,b.X,t),Mix(a.Y,b.Y,t),Mix(a.Z,b.Z,t),at};
}

// Repeated convex averages preserve strict downhill order. Endpoints and
// original station coordinates are fixed through every smoothing pass.
inline void Smooth(RillPoint* p,int count,int passes)
{
    for (int pass=0;pass<passes;++pass)
    {
        auto last=p[0];
        for (int i=1;i+1<count;++i)
        {
            const auto b=p[i];
            const auto& c=p[i+1];
            p[i]={.25*(last.X+2.*b.X+c.X),.25*(last.Y+2.*b.Y+c.Y),
                  .25*(last.Z+2.*b.Z+c.Z),b.Along};
            last=b;
        }
    }
}

inline bool Safe(const RillPoint* p,int count)
{
    for (int i=1;i<count;++i)
    {
        const auto& a=p[i-1];
        const auto& b=p[i];
        const double len=b.Along-a.Along;
        if (!(len>=1. && len<=2. && a.Z>b.Z)) return false;
        const double dx=(b.X-a.X)/len,dy=(b.Y-a.Y)/len;
        const double t=std::clamp(-a.X*dx-a.Y*dy,0.,len);
        // Protect the six-metre recovery zone plus the excavated banks.
        if (std::hypot(a.X+t*dx,a.Y+t*dy)<10.5) return false;
        if (i>1)
        {
            const auto& prev=p[i-2];
            const double dot=dx*(a.X-prev.X)+dy*(a.Y-prev.Y);
            if (dot<.935*(a.Along-prev.Along)) return false;
        }
        // Reject a folded channel before opposite banks can touch. With
        // edges at most two metres, this catches distant crossings too.
        for (int j=0;j<i && b.Along-p[j].Along>8.;++j)
        {
            const double x=b.X-p[j].X,y=b.Y-p[j].Y;
            if (x*x+y*y<36.) return false;
        }
    }
    return true;
}
}

// Metres in island space. Input Along is horizontal arc distance from zero.
// Caller supplies BendCapacity slots. A zero result leaves no usable course.
template<class Fit>
inline int FitCourse(const Field& field,const RillPoint* input,int count,RillPoint* output,const Fit& fit)
{
    if (!input || !output || count<2 || count>BendCapacity || input[0].Along!=0.) return 0;
    const double length=input[count-1].Along;
    if (!(length>=8. && length<=1.48*(BendCapacity-1))) return 0;
    for (int i=0;i<count;++i)
    {
        const auto& p=input[i];
        if (!std::isfinite(p.X) || !std::isfinite(p.Y) || !std::isfinite(p.Z)) return 0;
        if (i && !(p.Z<input[i-1].Z && p.Along>input[i-1].Along)) return 0;
    }

    const int n=1+int(std::ceil(length/1.48));
    const double pitch=length/(n-1);
    std::array<RillPoint,BendCapacity> centre,trial;
    // Both endpoints are fixed. Drain scores the outlet row too, so an
    // indeterminate final offset can reject an otherwise valid channel.
    std::array<double,BendCapacity> offsets{};
    int cursor=0;
    centre[0]=input[0];
    centre[n-1]=input[count-1];
    for (int i=1;i<n-1;++i)
        centre[i]=Bends::Sample(input,count,cursor,pitch*i);
    // Save the baseline before overwriting a caller's in-place output.
    struct XY { double X,Y; };
    std::array<XY,BendCapacity> original;
    for (int i=0;i<n;++i) original[i]={centre[i].X,centre[i].Y};
    Bends::Smooth(centre.data(),n,13);

    // Vary the length and reach of each outer bank independently. Smaller
    // features ride on these swings at unrelated spatial scales.
    const double orientation=Unit(field.Seed,0,0,191)<.5 ? -1. : 1.;
    auto reach=[&](int k)
    {
        return (k%2 ? orientation : -orientation)*(2.95+2.43*Unit(field.Seed,k,0,192));
    };
    int knot=0;
    double end=0.,begin=0.;
    for (int i=1;i<n-1;++i)
    {
        const double s=centre[i].Along;
        if (s>end)
        {
            begin=end;
            end+=13.+13.*Unit(field.Seed,++knot,0,193);
        }
        const double swing=Mix(reach(knot-1),reach(knot),Ramp(begin,end,s));
        const double bars=1.39*field.Noise(s,0.,7.6,194)+.56*field.Noise(s,0.,3.6,195);
        offsets[i]=(swing+bars)*Ramp(0.,13.,std::min(s,length-s));
    }

    if (!fit(centre.data(),offsets.data(),n)) return 0;

    // Ease the added displacement on tight turns. Retry with gentler
    // offsets if the resulting banks overlap or approach the landing.
    for (double gain : {1.,.68,.4})
    {
        trial[0]=centre[0];
        trial[n-1]=centre[n-1];
        for (int i=1;i<n-1;++i)
        {
            const auto& a=centre[std::max(0,i-5)];
            const auto& b=centre[std::min(n-1,i+5)];
            const double dx=b.X-a.X,dy=b.Y-a.Y,d=std::hypot(dx,dy);
            const double bend=gain*offsets[i]*Ramp(.62,.96,d/(b.Along-a.Along))/std::max(d,.001);
            trial[i]=centre[i];
            trial[i].X-=dy*bend;
            trial[i].Y+=dx*bend;
        }
        Bends::Smooth(trial.data(),n,3);
        bool viable=true;
        for (int i=1;i<n;++i)
        {
            auto& b=trial[i];
            const auto& a=trial[i-1];
            const auto& ref=original[i];
            const double span=std::hypot(b.X-a.X,b.Y-a.Y);
            if (std::hypot(b.X-ref.X,b.Y-ref.Y)>6.35 || span<.05) { viable=false; break; }
            b.Along=a.Along+span;
        }
        if (!viable) continue;
        const double total=trial[n-1].Along;
        if (!(total>=6. && total<=1.85*(BendCapacity-1))) continue;
        const int m=std::min(BendCapacity,1+int(std::ceil(total/1.46)));
        cursor=0;
        output[0]=trial[0];
        for (int i=1;i<m;++i)
        {
            auto& b=output[i];
            const auto& a=output[i-1];
            b=i==m-1 ? trial[n-1] : Bends::Sample(trial.data(),n,cursor,total*i/(m-1));
            b.Along=a.Along+std::hypot(b.X-a.X,b.Y-a.Y);
        }
        if (Bends::Safe(output,m)) return m;
    }
    return 0;
}

inline int BendCourse(const Field& field,const RillPoint* input,int count,RillPoint* output)
{
    return FitCourse(field,input,count,output,[](const RillPoint*,double*,int){return true;});
}
}
