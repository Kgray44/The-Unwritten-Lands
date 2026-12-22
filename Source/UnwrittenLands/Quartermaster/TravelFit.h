#pragma once

#include <array>
#include <cstdint>

namespace Quartermaster
{
using Extents = std::array<std::int32_t,3>;
struct PackLimits
{
    std::int64_t MassGrams;
    std::int64_t VolumeCm3;
    Extents OpeningMm;
    Extents BayMm;
    bool operator==(const PackLimits&) const = default;
};
struct PackedForm { std::int64_t MassGrams; std::int64_t VolumeCm3; Extents EnvelopeMm; bool operator==(const PackedForm&) const = default; };
struct PackedLoad { std::int64_t MassGrams=0; std::int64_t VolumeCm3=0; };
enum class Fit : std::uint8_t { Fits, Invalid, Mass, Volume, Aperture, Bay };

inline bool Positive(const Extents& E) { return E[0]>0 && E[1]>0 && E[2]>0; }

inline Fit AssessFit(const PackLimits& P, const PackedLoad& L, const PackedForm& F)
{
    if (P.MassGrams<=0 || P.VolumeCm3<=0 || !Positive(P.OpeningMm) || !Positive(P.BayMm) ||
        F.MassGrams<=0 || F.VolumeCm3<=0 || !Positive(F.EnvelopeMm) ||
        L.MassGrams<0 || L.MassGrams>P.MassGrams || L.VolumeCm3<0 || L.VolumeCm3>P.VolumeCm3)
        return Fit::Invalid;
    if (F.MassGrams>P.MassGrams-L.MassGrams) return Fit::Mass;
    if (F.VolumeCm3>P.VolumeCm3-L.VolumeCm3) return Fit::Volume;
    constexpr std::array<std::array<std::size_t,3>,6> Rotations{{
        {0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}
    }};
    bool ClearsOpening=false;
    for (const auto& R : Rotations)
    {
        bool Entry=true, Stowed=true;
        for (std::size_t I=0; I<3; ++I)
        {
            Entry=Entry && F.EnvelopeMm[R[I]]<=P.OpeningMm[I];
            Stowed=Stowed && F.EnvelopeMm[R[I]]<=P.BayMm[I];
        }
        ClearsOpening=ClearsOpening || Entry;
        if (Entry && Stowed) return Fit::Fits;
    }
    return ClearsOpening ? Fit::Bay : Fit::Aperture;
}

// Smoothstep from 100% to 150% of comfort mass. The caller clamps the
// movement effect independently; a result of one does not mean immobility.
inline double ComfortLoss(std::int64_t CarriedGrams, std::int64_t ComfortableGrams)
{
    if (ComfortableGrams<=0 || CarriedGrams<=ComfortableGrams) return 0;
    const auto Delta=CarriedGrams-ComfortableGrams;
    const double X=2.0*static_cast<double>(Delta)/static_cast<double>(ComfortableGrams);
    return X>=1 ? 1 : X*X*(3-2*X);
}
}
