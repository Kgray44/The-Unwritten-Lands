#pragma once
#include "Aero.h"
namespace Kestrel {
// A bounded response to the pilot's digital input. The actual flight solver
// still determines lift, velocity, yaw and clearance; no artificial thrust.
inline double SteeringBlend(double Rate,int Strength,double Dt){
    if(Strength<=0)return 1.;
    return 1.-std::exp(-Rate*std::pow(2.,(50.-std::clamp(Strength,0,100))/35.)*Dt);
}
struct NaturalBank{
    double Value=0.;
    void Reset(){Value=0.;}
    double Step(double Target,double Dt,int Strength=50,bool Hold=false,double ActualBank=0.){
        if(!std::isfinite(Target)||!std::isfinite(Dt)||Dt<=0||Dt>.25){Reset();return 0.;}
        if(Hold&&std::isfinite(ActualBank)){Value=std::clamp(ActualBank/.75,-1.,1.);return Value;}
        Value+=(std::clamp(Target,-1.,1.)-Value)*SteeringBlend(7.,Strength,Dt);return Value;
    }
};
struct SteeringInput{double Pitch=0.,Bank=0.;bool operator==(const SteeringInput&)const=default;};
struct HoldAxes{bool Pitch=false,Bank=false;};
struct PilotHold{
    bool PitchUsed=false,BankUsed=false;
    void Reset(){PitchUsed=BankUsed=false;}
    HoldAxes Resolve(bool Mouse,bool AutoCenter,bool Folding,SteeringInput Input){
        if(Mouse||Folding){Reset();return {};}
        if(!std::isfinite(Input.Pitch)||!std::isfinite(Input.Bank)){Reset();return {};}
        const bool PitchActive=std::abs(Input.Pitch)>.001,BankActive=std::abs(Input.Bank)>.001;
        PitchUsed|=PitchActive;BankUsed|=BankActive;
        return {!AutoCenter&&PitchUsed&&!PitchActive,!AutoCenter&&BankUsed&&!BankActive};
    }
};

inline SteeringInput FlightControls(bool Mouse,double KeyPitch,double KeyBank,double ViewPitch,double ViewYaw,double NoseYaw){
    if(!Mouse)return {std::clamp(KeyPitch,-1.,1.),std::clamp(KeyBank,-1.,1.)};
    if(!std::isfinite(ViewPitch)||!std::isfinite(ViewYaw)||!std::isfinite(NoseYaw))return {};
    const double Error=std::remainder(ViewYaw-NoseYaw,2.*Pi);
    return {std::clamp(ViewPitch/(Pi/6.),-1.,1.),std::clamp(Error/(Pi/4.),-1.,1.)};
}
inline double CoordinatedTurnTrim(double Explicit,double Bank){
    // A little nose-down trim in a neutral-command bank preserves airspeed
    // by reducing camber/induced drag. Explicit pitch and flare retain priority.
    if(!std::isfinite(Explicit)||!std::isfinite(Bank))return 0.;
    if(std::abs(Explicit)>.001)return Explicit;
    return -.12*Smooth01(std::abs(Bank));
}
inline double LaunchYawFollow(double Age){return std::isfinite(Age)?Smooth01((Age-.70)/.70):0.;}
struct SuspendedLimbs{
    bool Valid=false;std::array<Vec,2> Thigh{},Calf{},UpperArm{},Forearm{};
};
inline SuspendedLimbs FlightLimbs(double Bank,double Flap,double Gust,double Seconds){
    if(!std::isfinite(Bank)||!std::isfinite(Flap)||!std::isfinite(Gust)||!std::isfinite(Seconds))return {};
    const auto Unit=[](Vec V){return V*(1./V.Length());};
    const double Turn=std::clamp(Bank/.75,-1.,1.),Brake=std::clamp(Flap/.66,-1.,1.),Air=std::clamp(Gust,0.,2.)*.5;
    const double Wave=std::sin(std::remainder(Seconds,10000.)*3.2)*(.025+.035*Air);
    SuspendedLimbs P;P.Valid=true;
    for(std::size_t I=0;I<2;++I){const double Side=I?1.:-1.,Load=Turn*Side;
        P.Thigh[I]=Unit({.21+.075*Load+.06*Brake+Side*Wave,Side*(.15+.035*Load),-.96});
        P.Calf[I]=Unit({-.20+.04*Load-.06*Brake+Side*Wave,Side*.06,-.98});
        P.UpperArm[I]=Unit({.22+.04*Brake,Side*(.28+.06*Load),-.91});
        P.Forearm[I]=Unit({.56+.10*Brake+.05*Load,-Side*.28,.74});
    }return P;
}
}
