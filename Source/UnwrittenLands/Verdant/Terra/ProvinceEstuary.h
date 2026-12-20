#pragma once
#include "ProvinceRelief.h"

namespace Terra::Province::Detail
{
// Sample the uncut landform on both sides of the same Chart mouth.
// The local shoreline normal can differ sharply from the radial normal.
// A shallow weaker bank yields over a longer run. An oblique approach
// concentrates the flow toward one shoulder, even on similar substrate.
inline bool Estuary(Network& network,const Relief& land)
{
    using Coast::Ramp;
    auto& line=network.Line[0];
    const auto& mouth=line[network.Mouth];
    const auto& map=land.Map;
    const auto axis=[&](double run){
        int i=network.Mouth;
        while (i>0 && mouth.AlongM-line[i].AlongM<run) --i;
        const double x=mouth.X-line[i].X,y=mouth.Y-line[i].Y;
        const double length=std::hypot(x,y);
        return Point{x/length,y/length};
    };
    const auto nearAxis=axis(55.),farAxis=axis(192.);
    const double gx=map.Coast(mouth.X-6.,mouth.Y)-map.Coast(mouth.X+6.,mouth.Y);
    const double gy=map.Coast(mouth.X,mouth.Y-6.)-map.Coast(mouth.X,mouth.Y+6.);
    const double normal=std::hypot(gx,gy);
    if (!(normal>.01)) return false;
    auto& f=network.Form;
    f.Revision=1;
    f.Obliquity=(nearAxis.X*gy-nearAxis.Y*gx)/normal;
    f.Turn=farAxis.X*nearAxis.Y-farAxis.Y*nearAxis.X;
    const double skew=std::clamp(.82*f.Obliquity-1.35*f.Turn,-1.,1.);
    for (int sign:{1,-1})
    {
        auto& bank=sign>0?f.Left:f.Right;
        // Chart.Coast is radial. Find each shoulder's independent shore
        // before measuring the exposed 5–31 m transect. Never sample a
        // neighbouring spur merely because the inland axis bends.
        for (double offset:{19.,34.,51.})
        {
            const double x=mouth.X-sign*offset*nearAxis.Y,y=mouth.Y+sign*offset*nearAxis.X;
            const double r=std::hypot(x,y);
            const double radius=r+map.Coast(x,y);
            const auto probe=[&](double inset){
                const double u=x*(radius-inset)/r,v=y*(radius-inset)/r;
                double hard,flake,grit,roll;
                const double z=land.Rock(u,v,map.Coast(u,v),hard,flake,grit,roll);
                bank.Hardness+=hard/6.;
                return z;
            };
            const double low=probe(5.),high=probe(31.);
            bank.ShoreGrade+=std::max(0.,high-low)/(26.*3.);
        }
        const double open=1.-Ramp(.10,.84,bank.ShoreGrade);
        const double weak=1.-bank.Hardness;
        const double incidence=std::abs(f.Obliquity);
        const double side=sign*skew;
        bank.RunM=std::clamp(65.+51.*open+49.*weak+21.*incidence+33.*side,58.,211.);
        bank.WidenM=std::clamp(2.6+3.9*open+3.5*weak+2.6*side,2.,10.4);
    }
    const double run=std::max(f.Left.RunM,f.Right.RunM);
    if (!(mouth.AlongM-line[network.Join[2]].AlongM>run+24.)) return false;
    const auto growth=[](const Lip& l,double d){
        const double broad=1.-Coast::Ramp(0.,l.RunM,d);
        const double throat=1.-Coast::Ramp(0.,.43*l.RunM,d);
        return Coast::Mix(broad,throat,.18+.32*l.Hardness);
    };
    for (auto& s:line)
    {
        const double d=std::max(0.,mouth.AlongM-s.AlongM);
        if (d>=run) continue;
        const double l=growth(f.Left,d),r=growth(f.Right,d);
        s.LeftM+=f.Left.WidenM*l;
        s.RightM+=f.Right.WidenM*r;
        s.HalfWidthM=.5*(s.LeftM+s.RightM);
        // The same profile drives carve and section witnesses. Keep
        // monotonic deepening and the original grade to sea level.
        s.DepthM+=(.41+.036*f.Left.WidenM)*l+(.41+.036*f.Right.WidenM)*r;
        if (!(s.LeftM>0. && s.RightM>0. && std::max(s.LeftM,s.RightM)<16.)) return false;
    }
    return true;
}
}
