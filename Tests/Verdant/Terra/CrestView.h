#pragma once
#include "CrestSites.h"

namespace TerraTest
{
// Project exposed triangle centres into Core's 83 degree 1280x720
// station. Cull backfaces and rays meeting the stock relief. Area is
// a framing estimate, not rasterized pixels, foliage or GPU evidence.
struct ViewPoint
{
    double X,Y,Z;
    ViewPoint operator-(ViewPoint p) const { return {X-p.X,Y-p.Y,Z-p.Z}; }
    ViewPoint operator+(ViewPoint p) const { return {X+p.X,Y+p.Y,Z+p.Z}; }
    ViewPoint operator*(double d) const { return {X*d,Y*d,Z*d}; }
    double Dot(ViewPoint p) const { return X*p.X+Y*p.Y+Z*p.Z; }
    ViewPoint Cross(ViewPoint p) const { return {Y*p.Z-Z*p.Y,Z*p.X-X*p.Z,X*p.Y-Y*p.X}; }
    ViewPoint Unit() const { return *this*(1./std::sqrt(Dot(*this))); }
};

inline double Project(const Survey& s,const Terra::Outcrop::Skin& skin,ViewPoint eye,ViewPoint aim)
{
    const auto forward=(aim-eye).Unit();
    const auto side=ViewPoint{0.,0.,1.}.Cross(forward).Unit();
    const auto up=forward.Cross(side);
    const double focal=640./std::tan(41.5*std::numbers::pi/180.);
    double area=0.;
    for (size_t i=0;i<skin.Faces.size();i+=3)
    {
        const auto& a=skin.Points[skin.Faces[i]];
        const auto& b=skin.Points[skin.Faces[i+1]];
        const auto& c=skin.Points[skin.Faces[i+2]];
        if (a.Offset+b.Offset+c.Offset<=0.) continue;
        auto at=[&](const auto& p){return ViewPoint{p.X,p.Y,p.Z}-eye;};
        const auto u=at(a),v=at(b),w=at(c),p=(u+v+w)*(1./3.);
        const double depth=p.Dot(forward);
        if (depth<.1 || std::abs(p.Dot(side))*focal>=640.*depth ||
            std::abs(p.Dot(up))*focal>=360.*depth) continue;
        const double orient=u.Dot(v.Cross(w));
        if (orient<=0.) continue;
        bool hidden=false;
        for (int k=1;k<80;++k)
        {
            auto q=eye+p*(k/80.);
            if (s.Ground(q.X,q.Y)>q.Z) {hidden=true;break;}
        }
        if (!hidden) area+=.5*focal*focal*orient/(u.Dot(forward)*v.Dot(forward)*w.Dot(forward));
    }
    return 100.*area/(1280.*720.);
}
}
