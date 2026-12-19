#pragma once
#include "Canopy.h"
#include "ShedPoints.h"

namespace Verdant::Arbor::Escarpment
{
// Fresh steep soil only. Uniform scale and upright yaw at the exact
// support point. Check all intersecting faces across CrownM, including
// any coarse fallback, with positioning error added to the disk.
// Require the entire matching set before granting new bodies. Never
// substitute ordinary art or inherit the old vertical occupancy bands.
inline constexpr auto Spire=[] {
    auto F=Hillside::Spire;
    F.MaxGrade=.95;
    F.ReliefM=1.0925;
    F.ClearanceM=4.48;
    return F;
}();
inline constexpr Stand::SpireCrown Forms[]={
    {0,"SM_Escarpment_Pennon",{24128,6685,2371,436}},
    {1,"SM_Escarpment_Drape",{25566,7197,2527,452}},
    {2,"SM_Escarpment_Saddle",{25176,7086,2544,464}}
};
inline constexpr int MinCm[]={-276,-276,-162}, MaxCm[]={276,276,1124};
inline constexpr ShedPoints::Profile Seats[]={
    {101,"SM_Escarpment_Pennon",{{2.23151,.09580,5.25367},{.46093,2.34704,5.62911},{-2.21054,.26307,5.42409},{.49946,-2.33162,5.54664}}},
    {101,"SM_Escarpment_Drape",{{2.23703,.41891,5.30801},{-.64316,2.22265,5.22455},{-2.31162,.34153,5.44519},{-.21114,-2.29227,5.34358}}},
    {101,"SM_Escarpment_Saddle",{{2.36054,.12157,5.45875},{-.62620,2.29316,5.58363},{-2.29012,.09524,5.23221},{.35996,-2.21676,5.40376}}}
};
static_assert(Spire.CrownM==2.91 && Spire.RootM==1.15 && Spire.MinScale==.90);
}
