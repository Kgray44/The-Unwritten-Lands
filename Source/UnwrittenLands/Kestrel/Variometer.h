#pragma once
#include "Aero.h"
namespace Kestrel {
struct VarioReading {bool Valid=false;double ClimbMs=0,EnergyMs=0;};
// Approximate total-energy variometer: dh/dt + d(V_air²/2g)/dt.
// It measures aircraft-specific energy, never an authoritative updraft or
// future weather observation. A gust can change airspeed; invalid/hitch
// intervals reset the derivative instead of inventing a lift impulse.
class Variometer {
    bool HasPrevious=false,HasFilter=false;double LastSpeed=0,Climb=0,Energy=0;
public:
    void Reset(){HasPrevious=HasFilter=false;LastSpeed=Climb=Energy=0;}
    VarioReading Step(double dt,double vertical,double speed){
        if(!std::isfinite(dt)||dt<=0||dt>.125||!std::isfinite(vertical)||std::abs(vertical)>100||!std::isfinite(speed)||speed<0||speed>100){Reset();return {};}
        if(!HasPrevious){HasPrevious=true;LastSpeed=speed;return {};}
        const double compensated=std::clamp(vertical+(speed*speed-LastSpeed*LastSpeed)/(2*Gravity*dt),-15.,15.);
        LastSpeed=speed;
        if(!HasFilter){Climb=vertical;Energy=compensated;HasFilter=true;}
        const double alpha=1.-std::exp(-dt/.7);
        Climb+=alpha*(vertical-Climb);Energy+=alpha*(compensated-Energy);
        return {true,Climb,Energy};
    }
};
}
