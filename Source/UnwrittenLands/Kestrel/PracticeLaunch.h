#pragma once
#include <cmath>
#include <algorithm>
namespace Kestrel {
// W remains an intuitive forward/dive input on the practice rig. Full
// manual laboratory pitch can deliberately stall, but holding travel input
// must not command sustained negative incidence on the equipped glider.
inline double PracticePitch(double Input){return std::isfinite(Input)?std::clamp(Input,-1.,1.)*.28:0.;}
// Local, short-lived practice intent. No ground force and no persistent grant.
struct LaunchLatch
{
    double Remaining=0;
    double AirborneSeconds=0;
    bool Armed() const {return Remaining>0;}
    bool WaitingForClearance() const {return Armed()&&AirborneSeconds>0;}
    void Cancel(){Remaining=0;AirborneSeconds=0;}
    void Toggle(){if(Armed())Cancel();else{Remaining=8.;AirborneSeconds=0;}}
    bool Advance(double Dt,bool Airborne,bool Allowed,bool Clear)
    {
        if(!Armed())return false;
        if(!Allowed||!std::isfinite(Dt)||Dt<=0||Dt>.25){Cancel();return false;}
        Remaining-=Dt;
        if(Remaining<=0){Cancel();return false;}
        if(!Airborne){if(WaitingForClearance())Cancel();return false;}
        // Permit only a short window to clear the ground at ordinary takeoff.
        // No lift, deployment, or authority is granted before full clearance.
        AirborneSeconds+=Dt;
        if(AirborneSeconds>.45){Cancel();return false;}
        if(!Clear)return false;
        Cancel();
        return true;
    }
};
}
