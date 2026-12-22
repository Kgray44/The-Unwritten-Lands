#pragma once
#include <cmath>
namespace Kestrel {
// Local, short-lived practice intent. No ground force and no persistent grant.
struct LaunchLatch
{
    double Remaining=0;
    bool Armed() const {return Remaining>0;}
    void Cancel(){Remaining=0;}
    void Toggle(){Remaining=Armed()?0.:8.;}
    bool Advance(double Dt,bool Airborne,bool Allowed,bool Clear)
    {
        if(!Armed())return false;
        if(!Allowed||!std::isfinite(Dt)||Dt<=0||Dt>.25){Cancel();return false;}
        Remaining-=Dt;
        if(Remaining<=0){Cancel();return false;}
        if(!Airborne)return false;
        Cancel();
        return Clear;
    }
};
}
