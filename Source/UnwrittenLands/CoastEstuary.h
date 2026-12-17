#pragma once
#include "CoastSwash.h"

namespace Coast
{
// Metres above the undisturbed ocean mesh. At the outlet the stream
// tucks under the moving sea. Away from shore only runoff changes Z.
inline double MouthShift(double d,double z,double rise,double swashZ)
{
    // MOUTH_BEGIN
    const double contact=Ramp(-.69,-.025,d);
    return Mix(rise,swashZ-.058-z,contact);
    // MOUTH_END
}
}
