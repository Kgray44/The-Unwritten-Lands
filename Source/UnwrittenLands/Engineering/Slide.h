#pragma once
#include <cmath>

namespace Ingenuity
{
// Exact critically damped response between target changes. Carry velocity
// through a reversal. Snap to rest only below the resolution of the guide.
struct Slide
{
    double At=0.,Rate=0.;
    bool Moving(double Target) const {return At!=Target || Rate!=0.;}
    void To(double Target,double Frequency,double Dt)
    {
        if (!Moving(Target) || Dt<=0.) return;
        const double Error=At-Target, B=Rate+Frequency*Error, E=std::exp(-Frequency*Dt);
        At=Target+(Error+B*Dt)*E;
        Rate=(Rate-Frequency*B*Dt)*E;
        if (std::abs(At-Target)<.0005 && std::abs(Rate)<.01) {At=Target;Rate=0.;}
    }
};
}
