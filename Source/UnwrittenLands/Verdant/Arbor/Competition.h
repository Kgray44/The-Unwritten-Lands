#pragma once
#include "Canopy.h"

// A46 only after complete validation of all three shapes in an already
// admitted wide 101 stand. Use the parent shape for physical, CrownBands
// and ShedPoints lookup. Never alter the stand selector, weather or anchors.
// Failed or pending replacement keeps the entire resident Canopy101 set.
namespace Verdant::Arbor::Stand
{
inline constexpr SpireCrown Competition101[]={
    {0,"SM_Competition_Pennon",{24128,6685,2371,436}},
    {1,"SM_Competition_Drape",{25566,7197,2527,452}},
    {2,"SM_Competition_Saddle",{25176,7086,2544,464}}
};
}
