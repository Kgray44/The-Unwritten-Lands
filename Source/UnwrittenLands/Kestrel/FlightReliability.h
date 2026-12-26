#pragma once
#include "Aero.h"
namespace Kestrel {
struct TimeBudget {bool Valid=false,Paused=false;double SimulationSeconds=0,ForceScale=0;};
// CharacterMovement owns displacement and gravity. In a long renderer frame,
// permit only a conservative bounded aerodynamic/control interval; scale the
// native force so the engine consumes that single impulse, not a catch-up
// loop at stale velocity. No folding merely because a normal hitch occurred.
inline TimeBudget FlightBudget(double actual){
    if(!std::isfinite(actual)||actual<0||actual>1.)return {};
    if(actual==0)return {true,true,0,0};
    const double accepted=std::min(actual,.125);
    return {true,false,accepted,accepted/actual};
}
struct Landing {bool Valid=false,Gentle=false;double NormalImpactMs=0,TangentialMs=0,SlopeDeg=0;};
inline Landing LandingResponse(Vec velocity,Vec baseVelocity,Vec normal){
    if(!velocity.Finite(200)||!baseVelocity.Finite(100)||!normal.Finite(2)||normal.z<=0)return {};
    const double length=normal.Length();if(length<.95||length>1.05)return {};
    normal=normal*(1./length);const auto relative=velocity-baseVelocity;
    const double signedNormal=relative.Dot(normal),impact=std::max(0.,-signedNormal);
    const double tangent=(relative-normal*signedNormal).Length();
    return {true,impact<=2.5,impact,tangent,std::acos(std::clamp(normal.z,0.,1.))*180./Pi};
}
}
