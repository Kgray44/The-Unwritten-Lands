#pragma once
#include "PracticeLaunch.h"
#include "Aero.h"
#include "NaturalFlight.h"
namespace Kestrel {
// Maximum effective incidence at a controlled load. This does not clamp
// physical velocity or force: the pilot's camber/trim command is limited
// before the existing aerodynamic solver evaluates the actual air state.
inline double FlareTrimLimit(const Rig& R,double Speed,double Density)
{
    if(!ValidRig(R)||!std::isfinite(Speed)||Speed<1||!std::isfinite(Density)||Density<.3||Density>1.6)return -.28;
    const double CL=1.42*R.MassKg*Gravity/(.5*Density*Speed*Speed*R.AreaM2);
    double L=0.,H=.252;
    for(int I=0;I<24;++I){const double M=(L+H)*.5;if(Evaluate(R.Curve,M).CL<=CL)L=M;else H=M;}
    return std::clamp((L-.14)/.32,-.28,.36);
}
// Game-practice variable-camber control. The established solver's pitch
// channel represents effective trim; the shared carrier separately renders
// a bounded fraction of it. The flap remains independently articulated and
// carries drag; trim compensation limits excess lift at speed.
// Use terrain-relative closure, not altitude alone. Ordinary slow arrivals
// retain the original late flare; faster uphill approaches get enough lead
// for bounded aerodynamic braking, without an invented landing impulse.
inline double FlareLeadSeconds(double closing){return std::clamp(.36+std::max(0.,-closing-3.)*.22,.36,1.8);}
inline bool FlareApproachReady(double height,double speed,double closing){
    return std::isfinite(height)&&std::isfinite(speed)&&std::isfinite(closing)&&height>0.&&speed>8.5&&closing<-.15&&
        height<=std::clamp(-closing*(FlareLeadSeconds(closing)+.35),5.,22.);
}
struct PracticeSurface
{
    double Command=0,FlareRemaining=0,Approach=0,Angle=0,RecoveryRemaining=0,LaunchMousePitch=0;
    bool Flaring=false,Spent=false,LandingArmed=false,AdaptiveApproach=false,RecoveryActive=false,DiveReady=false;
    void Reset(){Command=FlareRemaining=Approach=Angle=RecoveryRemaining=LaunchMousePitch=0;Flaring=Spent=LandingArmed=AdaptiveApproach=RecoveryActive=DiveReady=false;}
    double Deflection()const{return Angle;}
    // Inherited sprint W does not command a pitch attitude. Its release
    // must not arm the pilot hold latch at the launch nose-up angle.
    double PitchInputForHold(double Input)const{return Input<0.&&!DiveReady?0.:Input;}
    // The direct-player Sparrow has lower attached-flow flap drag for a more
    // generous kinetic-to-potential exchange, while an explicit landing flare
    // retains its existing braking. Post-stall drag remains in the actual polar.
    double ExtraDrag(bool PlayerAuthority=false)const{return (Flaring?.16:PlayerAuthority?.015:.035)*Smooth01(std::max(0.,Angle)/(38.*Pi/180.));}
    double Step(double Input,double HeightM,double AirspeedMs,double SinkMs,double Dt,bool Loaded,const Rig* R=nullptr,double Density=1.2,double Bank=0.,int Strength=50,bool Hold=false,bool PlayerAuthority=false,bool Mouse=false)
    {
        if(!std::isfinite(Input)||!std::isfinite(HeightM)||!std::isfinite(AirspeedMs)||!std::isfinite(SinkMs)||!std::isfinite(Dt)||Dt<=0||Dt>.25){Reset();return 0;}
        // The sprint key held at liftoff retains ordinary cruise trim. Once
        // released, a deliberate fresh W/downward mouse command permits
        // a substantially deeper dive; positive input is still independent.
        if(!Loaded){DiveReady=false;LaunchMousePitch=Input;}
        else if(Input>=-.08||(PlayerAuthority&&Mouse&&std::abs(Input-LaunchMousePitch)>.07))DiveReady=true;
        const double ManualPitch=Input<0.&&DiveReady?std::clamp(Input,-1.,0.)*.52:
            PlayerAuthority&&Input<0.?0.:PracticePitch(Input);
        const bool Held=Input>.5,Near=Loaded&&HeightM>0&&(HeightM<5.||FlareApproachReady(HeightM,AirspeedMs,SinkMs));
        if(!Held||!Loaded){Spent=LandingArmed=AdaptiveApproach=RecoveryActive=false;FlareRemaining=RecoveryRemaining=0;}
        // The first version immediately changed W trim to neutral when S
        // armed a flare. At 21 m/s this doubled lift and ballooned/stalled.
        // Freeze the already stable approach command until contact is imminent.
        if(Held&&Near&&!LandingArmed){LandingArmed=true;Approach=Command;AdaptiveApproach=SinkMs< -3.8;}
        // Low wing loading settles more gently: a late, short-flap landing avoids dissipating lift while still above the ground.
        const bool LateLowEnergy=R&&R->MassKg/R->AreaM2<7.5&&SinkMs> -3.8&&AirspeedMs<15.;
        if(Held&&Near&&!Spent&&AirspeedMs>8.5&&SinkMs<-.15&&
           (HeightM<=(LateLowEnergy?.26:.65)||HeightM/std::max(.5,-SinkMs)<=(LateLowEnergy?.22:FlareLeadSeconds(SinkMs)))){
            Spent=true;FlareRemaining=std::max(.42,FlareLeadSeconds(SinkMs)+.06);if(AdaptiveApproach)RecoveryRemaining=8.;
        }
        if(!Held||!Loaded||AirspeedMs<=8.5||HeightM<=0)FlareRemaining=RecoveryRemaining=0.;
        // Preserve kinetic energy for the final descent when the first
        // fast-closure pulse has already arrested most of the sink above
        // contact. Shallow late flares retain their original fixed pulse.
        if(AdaptiveApproach&&Spent&&FlareRemaining>0.&&HeightM>3.&&SinkMs>=-2.&&AirspeedMs>12.)FlareRemaining=0.;
        const bool Pulse=FlareRemaining>0.;RecoveryActive=!Pulse&&AdaptiveApproach&&Spent&&RecoveryRemaining>0.;
        Flaring=Pulse||RecoveryActive;
        const double Limit=R?FlareTrimLimit(*R,AirspeedMs,Density):.36;
        // Fast approaches can arrest the sink before touchdown. Returning to
        // the original dive angle while S is still held undoes that real
        // braking (seen in native 238). Follow with a finite, load-limited
        // approach trim based on terrain closure; never repeat the pulse.
        const double RecoveryTrim=std::min(Limit,std::clamp(.12+.10*(std::max(0.,-SinkMs)-1.),-.03,.36));
        const double Target=Hold?Command:Pulse?std::min(.36,Limit):RecoveryActive?RecoveryTrim:LandingArmed?Approach:PlayerAuthority?ManualPitch:CoordinatedTurnTrim(ManualPitch,Bank);
        const double Visual=Hold?Angle:Pulse?38.*Pi/180.:RecoveryActive?8.*Pi/180.:Target<0?Target/.28*(18.*Pi/180.):Target/.36*(38.*Pi/180.);
        const double Blend=(Flaring||LandingArmed)?1.-std::exp(-15.*Dt):SteeringBlend(15.,Strength,Dt);
        Command+=(Target-Command)*Blend;Angle+=(Visual-Angle)*Blend;
        Command=std::clamp(Command,-.52,.36);
        FlareRemaining=std::max(0.,FlareRemaining-Dt);if(RecoveryActive)RecoveryRemaining=std::max(0.,RecoveryRemaining-Dt);
        return Command;
    }
};
}
