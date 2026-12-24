#pragma once
#include "../Kestrel/Aero.h"
namespace Atmosphere {
struct Power {bool Valid=false;double WindW=0.,RelativeW=0.,NetW=0.;};
// Force is the actual aerodynamic force in newtons; both velocities are SI.
// F dot ground velocity = F dot relative air velocity + F dot wind velocity.
// Drag dissipates relative motion; moving atmosphere can supply real work.
inline Power AirPower(Kestrel::Vec force,Kestrel::Vec ground,Kestrel::Vec wind){
    if(!force.Finite(1e7)||!ground.Finite(200.)||!wind.Finite(60.))return {};
    return {true,force.Dot(wind),force.Dot(ground-wind),force.Dot(ground)};
}
struct AirEnergyLedger {double WindJ=0.,RelativeJ=0.,NetJ=0.,AcceptedSeconds=0.;
    bool Add(Power p,double dt){
        if(!p.Valid||!std::isfinite(dt)||dt<0.||dt>.125||!std::isfinite(p.WindW)||!std::isfinite(p.RelativeW)||!std::isfinite(p.NetW))return false;
        WindJ+=p.WindW*dt;RelativeJ+=p.RelativeW*dt;NetJ+=p.NetW*dt;AcceptedSeconds+=dt;return true;
    }
};
}
