#pragma once
#include "Aero.h"
namespace Kestrel {
inline constexpr double VarioMaxIntervalS=.125;
struct VarioReading {bool Valid=false;double ClimbMs=0,EnergyMs=0;};
// Approximate total-energy variometer: dh/dt + d(V_air²/2g)/dt.
// It measures aircraft-specific energy, never an authoritative updraft or
// future weather observation. A gust can change airspeed; invalid/hitch
// intervals reset the derivative instead of inventing a lift impulse.
struct VarioTone {bool Active=false;double Hz=0,IntervalS=0,DurationS=0,Gain=0;};
inline VarioTone VarioCue(double energy,int strength){
    if(!std::isfinite(energy)||strength<=0||strength>100||std::abs(energy)<.25)return {};
    const double level=std::clamp(std::abs(energy),.25,6.);
    if(energy>0)return {true,520.+level*85.,std::max(.24,.85-.10*level),.105,.12*strength/100.};
    return {true,std::max(155.,280.-level*18.),1.2,.16,.084*strength/100.};
}
class Variometer {
    bool HasPrevious=false,HasFilter=false;double LastSpeed=0,Climb=0,Energy=0;
public:
    void Reset(){HasPrevious=HasFilter=false;LastSpeed=Climb=Energy=0;}
    void Prime(double speed){
        Reset();
        if(std::isfinite(speed)&&speed>=0.&&speed<=100.){LastSpeed=speed;HasPrevious=true;}
    }
    VarioReading Step(double dt,double vertical,double speed,double down=Gravity){
        if(!std::isfinite(down)||down<=0.||!std::isfinite(dt)||dt<=0||dt>VarioMaxIntervalS||!std::isfinite(vertical)||std::abs(vertical)>100||!std::isfinite(speed)||speed<0||speed>100){Reset();return {};}
        if(!HasPrevious){HasPrevious=true;LastSpeed=speed;return {};}
        const double denominator=2*down*dt;
        if (!std::isfinite(denominator) || denominator<=0.) {Reset();return {};}
        const double raw=vertical+(speed*speed-LastSpeed*LastSpeed)/denominator;
        if (!std::isfinite(raw)) {Reset();return {};}
        const double compensated=std::clamp(raw,-15.,15.);
        LastSpeed=speed;
        if(!HasFilter){Climb=vertical;Energy=compensated;HasFilter=true;}
        const double alpha=1.-std::exp(-dt/.7);
        Climb+=alpha*(vertical-Climb);Energy+=alpha*(compensated-Energy);
        return {true,Climb,Energy};
    }
};

// The interval belongs to the two incoming samples. Never substitute the
// upcoming step. Pairing comes from the existing Living Air source check.
struct EnergyInstrument {
    Variometer Filter{};
    double Previous=-1.,LastZ=0.,LastEntry=0.,LastExit=0.,LastDown=0.;
    int Direction=0;
    void Reset(){*this={};}
    VarioReading Observe(double Time,bool Paired,double Vertical,double Speed,
                         double BodyZ,double ExitVertical,double Down){
        if(!std::isfinite(Time)||Time<0.||!(std::abs(Vertical)<=100.)||
           !(Speed>=0.&&Speed<=100.)||!(std::abs(BodyZ)<=1.e9)||
           !(std::abs(ExitVertical)<=100.)||!std::isfinite(Down)||Down<=0.){Reset();return {};}
        const double Elapsed=Time-Previous;
        const auto Remember=[&](){
            Previous=Time;LastZ=BodyZ;LastEntry=Vertical;LastExit=ExitVertical;LastDown=Down;
        };
        const auto Prime=[&](){
            Reset();Remember();Filter.Prime(Speed);return VarioReading{};
        };
        if(!Paired||!std::isfinite(Previous)||Previous<0.||!std::isfinite(Elapsed)||
           !(std::abs(LastZ)<=1.e9)||!(std::abs(LastEntry)<=100.)||!(std::abs(LastExit)<=100.)||Elapsed<=0.||Elapsed>VarioMaxIntervalS+1.e-9||
           Down!=LastDown)return Prime();

        // Differentiate both terms over the same completed movement interval.
        // The hinge point and the terrain can move independently of the pilot.
        // Reject displacement outside both the early impulse and distributed
        // acceleration envelopes. A correction must not ring the climb tone.
        const double Climb=(BodyZ-LastZ)/Elapsed;
        const double Low=std::min({LastEntry,LastExit,Vertical});
        const double High=std::max({LastEntry,LastExit,Vertical});
        constexpr double RoundingMs=1.e-5;
        if(!std::isfinite(Climb)||Climb<Low-RoundingMs||Climb>High+RoundingMs)return Prime();
        Remember();
        const auto Reading=Filter.Step(std::min(Elapsed,VarioMaxIntervalS),Climb,Speed,Down);
        if(!Reading.Valid){Reset();return {};}
        // Enter either sound at 0.4 m/s. Exit below the quieter threshold.
        if(Reading.EnergyMs>=.4)Direction=1;
        else if(Reading.EnergyMs<=-.4)Direction=-1;
        else if(Direction*Reading.EnergyMs<.25)Direction=0;
        return Reading;
    }
};

}
