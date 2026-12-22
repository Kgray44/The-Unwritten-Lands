#pragma once
#include "PracticeLaunch.h"
#include "Aero.h"
namespace Kestrel {
// Game-practice variable-camber control. The established solver's pitch
// channel represents effective trim rather than the visible rigid spine angle.
// Positive deflection lowers the actual trailing edge; no extra energy,
// velocity, gravity or landing authority is introduced.
struct PracticeSurface
{
    double Command=0,FlareRemaining=0;
    bool Flaring=false,Spent=false;
    void Reset(){Command=0;FlareRemaining=0;Flaring=Spent=false;}
    double Deflection()const{return Command<0?Command/.28*(18.*Pi/180.):Command/.36*(38.*Pi/180.);}
    double Step(double Input,double HeightM,double AirspeedMs,double SinkMs,double Dt,bool Loaded)
    {
        if(!std::isfinite(Input)||!std::isfinite(HeightM)||!std::isfinite(AirspeedMs)||!std::isfinite(SinkMs)||!std::isfinite(Dt)||Dt<=0||Dt>.25){Reset();return 0;}
        const bool Held=Input>.5,Near=Loaded&&HeightM>0&&HeightM<5.;
        if(!Held||!Loaded){Spent=false;FlareRemaining=0;}
        // Holding S near ground arms a short flare at predicted contact, not
        // at arbitrary height. A one-shot dwell prevents a prolonged flare
        // ballooning into a stall. No energy is added to the solver.
        if(Held&&Near&&!Spent&&AirspeedMs>8.5&&SinkMs<-.15&&
           (HeightM<=.65||HeightM/std::max(.5,-SinkMs)<=.36)){
            Spent=true;FlareRemaining=.42;
        }
        if(!Held||!Loaded||AirspeedMs<=8.5||HeightM<=0)FlareRemaining=0;
        Flaring=FlareRemaining>0.;
        const double Target=Flaring?.36:Near&&Held?0.:PracticePitch(Input);
        Command+=(Target-Command)*(1.-std::exp(-15.*Dt));
        Command=std::clamp(Command,-.28,.36);
        FlareRemaining=std::max(0.,FlareRemaining-Dt);
        return Command;
    }
};
}
