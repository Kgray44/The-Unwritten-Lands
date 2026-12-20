#pragma once
#include <cstdint>

namespace Ingenuity::Forge::Copper
{
// Nominal workshop stock at room temperature, not a building wire
// safety code. Jacket includes the braid. Only metal conducts current.
enum class Grade : std::uint8_t { Fine,Standard,Heavy };
struct Section
{
    double AreaMM2,DiameterMM,Bend,WindAreaPerKg;
    constexpr double RadiusCm() const {return DiameterMM/20.;}
};
inline constexpr Section StockFor(Grade Type)
{
    switch (Type)
    {
    case Grade::Fine:     return {.50,5.6,.14,.133};
    case Grade::Standard: return {.86,7.8,.25,.105};
    case Grade::Heavy:    return {2.50,10.4,.50,.076};
    default: return {};
    }
}
inline constexpr double ResistivityOhmM=1.72e-8,AreaM2=.86e-6;
inline constexpr double LeadOhmPerM=ResistivityOhmM/AreaM2;
inline constexpr double OhmsPerM(Grade Type)
{
    if (Type==Grade::Standard) return LeadOhmPerM;
    const double Area=StockFor(Type).AreaMM2;
    return Area>0. ? ResistivityOhmM*1.e6/Area : 0.;
}
}
