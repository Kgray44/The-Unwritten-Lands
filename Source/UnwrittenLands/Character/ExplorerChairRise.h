#pragma once

#include <algorithm>
#include <cmath>

namespace ExplorerChair
{
// A local visual release, never an extension of a use, ticket or seat.
struct FRise
{
    double From=0., Last=0., Remaining=0.;
    static constexpr double Duration=.32;

    void Sit(double Now,double Weight)
    {
        From=std::clamp(Weight,0.,1.);
        Last=Now;
        Remaining=Duration;
    }

    double Advance(double Now,double Distance,double Speed,bool Continuous,double Frame=0.)
    {
        const double Dt=Now-Last;
        // Destination changes, lost poses, large simulation gaps and
        // airborne transitions invalidate the sampled local pose.
        // A captured game frame can take longer than 100 ms. Accept it
        // only if its own delta accounts for the full interval. Several
        // skipped evaluations or a long hitch still cancel the pose.
        const bool SingleFrame=Dt<=.18 && Frame>0. && std::abs(Dt-Frame)<.0025;
        if (!Continuous || !(From>0.) || !(Dt>=0. && (Dt<=.1 || SingleFrame)) ||
            !(Speed>=0. && Speed<=1500.) || !(Distance>=0. && Distance<=5.+(Speed+100.)*Dt))
        {
            *this={};
            return 0.;
        }
        Last=Now;
        Remaining=std::max(0.,Remaining-Dt);
        const double T=Remaining/Duration;
        return From*T*T*(3.-2.*T);
    }
};
}
