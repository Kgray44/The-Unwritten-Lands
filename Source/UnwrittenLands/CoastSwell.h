#pragma once

#include "CoastField.h"

// Long-wave reference in metres and simulation seconds. The bottom depth
// is local to the query. Derivatives hold that depth fixed. This model does
// not include foam, short ripples, mean currents or water collision.
namespace Coast
{
struct SwellSample
{
    bool Wet = false;
    double Height = 0.;
    double SlopeX = 0., SlopeY = 0.;
    double VX = 0., VY = 0., VZ = 0.;
    double OffsetX = 0., OffsetY = 0.;
};

struct SwellBand
{
    double KX, KY, Amplitude, Phase;
};
inline constexpr SwellBand Swells[] = {
    {-.148, .071, .32, 0.},
    {-.083,-.193, .17, 1.32},
    { .221,-.114, .09, 4.17}
};

// SpreadSea.py packs these into four groups for the native material.
inline constexpr SwellBand Spectrum[] = {
    {-0.078013, 0.060950, 0.111, 1.98},
    {-0.121703, -0.008510, 0.125, 4.71},
    {-0.043571, 0.134099, 0.098, 0.323},
    {-0.148227, 0.045318, 0.135, 2.771},
    {-0.159247, -0.067596, 0.109, 5.89},
    {-0.115795, 0.142995, 0.124, 5.28},
    {-0.176673, 0.097932, 0.104, 3.49},
    {0.045117, 0.212258, 0.084, 1.76},
    {-0.226054, -0.052189, 0.09, 0.018},
    {-0.099244, -0.222905, 0.067, 2.32},
    {-0.123002, 0.231332, 0.068, 5.41},
    {0.239150, 0.143696, 0.061, 3.18},
    {-0.298071, 0.041891, 0.061, 0.944},
    {-0.257959, -0.194386, 0.053, 4.164},
    {-0.054596, 0.344703, 0.045, 2.918},
    {0.336149, -0.163951, 0.047, 1.238}
};

// Parametric Gerstner surface. Use the same base coordinates in vertex
// displacement. Horizontal steepness stays bounded even at maximum gain.
inline SwellSample Surface(double x, double y, double seconds, double depth,
                           double gain = 1., double choppiness = .65, bool spread = false)
{
    SwellSample sample;
    if (!(depth > 0.) || !std::isfinite(depth) || !std::isfinite(x) ||
        !std::isfinite(y) || !std::isfinite(seconds) || !std::isfinite(gain) ||
        !std::isfinite(choppiness)) return sample;
    sample.Wet = true;
    const double strength = Ramp(0., 4., depth) * std::clamp(gain,0.,2.);
    const double q = (spread ? .76 : 1.)*std::clamp(choppiness,0.,1.);
    double xx=1., xy=0., yy=1., zx=0., zy=0.;
    const auto* bands = spread ? Spectrum : Swells;
    const int count = spread ? sizeof(Spectrum)/sizeof(*bands) : sizeof(Swells)/sizeof(*bands);
    for (int i=0;i<count;++i)
    {
        const auto& wave = bands[i];
        const double k = std::hypot(wave.KX, wave.KY);
        const double omega = std::sqrt(9.81*k);
        const double phase = wave.KX*x + wave.KY*y - omega*seconds + wave.Phase;
        const double h = strength*wave.Amplitude*std::sin(phase);
        const double c = strength*wave.Amplitude*std::cos(phase);
        const double dx = wave.KX/k, dy = wave.KY/k;
        sample.OffsetX += q*dx*c;
        sample.OffsetY += q*dy*c;
        sample.Height += h;
        sample.VX += q*dx*h*omega;
        sample.VY += q*dy*h*omega;
        sample.VZ -= c*omega;
        xx -= q*dx*h*wave.KX;
        xy -= q*dx*h*wave.KY;
        yy -= q*dy*h*wave.KY;
        zx += c*wave.KX;
        zy += c*wave.KY;
    }
    if (spread && strength>0.)
    {
        // Smoothly limit coincident crests to the original height envelope.
        const double r=sample.Height/(.58*strength);
        const double a=1.+r*r*r*r;
        const double limit=1./std::sqrt(std::sqrt(a));
        sample.Height*=limit;
        zx*=limit/a;
        zy*=limit/a;
        sample.VZ*=limit/a;
    }
    const double det = xx*yy-xy*xy;
    sample.SlopeX = (yy*zx-xy*zy)/det;
    sample.SlopeY = (xx*zy-xy*zx)/det;
    return sample;
}

// Recover a surface at the requested horizontal world point. Fixed point
// iteration contracts by at most sum(k * amplitude * gain * q) < 0.46.
inline SwellSample AtPoint(double x,double y,double seconds,double depth,
                           double gain=1.,double choppiness=.65,bool spread=false)
{
    SwellSample s = Surface(x,y,seconds,depth,gain,choppiness,spread);
    if (!s.Wet || gain<=0. || choppiness<=0.) return s;
    for (int n=0;n<(spread ? 27 : 10);++n)
    {
        const auto next=Surface(x-s.OffsetX,y-s.OffsetY,seconds,depth,gain,choppiness,spread);
        const double change = std::abs(next.OffsetX-s.OffsetX)+std::abs(next.OffsetY-s.OffsetY);
        s=next;
        if (change<1.e-8) break;
    }
    return s;
}
}
