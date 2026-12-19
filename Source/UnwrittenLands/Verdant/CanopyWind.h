#pragma once

namespace Verdant::Wildwood
{
// Transfer only the amplitude presented to the crown materials. The three
// spatial gust bands use the normalized heading and clock. Neither changes.
// Approach the authored 16 m/s ceiling smoothly, preserving true calm.
inline double CrownGain(double Speed, double Flex)
{
    if (!(Speed>=.001 && Speed<16. && Flex>0.)) return 1.;
    const double Rest=1.-Speed/16.;
    return 1.+(Flex<1. ? Flex : 1.)*Rest*(1.+Rest);
}
}
