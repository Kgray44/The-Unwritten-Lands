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

// Parametric Gerstner surface. Use the same base coordinates in vertex
// displacement. Horizontal steepness stays bounded even at maximum gain.
inline SwellSample Surface(double x, double y, double seconds, double depth,
                           double gain = 1., double choppiness = .65)
{
    SwellSample sample;
    if (!(depth > 0.) || !std::isfinite(depth) || !std::isfinite(x) ||
        !std::isfinite(y) || !std::isfinite(seconds) || !std::isfinite(gain) ||
        !std::isfinite(choppiness)) return sample;
    sample.Wet = true;
    const double strength = Ramp(0., 4., depth) * std::clamp(gain,0.,2.);
    const double q = std::clamp(choppiness,0.,1.);
    double xx=1., xy=0., yy=1., zx=0., zy=0.;
    for (const auto& wave : Swells)
    {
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
    const double det = xx*yy-xy*xy;
    sample.SlopeX = (yy*zx-xy*zy)/det;
    sample.SlopeY = (xx*zy-xy*zx)/det;
    return sample;
}

// Recover a surface at the requested horizontal world point. Fixed point
// iteration contracts by at most sum(k * amplitude * gain) < 0.23.
inline SwellSample AtPoint(double x,double y,double seconds,double depth,
                           double gain=1.,double choppiness=.65)
{
    SwellSample s = Surface(x,y,seconds,depth,gain,choppiness);
    if (!s.Wet || gain<=0. || choppiness<=0.) return s;
    for (int n=0;n<10;++n)
    {
        const auto next=Surface(x-s.OffsetX,y-s.OffsetY,seconds,depth,gain,choppiness);
        const double change = std::abs(next.OffsetX-s.OffsetX)+std::abs(next.OffsetY-s.OffsetY);
        s=next;
        if (change<1.e-8) break;
    }
    return s;
}
}
