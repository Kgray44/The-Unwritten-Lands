#pragma once
#include "Mosaic.h"

namespace Mosaic
{
// Narrow mineral ribs. Local X follows the contour, Y runs up the face.
// All values in island metres, with no change to the walker's floor.
struct Parting
{
    double RiseX=0.,RiseY=0.,Width=0.,Height=0.;
};

template<typename Height>
inline Parting Bedding(const Coast::Field& f,int i,int j,double x,double y,const Height& bed)
{
    const double z=bed(x,y);
    if (!(z>2.)) return {};
    constexpr double probe=.25;
    const double a=(bed(x+probe,y)-z)/probe,b=(bed(x,y+probe)-z)/probe;
    const double grade=std::hypot(a,b);
    if (!(grade>.71 && grade<5.5)) return {};
    const auto exposure=Coast::LandformAt(f,x,y,z);
    const double weathering=Ramp(-.49,.31,f.Noise(x,y,19.,981));
    if (Unit(f.Seed,i,j,982)>.35+.42*weathering+.23*exposure.Cliff) return {};
    const double inverse=1./std::hypot(1.,grade);
    const double width=.72+Unit(f.Seed,i,j,983)*.64;
    const double height=.71+Unit(f.Seed,i,j,984)*.58;
    const double along=1.61*width,up=.96*height*inverse;
    for (int v=-1;v<=1;++v)
    for (int u=-1;u<=1;++u)
    {
        if (!u && !v) continue;
        const double dx=(b*u*along+a*v*up)/grade;
        const double dy=(-a*u*along+b*v*up)/grade;
        const double h=bed(x+dx,y+dy);
        // Reject unsupported spans and ridgelines. Lips bury into this
        // plane by at least 6 cm. Test residual in normal distance.
        if (!std::isfinite(h) || h<=.55 || std::abs((h-z-a*dx-b*dy)*inverse)>.043) return {};
    }
    return {a,b,width,height};
}
}
