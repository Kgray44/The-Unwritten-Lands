#pragma once
#include "Mosaic.h"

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
}
