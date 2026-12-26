#include "../../Source/UnwrittenLands/Kestrel/PracticeSurface.h"
#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    PracticeSurface S;for(int i=0;i<90;++i)S.Step(-1,20,12,-3,1./60,true);
    Check(S.Command<-.27&&S.Deflection()<-.30&&!S.Flaring,"W raises trailing flaps without negative incidence stall");
    PracticeSurface Dive;for(int i=0;i<90;++i)Dive.Step(-1,40,16,-2,1./60,true);Check(Dive.Command>-.30,"held launch W stays cruise trim");Dive.Step(0,40,16,-2,1./60,true);for(int i=0;i<90;++i)Dive.Step(-1,40,16,-2,1./60,true);Check(Dive.Command<-.50&&Dive.Deflection()<-.50,"fresh dive command opens deeper pitch and flap travel");
    S.Step(1,4,13,-3,1./60,true);Check(!S.Flaring,"early flare held is armed not deployed");
    for(int i=0;i<18;++i)S.Step(1,.5,13,-3,1./60,true);
    Check(S.Flaring&&S.Command>.34&&S.Deflection()>.62,"deliberate near-ground S flare");
    for(int i=0;i<90;++i)S.Step(1,.5,13,-3,1./60,true);
    Check(!S.Flaring&&S.Spent&&std::abs(S.Command-S.Approach)<.001,"held flare does not repeat or balloon");
    S.Step(0,.5,13,-3,1./60,true);S.Step(1,.5,7,-3,1./60,true);
    Check(!S.Flaring,"inadequate airspeed cannot command deep flare");
    for(int i=0;i<90;++i)S.Step(0,2,13,-3,1./60,true);
    Check(!S.Flaring&&std::abs(S.Deflection())<1e-5,"smooth neutral recovery");
    PracticeSurface Steep;for(int i=0;i<90;++i)Steep.Step(-1,30,18,-9,1./60,true);
    Check(FlareApproachReady(13.,18.,-9.),"fast terrain-normal closure gives earlier useful cue");
    for(int i=0;i<45;++i)Steep.Step(1,12.,18,-9,1./60,true);
    Check(Steep.Flaring&&Steep.Spent,"high closing speed sustains one bounded flare past .42 seconds");
    Check(!FlareApproachReady(13.,18.,-2.),"ordinary shallow approach not prematurely armed");
    PracticeSurface EnergyHold;EnergyHold.Step(1,10.,19.,-8.,1./60,true);
    Check(EnergyHold.Spent&&EnergyHold.FlareRemaining>0.,"rapid closing initiates bounded pulse");
    EnergyHold.Step(1,6.4,15.3,-1.8,1./60,true);
    Check(EnergyHold.RecoveryActive&&EnergyHold.FlareRemaining==0.,"arrested fast descent transitions early to energy-preserving recovery");
    for(int i=0;i<180;++i)Steep.Step(1,6.,13,-2,1./60,true);
    Check(Steep.Flaring&&Steep.Spent&&Steep.RecoveryActive&&Steep.Command>-.12,"fast closure continues controlled approach instead of reverting to dive");
    for(int i=0;i<600;++i)Steep.Step(1,1.,13,-2,1./60,true);
    Check(!Steep.Flaring&&Steep.Spent,"adaptive recovery remains bounded and non-repeating");
    const auto R=Derive(Example(Archetype::Sparrow)).R;
    Scenario Course{8,{13,0,-1.8},{},0,0,true};Course.InitiallyLoaded=true;
    const auto Base=Fly(R,Course,120);
    PracticeSurface High;for(int i=0;i<90;++i)High.Step(-1,12,21,-2,1./60,true,&R);
    const auto Prior=High.Command;
    for(int i=0;i<15;++i)High.Step(1,4.6,21,-2,1./60,true,&R);
    Check(std::abs(High.Command-Prior)<.001&&!High.Flaring,"arming at high speed preserves approach trim rather than ballooning");
    for(int i=0;i<18;++i)High.Step(1,.5,21,-2,1./60,true,&R);
    Check(High.Flaring&&High.Deflection()>.60&&High.Command<0&&High.ExtraDrag()>.1,"high speed flare adds actual drag while compensating lift");
    const auto D=Forces(R,{13,0,-1.8},{},1.2,{0,0,0},1,.15);const auto N=Forces(R,{13,0,-1.8},{},1.2,{0,0,0},1.);
    Check(D.Valid&&D.DragN>N.DragN&&D.Total.Dot({13,0,-1.8})<N.Total.Dot({13,0,-1.8}),"flap drag dissipates real energy");
    PracticeSurface F;double FlareAt=-1,Peak=0;
    auto Pilot=[&](double t,Vec x,Vec v,Controls c){
        const double input=x.z<4?1.:0.;
        c.Pitch=F.Step(input,x.z,v.Length(),v.z,1./120,true,&R,1.2);c.FlapDrag=F.ExtraDrag();
        if(F.Flaring&&FlareAt<0)FlareAt=t;
        Peak=std::max(Peak,F.Deflection());
        return c;
    };
    const auto Flared=Fly(R,Course,120,60,NoTrace{},ConstantAir{},Pilot);
    std::printf("baseline touchdown %.3f m/s, flare touchdown %.3f m/s, flap %.1f degrees, flare moment %.2f s\n",Base.Velocity.z,Flared.Velocity.z,Peak*180/Pi,FlareAt);
    Check(Base.Valid&&Flared.Valid&&Base.Landed&&Flared.Landed&&FlareAt>=0&&Peak>.4&&Flared.MaxEnergyResidualJ<.05,"real force flare without extra energy");
    Check(Flared.Velocity.z>Base.Velocity.z+.5&&Flared.Velocity.z<=0.,"flare materially reduces actual touchdown descent");
}
