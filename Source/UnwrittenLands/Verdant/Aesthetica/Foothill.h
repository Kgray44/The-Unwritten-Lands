#pragma once

#include "Watershed.h"
#include <optional>

namespace Verdant::Aesthetica::Foothill
{
// Presentation only. One signed island frame for the whole edition. All
// incident tiles, including both edges of a bank refinement, use the same
// final Ground::Sample and the same resolved V5 community at a shared XY.
inline constexpr int ExtentM=1024, TileM=64, PitchM=1, CanopyPitchM=2;
inline constexpr int CanopySide=2*ExtentM/CanopyPitchM+1;
inline constexpr int CanopyBytes=CanopySide*CanopySide*4;
static_assert(CanopySide==1025 && CanopyBytes==4202500);

struct Channels
{
    float Woods,Meadow; // UV0 potential only. No claim of an accepted tree.
    FWatershed Site;    // UV2/3. Leave UV1, RGB, response and elevation intact.
};

namespace Detail
{
template<class Site>
inline std::optional<Channels> Encode(const Site& S,double Woods,double Meadow)
{
    auto Unit=[](double X){return X>=0. && X<=1.;};
    if (!(std::abs(S.X)<=ExtentM && std::abs(S.Y)<=ExtentM &&
          std::isfinite(S.ElevationM) && std::isfinite(S.BankM) && std::isfinite(S.CoastM) &&
          Unit(S.Hardness) && Unit(S.Bedrock) && Unit(S.Moisture) &&
          S.TalusM>=0. && S.SedimentM>=0. && std::isfinite(S.TalusM+S.SedimentM) &&
          Unit(Woods) && Unit(Meadow))) return {};
    const auto Fields=Watershed(S);
    // All zero is the existing opt-out sentinel used by the ground graph.
    if (!(Fields.Hardness+Fields.Bedrock+Fields.Moisture+Fields.Deposit>=.0001f)) return {};
    return Channels{static_cast<float>(Woods),static_cast<float>(Meadow),Fields};
}
}

// Pass District::Pressure(*C) after a successful District::Sample. Never
// replace missing terrestrial community data with a made-up habitat.
template<class Site,class Stand>
inline std::optional<Channels> Pack(const Site& S,const Stand& H)
{
    if (!(S.ElevationM>0. && S.CoastM>=0. && S.BankM>=0.)) return {};
    return Detail::Encode(S,H.Enclosure,H.Open);
}

// Sea and wetted channel have no V5 community. Retain the V1 mineral and
// sediment fields here, even inside the water footprint. UV1 stays authoritative.
template<class Site>
inline std::optional<Channels> Submerged(const Site& S)
{
    if (!(S.ElevationM<=0. || S.CoastM<0. || S.BankM<0.)) return {};
    return Detail::Encode(S,0.,0.);
}

// Pixel centres for a single clamped, bilinear, linear RGBA8 view. A tile
// owns 32 intervals and shares its last sample with the next tile. Do not
// stretch a local 33x33 tile across the material or clamp at a tile edge.
inline constexpr double CanopyUV(double SignedMetres)
{
    return ((std::clamp(SignedMetres,-double(ExtentM),double(ExtentM))+ExtentM)/CanopyPitchM+.5)/CanopySide;
}
}
