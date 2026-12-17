#pragma once
#include "CoastField.h"
#include "CoastRunoff.h"

namespace Coast
{
// Localized interaction of an outgoing jet and the breaking wave.
// Parameters are world metres, downstream unit direction and m^3/s.
// These expressions are also used by the two editable WPO graphs.
struct Plume
{
    double X=0., Y=0., U=0., V=0., Rate=0.;
    Plume WithRunoff(double wet) const
    {
        return {X,Y,U,V,Rate*Supply(wet)};
    }

    double Jet(double x,double y) const
    {
        if (!(Rate>0.)) return 0.;
        // JET_BEGIN
        const double along=(x-X)*U+(y-Y)*V;
        const double across=(y-Y)*U-(x-X)*V;
        const double spread=.45*Ramp(.233,.387,Rate)*Ramp(-3.,1.,along);
        const double width=(2.1+1.8*Ramp(0.,13.,along))*(1.+spread);
        return Ramp(0.,.28,Rate)*Ramp(-8.,-1.,along)*(1.-Ramp(4.,20.,along))
            *(1.-Ramp(.15,1.35,std::abs(across)/width));
        // JET_END
    }
    double Crest(double x,double y,double t,double wave,double strength) const
    {
        const double jet=Jet(x,y);
        if (jet<=0.) return wave;
        // CREST_BEGIN
        const double distance=(x-X)*U+(y-Y)*V;
        const double seam=4.*jet*(1.-jet);
        return wave*(1.-.38*jet+.12*seam)+.032*jet*std::sin(2.42*distance-3.1*t)
            +.027*strength*seam*std::sin(1.37*distance+2.27*t);
        // CREST_END
    }
};

// During drawdown retain the stream's own surface inside its incised
// channel. Let it descend below the surf only over the submerged apron.
inline double TidalShift(double d,double z,double rise,double wave)
{
    // TIDAL_BEGIN
    const double feeder=z+rise-.045*Ramp(-.44,.08,d);
    const double tide=wave-.035;
    const double running=Mix(z+rise,std::max(feeder,tide),Ramp(-.69,-.04,d));
    return Mix(running,tide,Ramp(.46,1.25,d))-z;
    // TIDAL_END
}

// The ocean adds a long swell to the shared runup. A flat 3.5 cm
// overlap can break the surface again offshore as the swell recedes.
// Sink the render lattice with the same depth envelope as Surface().
// Cover the limited spectrum (.58 m at gain 1, maximum gain 2) plus
// allowance for the horizontal wave offset and triangle interpolation.
inline double SwellClearance(double depth)
{
    return 1.40*Ramp(0.,4.,depth)*Ramp(.46,1.25,depth);
}
}
