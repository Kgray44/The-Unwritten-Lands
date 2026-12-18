#pragma once

#include "CoastFooting.h"

namespace Coast
{
// Cosmetic mix for a supported plant. Ground response and water on the
// sole come from PlantFoot. No second wetness timer or motion clock.
struct TreadMix
{
    double Body=0., Water=0., BodyPitch=1., WaterPitch=1.;
};

inline TreadMix TreadAt(const FootSurface& Site,const FootResponse& Response,
                        double Film,double DepthCm,double SpeedCmS,double LandingCmS,
                        U32 Number)
{
    if (!std::isfinite(Film) || !std::isfinite(DepthCm) ||
        !std::isfinite(SpeedCmS) || !std::isfinite(LandingCmS) ||
        !std::isfinite(Response.Droplets) ||
        !(Site.Rock>=0. && Site.Sand>=0. && Site.Grass>=0. && Site.Soil>=0.) ||
        std::abs(Site.Sand+Site.Rock+Site.Grass+Site.Soil-1.)>1.e-5) return {};
    if (SpeedCmS<38. && LandingCmS<=140.) return {};

    const double Pace=Ramp(38.,760.,SpeedCmS);
    const double Impact=Ramp(140.,760.,LandingCmS);
    const double Drive=std::min(.94,.40+.32*Pace+.44*Impact);
    const double Depth=Ramp(0.,12.,DepthCm);
    const double Edge=Ramp(0.,1.5,DepthCm);
    const double Damp=std::clamp(Film,0.,1.);
    // Leave a hint of spray on the next dry steps, especially on rock.
    // A few drops should not sound as loud as wading in open water.
    const double Transfer=std::clamp(Response.Droplets,0.,1.);
    const double Splash=std::max(.18*Transfer+.08*Damp,.62*Edge+.38*Depth);
    const double Soft=.25*Site.Grass+.16*Site.Sand+.08*Site.Soil;
    const double Water=Drive*Splash;
    const double Body=Drive*(1.-Soft)*(1.-.94*Splash);
    const double Scatter=(double(Scramble(Number+131u)&65535u)/65535.-.5)*.088;
    const double Pitch=1.+.135*Site.Rock-.105*Site.Sand-.06*Site.Grass-.08*Damp-.06*Impact;
    return {Body,Water,Pitch+Scatter,1.21-.34*Depth-.08*Impact-Scatter};
}

// The two soles may land within one update. A fallback stride must not
// double a supported touch and a clock correction must not suppress travel.
inline bool NewTread(double Time,double Previous)
{
    return std::isfinite(Time) && Time>=0. && (Time<Previous || Time-Previous>=.115);
}
}
