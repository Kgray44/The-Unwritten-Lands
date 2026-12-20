#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// Offsets in metres. The visible planks and the immersed sections share
// these lines. No water, phase, or player position is stored in the mesh.
namespace Driftwood
{
constexpr int Stations=6, Contacts=Stations*2;
constexpr double HalfLength=2.34, Interval=2.*HalfLength/Stations;
struct Section
{
    double x, rocker, rim, beam;
    explicit Section(double along=0.) : x(along)
    {
        const double t=std::min(1.,std::abs(x)/HalfLength),q=t*t,u=q*q;
        rocker=.020*q+.075*u+.31*u*u;
        rim=.42+.21*u;
        beam=(.0045+.46*(1.-std::pow(t,2.55)))*.98954;
    }
    double rise() const { return rim-rocker; }
    double fraction(double height) const { return std::clamp((height-rocker)/rise(),0.,1.); }
    static double breadth(double h)
    {
        const double v=1.-h;
        return std::sqrt(std::max(0.,1.-v*v*v));
    }
    double width(double height) const { return beam*breadth(fraction(height)); }
    double z(double h) const { return rocker+rise()*h; }
};

// Integrate the half-section from keel to an arbitrary waterline. Area
// and first moment use the same piecewise linear ordinates and analytic
// partial intervals. Subtracting two primitives clips at a submerged bed.
struct Primitive
{
    double area=0., first=0.;
    Primitive band(double at,double dz,double a,double b) const
    {
        const double sum=dz*(a+b)*.5;
        return {area+sum,first+at*sum+dz*dz*(a+2.*b)/6.};
    }
};
struct Offsets
{
    static constexpr int N=128;
    Primitive integrals[N+1]{};
    double widths[N+1]{};
    Offsets()
    {
        for (int i=1;i<=N;++i)
        {
            widths[i]=Section::breadth(double(i)/N);
            integrals[i]=integrals[i-1].band(double(i-1)/N,1./N,widths[i-1],widths[i]);
        }
    }
    Primitive integral(double h) const
    {
        const int i=std::min(N-1,int(h*N));
        const double f=h*N-i;
        return integrals[i].band(double(i)/N,f/N,widths[i],widths[i]+(widths[i+1]-widths[i])*f);
    }
};
inline Primitive wet(double fraction)
{
    static const Offsets table;
    return table.integral(fraction);
}

constexpr int Slices=4;
constexpr double SliceLength=Interval/Slices;
inline const Section& lines(int i,int j)
{
    // Compute each curved ordinate once, not once per moving vessel.
    static const auto sections=[] {
        std::array<Section,Stations*Slices> result;
        for (int k=0;k<Stations*Slices;++k)
            result[k]=Section(((k+.5)-Stations*Slices*.5)*SliceLength);
        return result;
    }();
    return sections[(i/2)*Slices+j];
}
}
