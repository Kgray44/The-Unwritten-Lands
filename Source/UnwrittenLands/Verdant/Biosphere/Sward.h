#pragma once
#include "CoastField.h"

// Optional display-only companion to Wildwood::Swale on Wildwood's
// main metre candidates. No new cell, centre, roll or physical grant.
namespace Verdant::Biosphere::Sward
{
// Call after ordinary soil, bedrock, coast and MaxGrass checks, before
// the 1.26 canopy early out. Inputs use island metres and rise/run.
// Reuse the existing tuft wavelength across the original noise grid.
// The per-cell bend curves the shoulders without moving a root.
inline double Gap(const Coast::Field& field,double x,double y,double z,double grade,
                  double moisture,double bend,double grassCover,double chance,double roll)
{
    const double root=Coast::Ramp(1.36,4.8,z)*(1.-Coast::Ramp(.22,.64,grade));
    // MaxGrass bounds 1.26 * .5 * root for every root in [0,1].
    const double limit=grassCover*.52*.5*root;
    if (!(limit>chance && roll<1.26*limit)) return 0.;
    // Only lift sparse grass on moist, aerated ground. Even in full sun
    // the increase is bounded by ten percent of the rooting term.
    const double wet=Coast::Ramp(.1,.3,moisture)*(1.-Coast::Ramp(.75,.98,moisture));
    const double budget=.2*limit*wet;
    if (!(budget>0. && roll<1.26*(chance+budget))) return 0.;
    const double across=field.Noise(.8*x-.6*y,.6*x+.8*y+3.*bend,2.4,14133);
    return std::clamp(limit*Coast::Ramp(-.54,.38,across)-chance,0.,budget);
}

// Only a resolved canopy and its same-position Swale can admit the
// extra chance. Stature already includes path wear and disturbance.
// Keep the ordinary density multiplier and every downstream fit.
inline double Lit(double gap,double shade,double stature)
{
    return gap*(1.-Coast::Ramp(.05,.35,shade))*Coast::Ramp(.6,.9,stature);
}
}
