#pragma once
#include "../Biosphere/DryContact.h"
#include "../Terra/ForestContact.h"

namespace Verdant::Relics
{
namespace Woods=Biosphere::Woodland;
using Woods::World;
using Woods::Canopy;
using Woods::Fit;

struct Point
{
    double X,Y,Z;
    bool operator==(const Point&) const=default;
};

// Z-up, metres. Local X points along the proposed fall, Y to its left
// in plan. Preserve horizontal heading under tilt. Never shear an asset.
struct Frame
{
    Point Origin,Forward,Side,Up;
    Point At(double x,double y=0.,double z=0.) const
    {
        return {Origin.X+x*Forward.X+y*Side.X+z*Up.X,
                Origin.Y+x*Forward.Y+y*Side.Y+z*Up.Y,
                Origin.Z+x*Forward.Z+y*Side.Z+z*Up.Z};
    }
    bool operator==(const Frame&) const=default;
};
inline Frame Tangent(Point p,double dx,double dy,const Fit& plane)
{
    const double h=dx*plane.East+dy*plane.North;
    const double a=1./std::hypot(1.,h),b=1./std::hypot(1.,plane.East,plane.North);
    const Point f{a*dx,a*dy,a*h},u{-b*plane.East,-b*plane.North,b};
    return {p,f,{u.Y*f.Z-u.Z*f.Y,u.Z*f.X-u.X*f.Z,u.X*f.Y-u.Y*f.X},u};
}

// Only owner-confirmed dry, unedited Terra valley faces. A screen of the
// entire horizontal rectangle, including seams, for a rigid, plane-rooted
// object. No height repair, bridging, channel sampling or deformation.
// The caller checks occupied rights over discs enclosing this rectangle.
struct Patch
{
    double X,Y,DX,DY,Back,Front,HalfWidth;
    double Lateral=0.; // offset of band centre from the fitted lip
    double LowM=0.,HighM=0.; // closed vertical band after rigid projection
    bool operator==(const Patch&) const=default;
};
inline std::optional<Fit> Support(const World& w,Patch p,double grade,double relief)
{
    const auto [x,y,dx,dy,back,front,side,lateral,low,high]=p;
    if (!(low<=high)) return {};
    const double r=std::hypot(std::max(std::abs(front),std::abs(back)),side+std::abs(lateral));
    if (!(back+front>0. && side>0. && r<=10. && grade>0. && grade<=.6 &&
          relief>0. && relief<=.1 && std::abs(dx*dx+dy*dy-1.)<1.e-9 &&
          std::abs(x)+r<512. && std::abs(y)+r<512.)) return {};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (w.TrialFloor && !w.TrialFloor->Preserved(x,y,r)) return {};
#endif
    const auto site=w.At(x,y);
    if (!site || !Woods::Usable(*site) || site->ChannelM<10.+r || site->CoastM<2.+r ||
        site->ElevationM<1.5+grade*r) return {};
    Fit fit{site->ElevationM,-site->NormalX/site->NormalZ,-site->NormalY/site->NormalZ,0.};
    if (std::hypot(fit.East,fit.North)>grade) return {};

    // Terra clips each footprint against both triangles of every touched
    // cell. Check the magnitude of the grade, including on shared edges.
    namespace T=Terra::Woodland::Support;
    const auto at=[&](double a,double b){
        const double u=dx*a-dy*(b+lateral),v=dy*a+dx*(b+lateral);
        return T::Point{x+u,y+v,fit.Z+u*fit.East+v*fit.North};
    };
    const std::array<T::Point,4> points={at(-back,-side),at(front,-side),at(front,side),at(-back,side)};
    double left=512.,right=-512.,bottom=512.,top=-512.;
    for (const auto& q:points)
    {
        left=std::min(left,q.X); right=std::max(right,q.X);
        bottom=std::min(bottom,q.Y); top=std::max(top,q.Y);
    }
    bool found=false;
    const bool valid=T::Faces(w,left,bottom,right,top,[&](const T::Face& face){
        return T::Clip(face,points,[&](const auto& poly,int count){
            if (std::hypot(face.East,face.North)>grade) return false;
            found=true;
            for (int k=0;k<count;++k)
            {
                const auto& q=poly[k];
                fit.Residual=std::max(fit.Residual,std::abs(face.Height(q.X,q.Y)-q.Z));
            }
            return fit.Residual<=relief;
        });
    });
    if (!valid || !found) return {};
    return fit;
}

// With the complete projected object inside the band, these discs
// cover the gaps between stations, including both end corners. The
// same footprint can be handed back to V3 for competition.
template<class Clear>
bool ClearBand(Patch p,const Clear& clear)
{
    const double length=p.Back+p.Front;
    if (!(length>0. && length<=16. && p.HalfWidth>0. && p.HalfWidth<=4.)) return false;
    const int count=int(std::ceil(length/.25));
    const double step=length/count,r=std::hypot(p.HalfWidth,step*.5);
    for (int i=0;i<count;++i)
    {
        const double d=(i+.5)*step-p.Back;
        const double x=p.X+p.DX*d-p.DY*p.Lateral,y=p.Y+p.DY*d+p.DX*p.Lateral;
        if (std::hypot(x,y)<=6.71+r || (x>=-r && x<=68.+r && std::abs(y)<=3.55+r) ||
            (x>=43.-r && x<=61.+r && y>=-r && y<=7.+r) || clear(x,y,r)!=true) return false;
    }
    return true;
}
}
