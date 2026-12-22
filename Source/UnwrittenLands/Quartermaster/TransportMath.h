#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <span>

namespace Quartermaster
{
struct CargoLoad { std::uint64_t Instance; std::int64_t Grams, ForeMm; };
struct LoadBalance { bool Valid=false; std::int64_t GrossGrams=0, GramMillimeters=0; };

// Coarse fixture inputs only; host passes secured, unique cargo in the same
// body frame, with base mass centered at zero. This does not apply hull forces.
inline LoadBalance LongitudinalLoad(std::int64_t BaseGrams,std::span<const CargoLoad> Cargo)
{
    constexpr std::int64_t MaxMass=1000000000, MaxOffset=100000000;
    if (BaseGrams<=0 || BaseGrams>MaxMass || Cargo.size()>256) return {};
    LoadBalance R{true,BaseGrams,0};
    for (std::size_t I=0; I<Cargo.size(); ++I)
    {
        const auto& C=Cargo[I];
        if (!C.Instance || C.Grams<=0 || C.Grams>MaxMass-R.GrossGrams ||
            C.ForeMm < -MaxOffset || C.ForeMm>MaxOffset) return {};
        for (std::size_t J=0; J<I; ++J) if (Cargo[J].Instance==C.Instance) return {};
        R.GrossGrams+=C.Grams;
        R.GramMillimeters+=C.Grams*C.ForeMm;
    }
    return R;
}

struct Resupply { bool Valid=false; std::int64_t Dispatch=0, Outstanding=0; };
// Inputs use one unit. Caller must perform a fresh, idempotent claim and
// receiver capacity hold before dispatch. A forecast never moves stock.
inline Resupply ProposeResupply(std::int64_t Free,std::int64_t Inbound,std::int64_t Low,
    std::int64_t Target,std::int64_t Surplus,std::int64_t Capacity)
{
    if (Free<0 || Inbound<0 || Low<0 || Target<=0 || Low>Target || Surplus<0 ||
        Capacity<0 || Inbound>std::numeric_limits<std::int64_t>::max()-Free) return {};
    const auto Projected=Free+Inbound;
    const auto Need=Target>Projected ? Target-Projected : 0;
    const auto Offer=Projected<Low ? std::min({Need,Surplus,Capacity}) : 0;
    return {true,Offer,Need-Offer};
}
}
