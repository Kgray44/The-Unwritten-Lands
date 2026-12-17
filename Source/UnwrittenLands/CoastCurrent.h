#pragma once

#include "CoastField.h"

namespace Coast
{
// Local depth-averaged velocity (m/s) and a dimensionless mixing indicator.
// Left is the downstream tangent rotated toward (-dy, dx).
struct Current
{
    double Forward = 0., Left = 0., Turbulence = 0.;
};

// Dimensionless narrowing of the fast thread. Leave quiet reaches alone,
// then ease from runs to rapids without a sudden change in lateral profile.
inline double CurrentFocus(double grade)
{
    return 1.95*Ramp(.025,.16,grade)+2.05*Ramp(.09,.42,grade);
}

// Positions, half-width and local water depth in metres. Positive slope is
// downhill, positive curvature (rad/m) turns left. Expansion is dw/ds.
// A steady local model, without a time integration or stored fluid state.
inline Current ChannelFlow(const Field& field, double along, double lateral, double halfWidth,
                           double depth, double slope, double curvature, double expansion, double focus)
{
    if (!std::isfinite(along) || !std::isfinite(lateral) || !std::isfinite(halfWidth) ||
        !std::isfinite(depth) || !std::isfinite(slope) || !std::isfinite(curvature) ||
        !std::isfinite(expansion) || !std::isfinite(focus) || depth<=0. || slope<=0. || std::abs(lateral)>=halfWidth ||
        std::abs(along)>1.e9 || halfWidth>1.e9) return {}; // Guard cell index and squared speed.

    const double eta=lateral/halfWidth, r=std::abs(eta);
    const double turn=std::clamp(curvature*halfWidth,-.5,.5);
    const double widen=std::clamp(expansion,-.5,.5);
    // Shallow open channel: friction balances gravity at speed proportional
    // to sqrt(depth * slope). Soften the response on steep or deep reaches.
    const double drive=std::min(depth,2.)*std::min(slope,1.);
    const double speed=1.78*std::sqrt(drive/(drive+.012))*Ramp(0.,.045,depth);
    const double core=(1.-r*r)*(1.-turn*eta);
    double forward=core, across=0., mixing=0.;

    // A turning jet favours the outside bank. Separation is strongest on
    // the inside of a bend or where a widening bank falls away from the jet.
    const double side=eta<0. ? -1. : 1.;
    const double shelter=Ramp(.008,.085,side*turn+.86*widen);
    if (shelter>0. && r>.36)
    {
        // Absolute stationing keeps neighbours in phase as width varies.
        // Jitter each pocket within its own interval. Both derivatives go
        // to zero at the rim, including across a change of cell hash.
        constexpr double period=7.5;
        const double station=along/period;
        const int cell=int(std::floor(station));
        const double centre=.36+.28*Unit(field.Seed,cell,0,216);
        const double span=.96*std::min(centre,1.-centre);
        const double q=(station-cell-centre)/span;
        if (std::abs(q)<1.)
        {
            const double t=(r-.68)/.32;
            const double a=1.-q*q, b=1.-t*t;
            const double f=a*a*a, g=b*b*b;
            const double strength=shelter*(.115+.055*Unit(field.Seed,cell,0,217));
            // Streamfunction side * width * strength * f(q) * g(t).
            // Its lateral derivative draws a faster return limb and a
            // reverse bank limb with zero net added flux in a uniform reach.
            forward-=strength*f*6.*t*b*b/.32;
            across=side*strength*halfWidth*g*6.*q*a*a/(period*span);
            mixing=shelter*a*a*b*b;
        }
    }

    // A uniform speed change would disappear in the discharge fit. Slow
    // the margins instead, following the faster outside of a bend. Apply
    // the same factor to both components to retain eddy directions.
    const double offset=eta+.38*turn;
    const double localSpeed=speed/(1.+std::clamp(focus,0.,4.)*offset*offset);
    Current out;
    out.Forward=localSpeed*forward;
    out.Left=localSpeed*(across+eta*widen*forward);
    const double v2=out.Forward*out.Forward+out.Left*out.Left;
    constexpr double cap=1.98-1.e-12; // Roundoff margin after vector normalization.
    if (v2>cap*cap)
    {
        const double limit=cap/std::sqrt(v2);
        out.Forward*=limit;
        out.Left*=limit;
    }
    out.Turbulence=std::clamp(speed*(.10+.32*r*r+.45*std::abs(turn)+.67*mixing),0.,1.);
    return out;
}

inline Current ChannelFlow(const Field& field, double along, double lateral, double halfWidth,
                           double depth, double slope, double curvature, double expansion)
{
    return ChannelFlow(field,along,lateral,halfWidth,depth,slope,curvature,expansion,CurrentFocus(slope));
}
}
