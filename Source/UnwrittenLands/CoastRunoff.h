#pragma once
#include <algorithm>

namespace Coast
{
// Relative to the fitted dry profile. The existing wet-speed increase
// is calibrated at 24 cm of water. Three cm of rise adds 12.5% area
// at that reference depth. Keep that supply through every section.
inline double Supply(double wet)
{
    return (1.+.2*wet)*(1.+.125*wet);
}

// Below 11 cm the material's blue channel fades the 3 cm rise with depth.
// Store this ratio in the first component of the second UV set.
inline double WetAreaGain(double depthMetres)
{
    return .03/std::max(.11,depthMetres);
}

inline double ChannelScale(double wet,double areaGain)
{
    return Supply(wet)/(1.+wet*areaGain);
}
}
