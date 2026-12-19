#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// Closed circular contact in signed right-triangle coordinates. Shared by
// the fitted bank reader and the one-metre province terrain.
namespace Terra::Contacts
{
struct Bounds {double Lo,Hi;};
struct Clip
{
    double A,B,H,R;
    struct Point {double U,V;};
    std::array<Point,7> Corners; // closest and two endpoints per edge
    int Count=0;

    bool Inside(double u,double v) const {return u>=0. && v>=0. && u+v<=H;}
    void Edge(double l,double m,double dx,double dy)
    {
        const double n=dx*dx+dy*dy,cross=(A-l)*dy-(B-m)*dx;
        const double room=R*R-cross*cross/n;
        if (room< -1.e-12) return;
        const double z=((A-l)*dx+(B-m)*dy)/n,delta=std::sqrt(std::max(0.,room)/n);
        const double begin=std::max(0.,z-delta),end=std::min(H,z+delta);
        if (begin<=end)
        {
            Corners[Count++]={l+begin*dx,m+begin*dy};
            Corners[Count++]={l+end*dx,m+end*dy};
        }
    }
    // Extrema of any affine field on the clipped triangle. Each field
    // needs its own two circular supports, including the tilted residual.
    Bounds Range(double p,double q,double s) const
    {
        Bounds result{1.e30,-1.e30};
        const double dx=q-p,dy=s-p;
        const auto sample=[&](double u,double v){
            const double z=p+(u*dx+v*dy)/H;
            result.Lo=std::min(result.Lo,z);
            result.Hi=std::max(result.Hi,z);
        };
        for (int k=0;k<Count;++k) sample(Corners[k].U,Corners[k].V);
        const double g=std::hypot(dx,dy);
        if (g>0.) for (double sign:{-1.,1.})
        {
            const double u=A+R*sign*dx/g,v=B+R*sign*dy/g;
            if (Inside(u,v)) sample(u,v);
        }
        return result;
    }
};
}
