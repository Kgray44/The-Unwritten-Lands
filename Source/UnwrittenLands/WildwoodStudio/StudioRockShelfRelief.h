#pragma once
#include <algorithm>
#include <cmath>
namespace WildwoodStudio {
// A bounded genuine physical relief field for a NEW optional Studio terrain
// revision, not the current visual twin or a shader displacement. Supports
// stable exposed dry slopes only, with continuous transitions and zero near
// wet/highly steep terrain. Amplitude is approximate geological relief, not
// a reconstruction of the scanned height or exact bedrock.
inline double StudioShelfSmooth(double lo,double hi,double x)
{
    const double q=std::clamp((x-lo)/(hi-lo),0.,1.);return q*q*(3.-2.*q);
}
inline double StudioRockShelfRelief(double grade,double clearance,double drain,double patch,double broad,double fine)
{
    const double exposure=StudioShelfSmooth(.31,.52,grade)*(1.-StudioShelfSmooth(.82,1.10,grade));
    const double dry=StudioShelfSmooth(2.,4.5,clearance)*StudioShelfSmooth(8.,16.,drain);
    const double coherent=StudioShelfSmooth(.05,.70,patch);
    // Nonnegative shoulders with shallow clearings; 0.24m max geometry.
    // Broad/fine noise are normalized correlated fields, not vertex randomness.
    return .24*exposure*dry*coherent*std::clamp(.67*broad+.33*fine,0.,1.);
}
}
