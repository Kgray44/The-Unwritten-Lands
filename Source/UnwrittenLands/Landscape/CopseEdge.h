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

inline bool NearMouth(double x,double y,double pad,double mx,double my,double dx,double dy)
{
    const double u=x-mx,v=y-my,t=std::clamp(u*dx+v*dy,-1.4,1.6);
    const double a=u-t*dx,b=v-t*dy;
    return a*a+b*b<=(pad+.15)*(pad+.15);
}
}
