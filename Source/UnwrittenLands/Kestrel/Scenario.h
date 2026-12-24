#pragma once
#include "FlightState.h"
namespace Kestrel
{
// Standalone scenario fixture: consumes the production force and deployment
// functions. Gravity/flat contact are test-world owners only. Unreal uses
// its existing CharacterMovement, not this integrator.
struct Scenario
{
    double InitialHeightM=0;
    Vec InitialVelocity{},Wind{};
    double DeployAtSeconds=0,Bank=0;
    bool Deploy=true;
    double Pitch=0,FoldAtSeconds=-1,ReopenAtSeconds=-1;
    bool InitiallyLoaded=false; // only a pre-qualified test fixture, never player authority
    Attitude InitialWing{};
    double Density=1.2; // fixture-supplied air density, kg/m^3
    unsigned HitchEveryFrames=0; // fixture only; add 125 ms on the specified presentation interval
};
struct FlightPoint
{
    double Seconds=0,Open=0;
    Vec Position{},Velocity{};
    Attitude Wing{};
    ForceSample Aero{};
    double EnergyJ=0,AirWorkJ=0;
};
struct FlightResult
{
    bool Valid=false,Landed=false;
    double Time=0,LoadedSeconds=0,MaxEnergyResidualJ=0,MaxLoad=0,AirWorkJ=0;
    Vec Position{},Velocity{};
};
struct NoTrace {void operator()(const FlightPoint&)const{}};
struct ConstantAir {Vec operator()(Vec,double,Vec Wind)const{return Wind;}};
struct ConstantControls {Controls operator()(double,Vec,Vec,Controls C)const{return C;}};
struct TestGroundSample {bool Valid=false;double Height=0.;Vec Normal{0,0,1};};
struct FlatGround {TestGroundSample operator()(Vec)const{return {true,0.,{0,0,1}};}};
// Laboratory planar contact, never Unreal collision authority. Slope is rise
// per horizontal metre, measured in world X/Y; normal remains unit length.
struct PlanarGround {double X=0.,Y=0.;TestGroundSample operator()(Vec pos)const{
    if(!std::isfinite(X)||!std::isfinite(Y)||std::abs(X)>1.5||std::abs(Y)>1.5||!pos.Finite())return {};
    const double N=std::sqrt(1.+X*X+Y*Y);return {true,X*pos.x+Y*pos.y,{-X/N,-Y/N,1./N}};
}};
inline double Energy(const Rig& R,Vec X,Vec V){return R.MassKg*(Gravity*X.z+.5*V.Dot(V));}
template<class Trace=NoTrace,class AirSampler=ConstantAir,class Program=ConstantControls,class GroundSampler=FlatGround>
FlightResult Fly(const Rig& R,const Scenario& S,int SubstepHz=120,int PresentationHz=60,Trace Observe={},AirSampler Sample={},Program ControlsAt={},GroundSampler GroundAt={})
{
    if(!ValidRig(R)||!ValidAttitude(S.InitialWing)||!std::isfinite(S.InitialHeightM)||S.InitialHeightM<0||S.InitialHeightM>2000||
       !S.InitialVelocity.Finite(100)||!S.Wind.Finite(50)||!std::isfinite(S.DeployAtSeconds)||S.DeployAtSeconds<0||
       !std::isfinite(S.Pitch)||std::abs(S.Pitch)>1||!std::isfinite(S.FoldAtSeconds)||!std::isfinite(S.ReopenAtSeconds)||
       !std::isfinite(S.Density)||S.Density<.3||S.Density>1.6||!std::isfinite(S.Bank)||std::abs(S.Bank)>1||SubstepHz<30||SubstepHz>1000||PresentationHz<15||PresentationHz>1000)return {};
    double RecoveryRemaining=0.;
    auto State=Equipped(1,1,1);if(S.InitiallyLoaded){State.Mode=Phase::Loaded;State.Open=1.;}const Access Air{true,true,true,true,true,false};
    FlightResult Out;Out.Valid=true;
    Vec X{0,0,S.InitialHeightM},V=S.InitialVelocity;const auto StartingGround=GroundAt(X);if(!StartingGround.Valid||X.z<StartingGround.Height)return {};
    Attitude A=S.InitialWing;bool Sent=S.InitiallyLoaded,Folded=false,Reopened=false;
    const double Dt=1./SubstepHz;
    // Fixed integer step index; presentation frames cannot change physics.
    std::uint64_t Step=0,FrameIndex=0;
    const double StartEnergy=Energy(R,X,V);
    while(Step<static_cast<std::uint64_t>(600*SubstepHz)){
        ++FrameIndex;
        const double FrameEnd=double(FrameIndex)/PresentationHz+(S.HitchEveryFrames?double(FrameIndex/S.HitchEveryFrames)*.125:0.);
        while(double(Step+1)/SubstepHz<=FrameEnd+1.e-12){
            const double T=double(Step)/SubstepHz;
            if(S.Deploy&&!Sent&&T+1.e-12>=S.DeployAtSeconds){
                Apply(State,{1,1,1,1,Command::Deploy},Air);Sent=true;
            }
            if(Sent&&!Folded&&S.FoldAtSeconds>=0&&T+1.e-12>=S.FoldAtSeconds){
                Apply(State,{1,1,1,2,Command::Fold},Air);Folded=true;
            }
            if(Folded&&!Reopened&&S.ReopenAtSeconds>=0&&T+1.e-12>=S.ReopenAtSeconds){
                Apply(State,{1,1,1,3,Command::Deploy},Air);Reopened=true;
            }
            const auto Wind=Sample(X,T,S.Wind);
            const auto BeforeOpen=State.Open;
            if(!StepDeployment(State,R,Dt,Air))return {};
            auto Input=ControlsAt(T,X,V,{S.Pitch,S.Bank,1});
            RecoveryRemaining=Input.RecoverStall?StallRecoveryMemory(R,A,V-Wind,S.Density,RecoveryRemaining,Dt):0.;
            Input.RecoveryAssist=RecoveryRemaining;
            A=Control(R,A,V,Wind,Input,Dt,S.Density);
            const double Open=(BeforeOpen+State.Open)*.5;
            const auto F0=Forces(R,V,Wind,S.Density,A,Open,Input.FlapDrag);
            if(!F0.Valid)return {};
            const Vec GravityA{0,0,-Gravity};
            auto VM=V+(F0.Acceleration+GravityA)*(Dt*.5);
            // Bounded fixed-point midpoint correction keeps force and
            // velocity evaluation consistent during sharp incidence changes.
            // No unbounded solve, no extra force application.
            auto F=Forces(R,VM,Wind,S.Density,A,Open,Input.FlapDrag);
            if(!F.Valid)return {};
            for(int Iter=0;Iter<3;++Iter){
                const auto Correct=V+(F.Acceleration+GravityA)*(Dt*.5);
                if((Correct-VM).Length()<1e-7)break;
                VM=Correct;
                F=Forces(R,VM,Wind,S.Density,A,Open,Input.FlapDrag);
                if(!F.Valid)return {};
            }
            const auto VN=V+(F.Acceleration+GravityA)*Dt;
            const auto XN=X+(V+VN)*(Dt*.5);
            const auto Ground=GroundAt(XN);if(!Ground.Valid)return {};
            if(XN.z<=Ground.Height && VN.Dot(Ground.Normal)<=0){
                // Solve contact on the same constant-acceleration substep
                // rather than linearly interpolating the curved trajectory.
                // Bounded bisection is used only once, at terminal contact.
                const auto Acceler=F.Acceleration+GravityA;
                double Lo=0.,Hi=Dt;
                const auto PriorGround=GroundAt(X);if(!PriorGround.Valid)return {};
                if(X.z==PriorGround.Height&&V.Dot(PriorGround.Normal)<=0)Hi=0.;
                else for(int Iter=0;Iter<40;++Iter){
                    const double Mid=(Lo+Hi)*.5;
                    const Vec At=X+V*Mid+Acceler*(.5*Mid*Mid);const auto MidGround=GroundAt(At);if(!MidGround.Valid)return {};
                    if(At.z>MidGround.Height)Lo=Mid;else Hi=Mid;
                }
                const double Contact=(Lo+Hi)*.5;
                Out.Velocity=V+Acceler*Contact;
                const auto ContactMid=(V+Out.Velocity)*.5;
                Out.Position=X+ContactMid*Contact;const auto ContactGround=GroundAt(Out.Position);if(!ContactGround.Valid)return {};Out.Position.z=ContactGround.Height;
                Out.Time=T+Contact;Out.Landed=true;
                Out.AirWorkJ+=F.Total.Dot(ContactMid)*Contact;
                Out.MaxEnergyResidualJ=std::max(Out.MaxEnergyResidualJ,
                    std::abs(Energy(R,Out.Position,Out.Velocity)-StartEnergy-Out.AirWorkJ));
                if(Contact>0)Out.MaxLoad=std::max(Out.MaxLoad,F.LoadFactor);
                if(Open>.9)Out.LoadedSeconds+=Contact;
                Observe(FlightPoint{Out.Time,State.Open,Out.Position,Out.Velocity,A,F,
                    Energy(R,Out.Position,Out.Velocity),Out.AirWorkJ});
                return Out;
            }
            X=XN;V=VN;++Step;
            Out.AirWorkJ+=F.Total.Dot(VM)*Dt;
            Out.MaxEnergyResidualJ=std::max(Out.MaxEnergyResidualJ,std::abs(Energy(R,X,V)-StartEnergy-Out.AirWorkJ));
            Out.MaxLoad=std::max(Out.MaxLoad,F.LoadFactor);
            if(Open>.9)Out.LoadedSeconds+=Dt;
            Observe(FlightPoint{double(Step)/SubstepHz,State.Open,X,V,A,F,Energy(R,X,V),Out.AirWorkJ});
            if(!X.Finite(1.e6)||!V.Finite(200))return {};
            if(Step>=static_cast<std::uint64_t>(600*SubstepHz))break;
        }
    }
    Out.Time=double(Step)/SubstepHz;Out.Position=X;Out.Velocity=V;
    return Out;
}
}
