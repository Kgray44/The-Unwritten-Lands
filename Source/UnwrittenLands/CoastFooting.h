#pragma once

#include "CoastLandform.h"
#include "Habitat.h"

namespace Coast
{
struct FootSurface
{
    double Sand=0., Rock=0., Grass=0., Soil=0., Damp=0.;
};

// Island-local metres and rise/run. Use the actual contact height, including
// carved banks. The cover estimate follows the same masks as meadow placement.
inline FootSurface FootSurfaceAt(const Field& field,int version,double x,double y,
                                 double elevation,double grade,bool solidRock=false)
{
    if (!(field.Radius>=256. && field.Radius<=1024.) || version<1 || version>LatestRecipe ||
        !(std::abs(x)<=field.Radius && std::abs(y)<=field.Radius) ||
        !std::isfinite(elevation) || !std::isfinite(grade)) return {};
    if (solidRock) return {0.,1.,0.,0.};
    grade=std::abs(grade);
    const auto coast=HasCoves(version) ? LandformAt(field,x,y,elevation)
        : ShoreLandform{1.-Ramp(1.,4.,elevation),0.,0.,0.};
    const double slope=Ramp(.06,.23,1.-1./std::hypot(1.,grade));
    const double rock=std::max(slope,coast.Rock);
    const double sand=std::min(1.-rock,coast.Sand);
    const double ground=1.-rock-sand;
    const auto habitat=HabitatAt(field,x,y,elevation,grade);
    const double grass=ground*std::clamp(habitat.Cover*PathCover(x,y),0.,1.);
    return {sand,rock,grass,ground-grass,1.-Ramp(.15,.97,elevation)};
}

// One per foot, reset on world change. This is transferable water on the
// tread, separate from the longer-lived moisture in the garment material.
struct BootState
{
    double Wetness=0., LastTime=-1.;
};

struct FootResponse
{
    double Dust=0., Droplets=0., Imprint=0., Duration=0., Bend=0.;
};

// Call once per actual plant. Output channels are normalized except Duration
// in seconds. Depth is in cm above the sole. Speeds are in cm/s, down positive.
inline FootResponse PlantFoot(BootState& boot,const FootSurface& s,double now,
                              double groundWetness,double rain,double depthCm,
                              double speedCmS,double landingCmS)
{
    if (!std::isfinite(now) || now<0. || now==boot.LastTime || !std::isfinite(depthCm) ||
        !std::isfinite(groundWetness) || !std::isfinite(rain) || !std::isfinite(speedCmS) ||
        !std::isfinite(landingCmS) || !std::isfinite(s.Damp) ||
        !(s.Sand>=0. && s.Rock>=0. && s.Grass>=0. && s.Soil>=0.) ||
        std::abs(s.Sand+s.Rock+s.Grass+s.Soil-1.)>1.e-5) return {};

    auto unit=[](double v){return std::clamp(v,0.,1.);};
    const double film=boot.LastTime>=0. && now>boot.LastTime && std::isfinite(boot.Wetness)
        ? unit(boot.Wetness)*std::exp(-(now-boot.LastTime)/12.) : 0.;
    boot.LastTime=now;
    if (depthCm>0.)
    {
        boot.Wetness=std::max(film,.62+.38*Ramp(0.,1.5,depthCm));
        return {}; // The existing waterline response owns impacts in water.
    }

    rain=unit(rain);
    const double wet=unit(std::max({groundWetness,.84*s.Damp,.48*rain}));
    const double load=unit(.38+.39*Ramp(40.,690.,speedCmS)+.57*Ramp(130.,720.,landingCmS));
    const double pickup=unit(wet*(.58+.24*s.Rock)+.18*rain);
    // Absorbent ground removes more water than stone. Transfer is visible
    // only where the print is wetter than its immediate surroundings.
    const double extra=std::max(0.,film-pickup);
    boot.Wetness=pickup+extra*(.74-.23*load-.13*s.Soil);
    const double transfer=extra*(1.-wet);
    const double loose=.82*s.Sand+s.Soil+.07*s.Grass;
    const double mud=s.Sand*(.54+.46*wet)+s.Soil*(.18+.78*wet);
    const double print=unit((.51+.49*load)*(mud+transfer*(.68*s.Rock+.39*loose)));
    FootResponse out;
    out.Dust=unit(load*loose*(1.-Ramp(.02,.52,wet))*(1.-film)*(1.-rain));
    out.Droplets=unit(load*(.74*extra+.87*Ramp(.36,.99,wet)+.24*rain));
    out.Bend=unit((.46+.54*load)*s.Grass);
    if (print>.02)
    {
        out.Imprint=print;
        out.Duration=(2.+9.*mud+3.*transfer)*(1.-.67*rain);
    }
    return out;
}
}
