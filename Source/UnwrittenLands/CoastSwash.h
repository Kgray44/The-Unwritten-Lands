#pragma once
#include "CoastSwell.h"
#include "CoastPlume.h"

// Signed depth is positive below the mean surface. A wave leads on deeper
// contours, steepens on arrival and drains more slowly. A second train crosses
// it with a different period. The same scalar expression generates the WPO.
namespace Coast
{
inline double Runup(double x,double y,double t,double d,double strength)
{
    using std::sin;
    // SWASH_BEGIN
    const double band=(1.-Ramp(1.1,3.9,d))*(1.-Ramp(1.2,2.8,-d));
    const double bend=.57*sin(.041*x+.058*y-.274*t)+.33*sin(.103*x-.022*y+.39*t);
    const double packet=.84+.16*sin(.027*x-.039*y+.32*t);
    const double phase=1.064*t+.76*d-.046*x+.037*y+bend;
    const double rush=sin(phase)+.21*sin(2.*phase+.17);
    const double crossing=sin(.739*t+.54*d+.063*x+.081*y-.73*bend);
    return strength*band*(.36*packet*rush+.109*crossing);
    // SWASH_END
}

// Optical support of a live contact in the mixing reach only. Both
// materials already know where they have water. Use the fitted plume
// footprint, never an independently generated estuary or wet surface.
inline double MouthContact(const Plume& outlet,double x,double y)
{
    if (!(outlet.Rate>0.) || !(std::abs(x-outlet.X)<30. && std::abs(y-outlet.Y)<30.)) return 0.;
    return Ramp(0.,.08,outlet.Jet(x,y));
}

inline SwellSample ShorePoint(double x,double y,double t,double d,double gain,double chop,bool spread,double reach,
                              double incision=0.,const Plume& outflow={},double* jetSpeed=nullptr)
{
    if (jetSpeed) *jetSpeed=0.;
    SwellSample s=AtPoint(x,y,t,d,gain,chop,spread);
    if (d<=-1.2 || d>=3.9 || !std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(t) || !std::isfinite(d) || !std::isfinite(gain) ||
        !std::isfinite(chop) || !std::isfinite(reach)) return s;
    // SwashReach controls the shore displacement, not the river supply.
    // Preserve the unmodified sea surface when swash is disabled.
    if (!(reach>0.) && !(outflow.Rate>0.)) return s;
    const double strength=std::clamp(gain,0.,2.)*std::clamp(reach,0.,1.);
    x-=s.OffsetX;
    y-=s.OffsetY;
    auto Z=[&](double X,double Y,double T)
    {
        return outflow.Crest(X,Y,T,Runup(X,Y,T,d,strength),strength);
    };
    if (reach>0.) s.Height+=Z(x,y,t);
    // Phase follows the original sea mesh, but a wave may now be
    // visible over an excavated channel that used to be dry sand.
    s.Wet=d+incision+s.Height>0.;
    // Differentiate at constant bottom depth, as with the deep water bands.
    if (s.Wet && outflow.Rate>0.)
    {
        // Fade the horizontal estimate at both depth cutoffs of this
        // model. A hull crossing a contour should not lose 0.48 m/s in
        // one station. Use the very same term for particle and drift.
        const double support=Ramp(-1.2,-.69,d)*(1.-Ramp(3.,3.9,d));
        const double speed=outflow.Jet(x,y)*.48*support;
        if (jetSpeed) *jetSpeed=speed;
        s.VX+=speed*outflow.U;
        s.VY+=speed*outflow.V;
    }
    if (reach>0. && s.Wet && (strength>0. || outflow.Rate>0.))
    {
        constexpr double e=.015625;
        s.SlopeX+=(Z(x+e,y,t)-Z(x-e,y,t))/(2.*e);
        s.SlopeY+=(Z(x,y+e,t)-Z(x,y-e,t))/(2.*e);
        s.VZ+=(Z(x,y,t+e)-Z(x,y,t-e))/(2.*e);
    }
    return s;
}
}
