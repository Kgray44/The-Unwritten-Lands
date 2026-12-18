#pragma once
#include "RootedPatch.h"

// Read only the fitted centreline, floor and neighbouring bank lips. A run
// can have a steep approach and a flatter, deeper tail. These are scenic
// scores and static cuts, never a claim about discharge or live wet depth.
namespace Mosaic
{
struct Station
{
    double X,Y,Level,Bed;
};

struct Reach
{
    double Drop=0.,Grade=0.,Cut=0.,Cascade=0.,Pool=0.,Bend=0.,Score=0.;
    bool Valid=false;
};

inline Reach Profile(Station a,Station b,Station c)
{
    const double dx=b.X-a.X,dy=b.Y-a.Y,ux=c.X-b.X,uy=c.Y-b.Y;
    const double up=std::hypot(dx,dy),down=std::hypot(ux,uy);
    if (!std::isfinite(up+down+a.Level+b.Level+c.Level+a.Bed+b.Bed+c.Bed) ||
        up<.02 || down<.02 || b.Level<.69 || c.Level<.2 ||
        a.Level<=a.Bed || b.Level<=b.Bed || c.Level<=c.Bed ||
        a.Level<b.Level || b.Level<c.Level) return {};
    const double grade=(a.Level-b.Level)/up;
    const double below=(b.Level-c.Level)/down;
    const double drop=a.Level-b.Level;
    const double cut=b.Level-b.Bed;
    const double cascade=Ramp(.054,.24,grade)*Ramp(.16,.85,drop);
    const double receiving=Ramp(.21,.51,cut)*(1.-Ramp(.038,.17,below));
    const double bend=std::clamp((dx*uy-dy*ux)/(up*down),-1.,1.);
    const double score=.43*cascade+.27*receiving+.21*cascade*receiving+.09*std::abs(bend);
    return {drop,grade,cut,cascade,receiving,bend,score,true};
}

inline Herb BankSpecies(const Reach& r,int side,double chance,Herb fallback)
{
    if (!r.Valid) return fallback;
    const double outer=Sat(.5-1.7*r.Bend*side);
    const double shear=Sat(.18*r.Cascade+.58*outer*r.Cascade+.25*outer);
    const double nursery=(1.-outer)*r.Pool;
    if (chance<shear) return Herb::Shale;
    if (chance<shear+.4*nursery) return Herb::Reed;
    if (chance<shear+.78*nursery) return Herb::Sedge;
    return fallback;
}

// Remap only an existing shingle clump. Along is positive downstream,
// Out is positive from the channel onto the bank. The gravel tongue
// bends with the water, broad at its coarse head and broken at its tip.
// These are decorative offsets in metres, never a new bed or shoreline.
struct Gravel
{
    double Along,Out,Scale,Yaw;
    bool operator==(const Gravel&) const=default;
};

inline Gravel GravelTongue(const Reach& r,int side,int slot,int count,
                           double u,double v,double size,double turn)
{
    if (!r.Valid || (side!=1 && side!=-1) || slot<0 || slot>=count || count<3 || count>8 ||
        !std::isfinite(r.Bend+r.Cascade+r.Pool+u+v+size+turn)) return {};
    const double inner=Sat(.5+side*r.Bend*1.8);
    const double tail=(slot+.24+.52*u)/count;
    const double slow=inner*(.52+.48*r.Pool);
    const double run=(tail-.43)*(.48+count*(.32+.08*slow));
    const double eddy=(slot%2 ? 1. : -1.)*(.19+.21*v)*(1.-.64*tail);
    const double arc=.24*Sat(1.-4.*(tail-.5)*(tail-.5));
    const double bank=.26+.21*slow-arc*(.3+.70*inner)+eddy;
    const double taper=Ramp(.18,.96,tail);
    const double scale=.92+.29*size+.065*r.Cascade-.38*taper;
    return {run,bank,scale,side*(12.-26.*tail)+(turn-.5)*(36.+40.*taper)};
}

// Follow the clearance envelope at an eroded bank. The shoulder can
// sit above the first dry toe, especially below a steep run. Stop on
// a new rise rather than carrying creek gravel up a valley wall.
template<class Height,class Flood>
inline double DryShoulder(double x,double y,double z,double acrossX,double acrossY,
                          const Height& ground,const Flood& flood)
{
    for (int step=0;step<=6;++step)
    {
        const double d=.30*step;
        const double u=x+d*acrossX,v=y+d*acrossY;
        const double h=step ? ground(u,v) : z;
        if (!std::isfinite(h) || h<z-.08 || h>z+.48) break;
        if (!flood(u,v,h)) return d;
    }
    return 0.;
}

// A shale cluster is not a flat leaf. All 27 individual stone pivots
// across the two authored levels lie inside .25 m. The lowest centre
// of even the smallest fragment sits .019 m under the pivot plane.
// Fit the support disk. Keep the full .38 m clearance for neighbours.
template<class Height>
inline PlantSeat ShingleSeat(double x,double y,double h,double scale,double height,const Height& floor)
{
    if (!(scale>0. && height>0. && h>0.) || !std::isfinite(x+y+h+height+scale)) return {};
    const double d=.25*scale;
    const double east=floor(x+d,y)-h,west=floor(x-d,y)-h;
    const double north=floor(x,y+d)-h,south=floor(x,y-d)-h;
    const double a=(east-west)/(.5*scale),b=(north-south)/(.5*scale);
    if (!(a*a+b*b<=.61*.61)) return {};
    double low=std::min({0.,.5*(east+west),.5*(north+south)});
    double high=std::max({0.,.5*(east+west),.5*(north+south)});
    for (int i:{-1,1})
    for (int j:{-1,1})
    {
        const double u=d*.7071067811865475*i,v=d*.7071067811865475*j;
        const double residual=floor(x+u,y+v)-h-a*u-b*v;
        if (!std::isfinite(residual)) return {};
        low=std::min(low,residual);
        high=std::max(high,residual);
    }
    const double sink=std::max(.002,.004-low-.65*.019*height);
    if (sink>.007 || high+sink>.017*height) return {};
    return {a,b,sink};
}
}
