#pragma once
#include "WildEcology.h"
#include <optional>

// A repeatedly used grazing patch, not a history of individual steps.
// Centimetres relative to the surveyed rabbit seat, X toward the muzzle.
namespace Wilds::Tracks
{
// Centimetres. Keep a short invisible buffer for walkers skirting
// the boundary. Neither presentation threshold enters the host census.
inline constexpr double ShowCm=1600.,RetainCm=1800.;

struct Print
{
    double X,Y,Length,Width;
    bool operator==(const Print&) const=default;
};
struct Clip
{
    double X,Y,DX,DY;
    bool operator==(const Clip&) const=default;
};
struct Sign
{
    std::uint32_t Animal{},Pattern{};
    std::array<Print,4> Paws{};
    std::array<Clip,7> Stems{};
    bool operator==(const Sign&) const=default;
};

inline std::optional<Sign> Impression(std::uint32_t key,std::uint64_t site)
{
    if (!key || !site || key==1103724533u) return {};
    Sign s;
    s.Animal=Member(key,0);
    s.Pattern=Scramble(s.Animal^std::uint32_t(site)^Scramble(std::uint32_t(site>>32)));
    const double scale=.94+.12*Unit(s.Animal);
    // Reuse the footprint and individual scale of the planted Hare pose.
    for (int i=0;i<4;++i)
    {
        const bool hind=i<2;
        const double side=i%2?1.:-1.;
        s.Paws[i]={(hind?-4.:9.)*scale,side*(hind?5.:3.)*scale,
                   (hind?5.6:3.1)*scale,(hind?1.88:1.43)*scale};
    }
    unsigned n=0;
    for (auto& stem:s.Stems)
    {
        const auto k=s.Pattern+4u*n++;
        stem={(12.+3.4*Unit(k))*scale,11.*Unit(k+1)-5.5,
              3.*Unit(k+2)-1.,(n%2?1.:-1.)*(1.2+2.7*Unit(k+3))};
    }
    return s;
}

struct Bed
{
    double Along,Across;
    double At(double x,double y) const {return x*Along+y*Across;}
};

// Fit the measured surface, refusing a step, wet ground or missing
// support anywhere in this tiny patch. No flattening, cuts or colliders.
template<class Ground>
std::optional<Bed> Contact(Ground relativeHeight)
{
    double z[9];
    for (int i=0;i<9;++i)
        if (!relativeHeight(20.*(i%3-1),12.*(i/3-1),z[i]) || !std::isfinite(z[i])) return {};
    Bed plane{(z[5]-z[3])/40.,(z[7]-z[1])/24.};
    if (std::hypot(plane.Along,plane.Across)>.255) return {};
    for (int i=0;i<9;++i)
        if (std::abs(z[i]-plane.At(20.*(i%3-1),12.*(i/3-1)))>.12) return {};
    return plane;
}
}
