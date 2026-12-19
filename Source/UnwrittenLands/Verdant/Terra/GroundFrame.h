#pragma once
#include "../../CoastLandform.h"
#include <array>

// The same dry 4 m split, smoothed normals, +X tangent and green/blue
// tint difference as Island.cpp. Use on unmodified Windward rock only.
namespace Terra::Ground
{
struct Direction
{
    double X,Y,Z;
    Direction Unit() const
    {
        const double h=1./std::sqrt(X*X+Y*Y+Z*Z);
        return {X*h,Y*h,Z*h};
    }
};
struct Frame
{
    Direction Normal,Tangent;
    double GB,Z;
    double Strength() const
    {
        // Leave a guard cell on the fully rocky side of F4's thresholds.
        return (1.-Coast::Ramp(.765,.794,Normal.Z))*(1.-Coast::Ramp(.018,.024,GB));
    }
};
template<int X0,int Y0,int Cols,int Rows>
struct Grid
{
    static constexpr int Stride=Cols+1;
    std::array<Frame,Stride*(Rows+1)> Nodes{};
    template<class ReadDry>
    bool Load(const Coast::Field& field,const ReadDry& read,double minimum)
    {
        constexpr int w=Stride+2;
        std::array<double,w*(Rows+3)> z{};
        for (int j=-1;j<=Rows+1;++j)
        for (int i=-1;i<=Cols+1;++i)
        {
            if ((i<0 || i>Cols) && (j<0 || j>Rows)) continue;
            const double x=X0+4*i,y=Y0+4*j;
            auto& h=z[(j+1)*w+i+1];
            if (!read(x,y,h) || !(h>minimum) ||
                !(std::abs(h-Coast::TerrainHeight(field,7,x,y))<=.0001)) return false;
        }
        for (int j=0;j<=Rows;++j)
        for (int i=0;i<=Cols;++i)
        {
            const int k=(j+1)*w+i+1;
            const double x=X0+4*i,y=Y0+4*j;
            const double dx=(z[k+1]-z[k-1])*.125,dy=(z[k+w]-z[k-w])*.125;
            const auto n=Direction{-dx,-dy,1.}.Unit();
            const auto shore=Coast::LandformAt(field,x,y,z[k]);
            const double rock=std::max(Coast::Ramp(.06,.23,1.-n.Z),shore.Rock);
            const double moisture=field.Noise(x,y,52.,12)*.5+.5;
            auto pack=[&](double sand,double dry,double damp,double stone)
            {
                const double turf=Coast::Mix(dry,damp,moisture);
                const double base=Coast::Mix(sand,turf,Coast::Ramp(1.,4.,z[k]));
                return std::round(255.*Coast::Mix(base,stone,rock))/255.;
            };
            const double gb=pack(.29,.185,.106,.115)-pack(.165,.066,.038,.10);
            Nodes[i+j*Stride]={n,Direction{1.,0.,dx}.Unit(),gb,z[k]};
        }
        return true;
    }
    Frame At(double x,double y) const
    {
        x=(x-X0)*.25; y=(y-Y0)*.25;
        const int i=std::min(Cols-1,int(x)),j=std::min(Rows-1,int(y)),k=i+j*Stride;
        const double u=x-i,v=y-j;
        const auto& a=Nodes[k+(u+v>1.?Stride+1:0)];
        const auto& b=Nodes[k+1];
        const auto& c=Nodes[k+Stride];
        const double wa=std::abs(1.-u-v),wb=std::min(u,1.-v),wc=std::min(v,1.-u);
        auto mix=[&](Direction r,Direction s,Direction t)
        {
            return Direction{wa*r.X+wb*s.X+wc*t.X,wa*r.Y+wb*s.Y+wc*t.Y,wa*r.Z+wb*s.Z+wc*t.Z}.Unit();
        };
        return {mix(a.Normal,b.Normal,c.Normal),mix(a.Tangent,b.Tangent,c.Tangent),
                wa*a.GB+wb*b.GB+wc*c.GB,wa*a.Z+wb*b.Z+wc*c.Z};
    }
};

// An opaque triangle intersects the floor between vertices. Give the
// whole terminal triangle the stock shader basis, not just its buried tip.
template<class Points>
void Feather(Points& points,int width)
{
    for (int i=width;i<int(points.size())-width;++i)
    {
        auto& p=points[i];
        if (p.Coverage<=0.f)
        {
            p.R=.13f; p.G=.115f; p.B=.10f;
            continue;
        }
        const double depth=std::min({points[i-1].Offset,points[i+1].Offset,
            points[i-width].Offset,points[i+width].Offset,
            points[i+width-1].Offset,points[i-width+1].Offset});
        const double t=Coast::Ramp(0.,.010,depth);
        p.Coverage*=float(t);
        p.R=float(Coast::Mix(.13,p.R,t));
        p.G=float(Coast::Mix(.115,p.G,t));
        p.B=float(Coast::Mix(.10,p.B,t));
    }
}
}
