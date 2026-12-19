#pragma once
#include "Hillside.h"
#include "SpireCrown.h"

namespace Verdant::Arbor::Stand
{
// A31 after acceptance of 101. Both hillside and ordinary use the same
// SpireFor slot, even when the previous display drew only one shape.
// If the set fails validation keep the complete prior display, including
// Hillside support for its own rows. Never replace physical identity.
inline constexpr SpireCrown Canopy101[] = {
    {0,"SM_Canopy_Pennon",{24128,6685,2371,436}},
    {1,"SM_Canopy_Drape",{25566,7197,2527,452}},
    {2,"SM_Canopy_Saddle",{25176,7086,2544,464}}
};

// Display bounds in local cm, including 35/35/8 deformation. The old
// asymmetrical Spire art box is too narrow. Root and spacing are radial.
inline constexpr int CanopyMinCm[3]={-276,-276,-85};
inline constexpr int CanopyMaxCm[3]={276,276,1124};
static_assert(Hillside::Spire.CrownM==2.91 && Hillside::Spire.RootM==1.15);
}
