#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

// Generator v1. Metres relative to sea level. Integer hashes don't depend on UE RNG state.
namespace Coast
{
using U32 = std::uint32_t;

// Version four changes only the dry banks of the v3 watercourse.
// Version five fits the centreline to the grade of the uncut island.
// Version six rounds inland crests above the sheltered drainage basin.
// Version seven keeps the v6 ridges and eases the submerged bed grade at joins.
inline constexpr int LatestRecipe=7;
inline constexpr bool HasJoinedBed(int version) { return version>=7 && version<=LatestRecipe; }
inline constexpr bool HasCoves(int version) { return version>=3 && version<=LatestRecipe; }
inline U32 Scramble(U32 x)
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    return x ^ (x >> 16);
}

inline double Unit(U32 seed, int x, int y, U32 layer)
{
    U32 h = Scramble(seed ^ (layer * 0x85ebca6bu));
    return (Scramble(h ^ (U32(x)*0x9e3779b9u) ^ (U32(y)*0xb5297a4du)) >> 8) / 16777216.;
}

inline double Ramp(double a, double b, double x)
{
    const double t = std::clamp((x-a)/(b-a), 0., 1.);
    return t*t*(3.-2.*t);
}

inline double Mix(double a, double b, double t) { return a + t*(b-a); }

struct Field
{
    U32 Seed;
    double Radius;
    double Relief;

    double Noise(double x, double y, double scale, U32 stage) const
    {
        x = x/scale + 23.369;
        y = y/scale - 8.147;
        int ix = int(std::floor(x)), iy = int(std::floor(y));
        double tx = Ramp(0.,1.,x-ix), ty = Ramp(0.,1.,y-iy);
        auto Sample = [&](int dx, int dy) { return Unit(Seed,ix+dx,iy+dy,stage)*2.-1.; };
        return Mix(Mix(Sample(0,0),Sample(1,0),tx), Mix(Sample(0,1),Sample(1,1),tx), ty);
    }

    double Height(double x, double y) const
    {
        const double d = std::sqrt(x*x+y*y);
        if (d >= Radius) return -24.;
        const double u = x*512./Radius, v = y*512./Radius;
        const double a = u + 39.*Noise(u,v,148.,1);
        const double b = v + 34.*Noise(u,v,120.,2);
        const double inlet = 95. + 113.*Noise(a,b,193.,3) + 27.*Noise(a,b,52.,4);
        const double headland = Ramp(45.,205.,std::abs(b))*155.;
        const double inland = inlet + headland - u;
        const double ridge = 1. - std::abs(Noise(a,b,134.,5));
        const double hills = (0.22 + 0.47*ridge*ridge + 0.29*Noise(a,b,180.,6)
                            + 0.12*Noise(a,b,55.,7))*Relief;
        const double crags = 2.4*Noise(u,v,27.,8) + 0.65*Noise(u,v,11.,9);
        const double coast = std::clamp(inland*0.115,-19.,15.) + hills*Ramp(22.,275.,inland) + crags;
        const double shelf = Mix(coast, -24., Ramp(0.71,0.98,d/Radius));
        // A short, dry landing blends into every seed without cutting a cliff at spawn.
        return std::round(100.*Mix(9.-0.055*x, shelf, Ramp(10.,94.,d)))*0.01;
    }
};
}
