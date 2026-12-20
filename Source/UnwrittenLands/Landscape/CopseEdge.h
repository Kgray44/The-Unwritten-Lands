#pragma once
#include <algorithm>
#include <cmath>

namespace Verdant::CopseEdge
{
// Supplemental display on accepted mature trees only. The nursery owns
// all identities, species, proposal order, holds and physical checks.
inline constexpr unsigned First=36, Trials=28;
static_assert(First+Trials==64);

inline double Vigor(double patch,double cover,double shelter,double renewal,
                    double stress,double open)
{
    // Gaps in a young or broken stand carry more saplings. Keep dry shoulders
    // and the centres of established openings open even inside a good belt.
    const double light=std::clamp(1.-1.65*open,0.,1.);
    return light*std::clamp(.57+.80*patch+.28*cover+.24*shelter+
                            .24*renewal-.46*stress,0.,1.);
}

inline bool Margin(double meadow,double clearing,double alpine)
{
    return meadow+clearing<.50 && alpine<.45;
}

struct Point { double X,Y; };
inline Point Reach(Point centre,double heading,unsigned i,double phase,double sample,
                   const Point* first)
{
    // Search around the parent in broad swirls. Once a root fits, seek its siblings
    // within one small crown break rather than across the entire search area.
    const double a=heading+2.39996323*i+.67*phase;
    const double d=first ? 1.46+2.20*sample : .55+4.45*std::sqrt((i+sample)/Trials);
    const auto origin=first ? *first : centre;
    return {.001*std::round(1000.*(origin.X+d*std::cos(a))),
            .001*std::round(1000.*(origin.Y+d*std::sin(a)))};
}

// The existing Wildwood approach is an ecological edge inside a coarse
// meadow classification. Fade the search away from its two wooded flanks.
// Keep the shared corridor, lookout, light, root and occupancy vetoes.
inline double Shoulder(double x,double y)
{
    const double d=std::hypot(x-std::clamp(x,0.,68.),y);
    return std::clamp((21.-d)/9.,0.,1.);
}
inline bool Sheltered(double shade,double litter,double opening,double alpine)
{
    // Local optical shade and actual deposits must support an incursion
    // into open terrain. Never use the habitat label alone as ground truth.
    return alpine<.45 && (opening<.50 ||
        (shade>=.17+.22*(opening-.50) && litter>=.105));
}
inline Point Bend(Point parent,double heading,unsigned i,double phase,double sample,
                  const Point* first)
{
    const double a=heading+2.39996323*i+.64*phase;
    const double d=first ? 1.40+2.95*sample : 2.12+4.30*std::sqrt((i+sample)/Trials);
    const auto origin=first ? *first : parent;
    return {.001*std::round(1000.*(origin.X+d*std::cos(a))),
            .001*std::round(1000.*(origin.Y+d*std::sin(a)))};
}

struct Sight
{
    unsigned Negative[2]{},Positive[2]{};
    // Envelope of a registered stem in island metres against 18 fixed
    // grounded eye stations. Ignore the thin foot below the live branches.
    // This selects frames to inspect. It cannot measure actual leaf coverage.
    void Record(double x,double y,double root,double top,double branch,const double (&ground)[18])
    {
        for (unsigned i=0;i<18;++i)
        {
            const double h=ground[i]+1.58-root;
            const double dx=x-4.*i;
            if (!(h>=branch && h<=top && std::abs(y)<=std::abs(dx) && dx*dx+y*y<=16.*16.)) continue;
            (y>0. ? Positive : Negative)[dx<0.]|=1u<<i;
        }
    }
};

inline bool NearMouth(double x,double y,double pad,double mx,double my,double dx,double dy)
{
    const double u=x-mx,v=y-my,t=std::clamp(u*dx+v*dy,-1.4,1.6);
    const double a=u-t*dx,b=v-t*dy;
    return a*a+b*b<=(pad+.15)*(pad+.15);
}
}
