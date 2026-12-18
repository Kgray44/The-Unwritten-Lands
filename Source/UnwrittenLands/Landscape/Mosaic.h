#pragma once
#include "../Habitat.h"
#include "../CoastLandform.h"
#include <array>

// Metres in the island frame. These are continuous suitability weights, never
// changes to the canonical height, climate, wetness, channel or collision.
namespace Mosaic
{
using Coast::Ramp;
using Coast::Mix;
using Coast::Unit;
using Coast::U32;
inline double Sat(double v) { return std::clamp(v,0.,1.); }

struct Patch
{
    double Grade, Aspect, Crest, Stone, Soil, Drainage, Water, Wind, Warmth, Canopy;
    double Wood, Glade, Meadow, Bog, Dune, Bluff, Fell, Strand, Gully;
};

inline Patch Survey(const Coast::Field& f,double x,double y,double z,
                    double east,double north,double laplace,double river,double crowns)
{
    // Centred differences of the walkable surface. Positive laplacian is a hollow.
    const double g=std::hypot(east,north);
    const double south=north/std::max(.18,g);
    const double ridge=std::clamp(-laplace*1.6,-1.,1.);
    const double high=Ramp(.31,.91,z/f.Relief);
    const auto geo=Coast::LandformV3::ExposureAt(f,x*512/f.Radius,y*512/f.Radius);
    const auto habitat=Coast::HabitatAt(f,x,y,z,g);
    const double salt=1.-Ramp(.8,7.,z);
    const double bluff=geo.Cliff*(1.-Ramp(14.,35.,z));
    const double rock=Sat(.34*geo.Rock+.52*Ramp(.18,.72,g)+.28*high+.24*bluff+.1*ridge);
    const double drift=f.Noise(x,y,13.,56);
    const double soil=Sat(.8+.23*drift-.66*rock-.22*ridge-.36*salt);
    const double drain=Sat(.24+.51*g+.25*rock+.24*ridge-.18*drift);
    const double wind=Sat(.16+.34*salt+.34*high+.22*ridge+.3*east-.25*crowns+.16*geo.Reach);
    const double warmth=Sat(.72-.52*high+.15*south-.14*wind);
    const double wet=Sat(.47+.28*f.Noise(x,y,52.,12)+.62*river+.24*soil-.36*drain-.19*ridge-.13*south);
    const double canopy=Sat(.65*crowns+.35*habitat.Woods);
    const double green=Ramp(1.15,3.,z)*(1.-Ramp(.33,.71,g));
    const double open=1.-canopy;
    return {g,south,ridge,rock,soil,drain,wet,wind,warmth,canopy,
        green*canopy*soil,green*open*Ramp(.15,.9,habitat.Woods+crowns)*wet,
        green*open*(.45+.55*habitat.Meadow)*(1.-.62*rock),
        Ramp(.54,.91,wet)*(1.-Ramp(.07,.32,g))*Ramp(.12,1.2,z),
        salt*(1.-geo.Rock)*Ramp(.87,2.,z),
        bluff*Ramp(.08,.48,g),high*(.45+.55*wind),salt*(1.-geo.Rock),
        river*Ramp(.12,.65,g)*(.4+.6*rock)};
}

enum class Tree { Fir, Pine, Birch, Alder, Snag };
inline Tree Succession(const Coast::Field& f,int i,int j,double x,double y,const Patch& p)
{
    // Local disturbance opens light wells, with a slower transition into
    // taller canopy. Keep the same trunk, pivot, footprint and collision.
    const double gap=Ramp(-.54,.51,f.Noise(x,y,26.,817)+.34*f.Noise(x,y,9.,818));
    const double exposure=p.Wind+.26*p.Stone;
    const double dead=.016+.13*gap*exposure;
    const double pine=.08+.38*exposure+.13*(1-p.Water);
    // Favour young alder in lit gaps on moist exposed mineral soils.
    const double alder=1.22*Ramp(.45,.88,p.Water)*p.Soil*(1-p.Wind)*(1.-.83*p.Canopy+.36*gap);
    const double birch=.6*gap*(.46+p.Warmth)*(1-.68*p.Canopy);
    const double fir=.29+.51*p.Canopy*(1.-gap);
    const double r=Unit(f.Seed,i,j,819)*(dead+pine+alder+birch+fir);
    if (r<dead) return Tree::Snag;
    if (r<dead+pine) return Tree::Pine;
    if (r<dead+pine+alder) return Tree::Alder;
    return r<dead+pine+alder+birch ? Tree::Birch : Tree::Fir;
}

enum class Herb { Fern, Sorrel, Fungi, Moss, Litter, Deadfall, Bilberry, Sapling,
                  Yarrow, Fireweed, Oat, Fescue, Sedge, Reed, Lyme, Shale, Count };

inline Herb Understory(const Patch& p,double light,double river,double roll)
{
    const double shade=1.-light;
    const double duff=p.Wood+.27*shade;
    const double damp=p.Water*duff;
    const double edge=p.Glade+.78*p.Meadow;
    const double bank=river*(1.-Ramp(.27,.74,p.Grade));
    const std::array<double,int(Herb::Count)> weight{
        1.4*damp,.8*damp,.21*damp,.63*damp+.12*p.Stone,duff*(1.-.6*p.Water),
        .12*duff,.43*duff*light+.35*p.Glade,.34*duff*light,
        edge*light*.54,edge*light*p.Water*.86,edge*light*(.35+p.Warmth),
        edge*(.34+p.Wind)+p.Fell,.92*p.Bog+.8*bank,1.3*bank+.48*p.Bog,
        2.*p.Dune,.12*p.Stone+.68*p.Gully+.26*p.Strand};
    double sum=0.;
    for (double w:weight) sum+=w;
    roll*=sum;
    for (int k=0;k<int(Herb::Count);++k)
        if ((roll-=weight[k])<0.) return Herb(k);
    return Herb::Shale;
}

// Assess both the silhouette from open water and the ground-level reveal.
// A sector has to have deep water under the entire rock footprint, a visible
// gap to its neighbour and an accessible shore from which to read the opening.
struct Outlook
{
    double X,Y,Heading,Score,Access,Depth,Scale;
    std::uint64_t Key=0;
};

template<typename Height>
inline Outlook SeaGate(const Coast::Field& f,double x,double y,double yaw,const Height& height)
{
    const double dx=std::cos(yaw),dy=std::sin(yaw);
    auto z=[&](double along,double across){return height(x+along*dx-across*dy,y+along*dy+across*dx);};
    double shallow=-100.,deep=0.;
    for (double a:{-9.,0.,9.})
    for (double b:{-21.,-11.,0.,11.,21.})
    {
        const double v=z(a,b);
        if (!std::isfinite(v) || v> -2.4 || v< -27.) return {};
        shallow=std::max(shallow,v);
        deep=std::min(deep,v);
    }
    // All original grid vertices of every triangle crossed by the
    // 20 x 6 metre central passage, plus an extra pitch on each side.
    // The creek carves only below the original grid. No wave or draft
    // claim is inferred from this conservative static bottom check.
    const double pitch=f.Radius/128.;
    const int n=int(std::ceil(13./pitch))+1;
    const double cx=std::round(x/pitch)*pitch,cy=std::round(y/pitch)*pitch;
    for (int j=-n;j<=n;++j)
    for (int i=-n;i<=n;++i)
    {
        const double u=cx+i*pitch,v=cy+j*pitch;
        if (std::abs((u-x)*dx+(v-y)*dy)>10.+1.415*pitch ||
            std::abs((v-y)*dx-(u-x)*dy)>3.+1.415*pitch) continue;
        const double depth=height(u,v);
        if (!std::isfinite(depth) || depth> -2.4 || depth< -27.) return {};
        shallow=std::max(shallow,depth);
    }
    double access=0.,rise=0.;
    for (double d=24.;d<=140.;d+=8.)
    {
        const double h=z(d,0.);
        if (h>1.6 && h<24.)
        {
            const double slope=std::hypot(h-z(d+3.,0.),h-z(d,3.))/3.;
            access=std::max(access,1.-Ramp(.16,.65,slope));
        }
        rise=std::max(rise,h);
    }
    const auto geo=Coast::LandformV3::ExposureAt(f,x*512/f.Radius,y*512/f.Radius);
    const double scale=.77+.41*geo.Reach;
    return {x,y,yaw,access*(.34+.36*geo.Rock+.3*Ramp(3.,25.,rise))*
        (.75+.25*Ramp(0.,12.,shallow-deep)),access,-shallow,scale};
}

// Score an opening through the natural east-facing strand. Give no bonus
// behind a shoulder, even when its shoreline has excellent rock exposure.
template<typename Height>
inline double Reveal(const Outlook& o,const Height& height)
{
    if (o.X<=0. || std::abs(o.Y)>.5*o.X) return 0.;
    const double eye=height(0.,0.)+1.6;
    for (int step=1;step<40;++step)
    {
        const double t=step/40.;
        if (height(o.X*t,o.Y*t)>Mix(eye,6.,t)-.5) return 0.;
    }
    return 1.+.86*(1.-Ramp(0.,.25,std::abs(o.Y/o.X)));
}
}
