#pragma once

#include <algorithm>
#include <cmath>

namespace Verdant::Aesthetica
{
// V8 presentation only. Sample Terra at the final signed island XY for
// every emitted vertex, including shared bank and seam vertices. UV0,
// the UV1 water masks, the physical substrate and vertex colour stay owned
// by the original terrain. Omit both extra channels on a missing site.
struct FWatershed
{
    float Hardness, Bedrock; // UV2, continuous lithology and rock exposure
    float Moisture, Deposit; // UV3, soil climate and loose material balance
};

template<class Site>
inline FWatershed Watershed(const Site& S)
{
    auto unit=[](double X) { return static_cast<float>(std::clamp(X,0.,1.)); };
    // Height hints in metres, independent of live water or rain. A 12 cm
    // unmixed layer moves the balance halfway from stable to either end.
    // Never interpolate categorical substrate or lithology numbers.
    const double T=std::max(0.,double(S.TalusM));
    // Terra's mobile sediment already includes retained talus. Compare
    // the two disjoint fractions so a fresh slide can expose coarse rock.
    const double D=std::max(0.,double(S.SedimentM)-T);
    if (!std::isfinite(S.Hardness) || !std::isfinite(S.Bedrock) || !std::isfinite(S.Moisture) ||
        !std::isfinite(S.TalusM) || !std::isfinite(S.SedimentM))
        return {}; // reserved invalid sample, use the unmodified material
    return {unit(S.Hardness),unit(S.Bedrock),unit(S.Moisture),unit(.5+.5*(T-D)/(.12+T+D))};
}
}
