#pragma once
#include "Mosaic.h"

namespace Mosaic
{
// Metres, relative to mean water. A small berm of broken shell and timber
// on sand, rounded shingle along the lower swash mark and rockier toes.
// The two strands can converge on a steep coast or part in a shallow bay.
// Never follow the current wave or write to the bed.
struct Deposit
{
    double X=0.,Y=0.,Z=0.,RiseX=0.,RiseY=0.,Scale=0.,Yaw=0.;
    bool Wood=false;
    bool operator==(const Deposit&) const=default;
};

// A presentation choice inside the already tested footprint. The three
// stones of a fan draw without replacement. An end swap keeps the same
// tangent plane and corners even on a very narrow sand shelf.
struct BeachForm
{
    int Variant;
    double LongScale,WideScale;
    bool Reverse;
    bool operator==(const BeachForm&) const=default;
};
inline BeachForm Form(U32 seed,int ray,int slot)
{
    const auto pick=[&](int key){return Unit(seed,ray,slot,key);};
    const int first=int(3.999*Unit(seed,ray,0,1084));
    const int stride=Unit(seed,ray,0,1085)<.5 ? 1 : 3;
    return {(first+slot*stride)&3,.62+.38*pick(1086),.72+.28*pick(1087),pick(1088)<.5};
}

template<typename Height>
inline Deposit Rest(const Coast::Field& f,int ray,int slot,double x,double y,bool wood,const Height& bed)
{
    const double z=bed(x,y);
    if (!(z>.12 && z<1.76) || Coast::PathCover(x,y)<.87) return {};
    const auto shore=Coast::LandformAt(f,x,y,z);
    if (wood && (z<.56 || shore.Sand<.51)) return {};
    if (!wood && (z>1.13 || shore.Cliff>.85)) return {};
    const double a=(bed(x+.28,y)-z)/.28,b=(bed(x,y+.28)-z)/.28;
    const double grade=std::hypot(a,b);
    if (!(grade>.005 && grade<(wood ? .24 : .42))) return {};
    const double scale=(wood ? .71 : .61)+.55*Unit(f.Seed,ray,slot,953);
    const double yaw=std::atan2(a,-b)+(Unit(f.Seed,ray,slot,954)-.5)*(wood ? .5 : 1.3);
    const double c=std::cos(yaw),s=std::sin(yaw);
    // Check the turned footprint, including the fork and the shells.
    const double length=scale*(wood ? .84 : .41),width=scale*(wood ? .39 : .41);
    const double along=(a*c+b*s)*length,across=(-a*s+b*c)*width;
    for (int i=-1;i<=1;++i)
    for (int j=-1;j<=1;++j)
    {
        if (!i && !j) continue;
        const double u=x+i*length*c-j*width*s,v=y+i*length*s+j*width*c;
        const double h=bed(u,v);
        if (!(h>.05 && std::abs(h-z-i*along-j*across)<(wood ? .009 : .013))) return {};
    }
    return {x,y,z,a,b,scale,yaw,wood};
}

template<typename Height>
inline std::array<Deposit,4> Drift(const Coast::Field& f,int ray,const Height& bed)
{
    std::array<Deposit,4> sites{};
    if (!(f.Radius>=256. && f.Radius<=1024.) || ray<0 || ray>=384) return sites;
    const auto r=[&](int k){return Unit(f.Seed,ray,0,k);};
    const double angle=(ray+r(951))*(6.283185307179586/384.);
    const double x=std::cos(angle),y=std::sin(angle);
    double d=.91*f.Radius;
    while (d>40. && bed(x*d,y*d)<0.) d-=5.;
    if (d<=40.) return sites;
    // Return to the last wet interval. A five-metre step can skip the
    // entire low band on a steep beach. Use sub-metre samples from here.
    d+=5.;
    const double u=x*d,v=y*d;
    const auto exposure=Coast::LandformV3::ExposureAt(f,u*512/f.Radius,v*512/f.Radius);
    const double pocket=Ramp(-.44,.48,f.Noise(u,v,14.,1041));
    // Broad sandy slopes sort small stones into low, receding arcs.
    // Separate that lower wash from the woody storm berm. Use a fixed
    // cross-section, so neither the live tide nor the observer matters.
    const double runup=(bed(u-3.*x,v-3.*y)-bed(u,v))/3.;
    const double sand=(1.-exposure.Rock)*Ramp(.018,.05,runup)*(1.-Ramp(.105,.19,runup));
    const double hollow=sand*(1.-pocket);
    const double lower=Mix(.22+.24*pocket+.21*r(1042),
        .31+.094*f.Noise(u,v,5.4,1054)+.035*r(1042),hollow);
    const double upper=.69+.41*pocket+.32*r(952);
    const bool stones=r(1043)<.13+.37*exposure.Rock+.57*pocket+.48*hollow;
    bool shingle=!stones,wrack=r(1044)>.53+.42*pocket;
    for (int j=0;j<70 && (!shingle || !wrack);++j,d-=.48)
    {
        const double h=bed(x*d,y*d);
        if (!(h>=lower)) continue;
        if (!shingle)
        {
            shingle=true;
            if (h<lower+.23)
            {
                // Keep each small fan in its own angular sector. At a
                // narrow inlet adjacent rays can be under a metre apart.
                const double width=d*(6.283185307179586/384.);
                const int n=std::min(width<1.46 ? 1 : width<2.18 ? 2 : 3,
                    1+int(2.99*std::max(pocket,hollow)));
                const double step=std::min(.87,width/n);
                const double center=(.5-r(951))*std::min(width,step*n);
                const double side=r(1045)<.5 ? -1. : 1.;
                for (int k=0;k<n;++k)
                {
                    // Follow the actual contour at the toe. Keep gaps
                    // between the clusters and fray the ends of the arc.
                    const double t=center+((k-.5*(n-1))*side+.126*(r(1046+k)-.5))*step;
                    const double s=(r(1050+k)-.5)*(.93-.61*hollow)+.13*k*k*hollow;
                    sites[1+k]=Rest(f,ray,k+1,x*(d+s)-y*t,y*(d+s)+x*t,false,bed);
                }
            }
        }
        if (!wrack && h>=upper)
        {
            wrack=true;
            if (h<upper+.17) sites[0]=Rest(f,ray,0,x*d,y*d,true,bed);
        }
    }
    return sites;
}
}
