#include "../../Source/UnwrittenLands/Kestrel/NaturalFlight.h"
#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    NaturalBank F;double Last=0;for(int I=0;I<60;++I){const double V=F.Step(1.,1./60.);Check(V>=Last&&V<=1.,"smooth monotonic bank press");if(I==0)Check(V<.2,"no abrupt bank onset");Last=V;}Check(Last>.95,"holds authoritative steering command");
    const double Reverse=F.Step(-1.,1./60.);Check(Reverse>0&&Reverse<Last,"reversal builds through neutral");for(int I=0;I<60;++I)F.Step(-1.,1./60.);Check(F.Value<-.95,"full opposite turn still available");
    F.Reset();NaturalBank Coarse;for(int I=0;I<60;++I)F.Step(.8,1./60.);for(int I=0;I<30;++I)Coarse.Step(.8,1./30.);Check(std::abs(F.Value-Coarse.Value)<1.e-9,"frame-rate independent response");
    PilotHold Latch;
    const auto Initial=Latch.Resolve(false,false,false,{0.,0.});
    Check(!Initial.Pitch&&!Initial.Bank,"no pre-input angle hold on launch");
    Check(!Latch.Resolve(false,false,false,{-1.,1.}).Pitch,"active command changes attitude");
    const auto Released=Latch.Resolve(false,false,false,{0.,0.});
    Check(Released.Pitch&&Released.Bank,"released keys hold actual pitch and bank");
    Check(!Latch.Resolve(false,true,false,{0.,0.}).Bank,"optional centering restores neutral");
    Check(!Latch.Resolve(true,false,false,{0.,0.}).Pitch,"mouse keeps following view");
    Latch.Reset();Check(!Latch.Resolve(false,false,false,{0.,0.}).Bank,"new flight starts clean");
    NaturalBank Strong,Weak;
    Check(Strong.Step(1.,1./60.,100)<Weak.Step(1.,1./60.,0),"adjustable strength slows control onset");
    Weak.Step(0.,1./60.,65,true,.27);Check(std::abs(Weak.Value-.27/.75)<1.e-9,"key release holds actual bank, not prior target");
    const auto Calm=FlightLimbs(0,0,0,0),Bank=FlightLimbs(.7,.3,1.,.4),Other=FlightLimbs(-.7,.3,1.,.4);
    Check(Calm.Valid&&Bank.Valid&&Other.Valid,"finite suspended anatomy");
    Check(Bank.Thigh[0].x!=Calm.Thigh[0].x&&Bank.Thigh[0].x!=Other.Thigh[0].x,"load transfer moves legs subtly");
    for(std::size_t I=0;I<2;++I)for(auto V:{Bank.Thigh[I],Bank.Calf[I],Bank.UpperArm[I],Bank.Forearm[I]})Check(std::abs(V.Length()-1.)<1.e-9,"unit limb targets preserve bone lengths");
    Check(!FlightLimbs(NAN,0,0,0).Valid,"invalid input rejected");
    const auto Keyboard=FlightControls(false,-1.,1.,.3,.4,0.);
    Check(Keyboard.Pitch==-1.&&Keyboard.Bank==1.,"keyboard mode unchanged");
    const auto MouseA=FlightControls(true,-1.,-1.,.3,.4,0.),MouseB=FlightControls(true,1.,1.,.3,.4,0.);
    Check(MouseA==MouseB&&MouseA.Pitch>0&&MouseA.Bank>0,"mouse steering ignores WASD and follows view");
    const auto WrapMouse=FlightControls(true,0.,0.,0.,-3.13,3.13);
    Check(WrapMouse.Bank>0&&WrapMouse.Bank<.1,"mouse yaw wraps shortest direction");
    const auto Rig=Derive(Example(Archetype::Sparrow)).R;
    Check(LaunchYawFollow(.45)==0.&&LaunchYawFollow(.70)==0.&&LaunchYawFollow(1.05)>.4&&LaunchYawFollow(1.4)==1.,"launch yaw held throughout deployment then eases back");
    const Attitude Held{.3,.21,-.32};Controls Hold;Hold.HoldPitch=true;Hold.Bank=Held.Bank/.75;
    const auto Fixed=Control(Rig,Held,{15,0,-6},{0,0,0},Hold,1./30.);
    Check(Fixed.Pitch==Held.Pitch&&std::abs(Fixed.Bank-Held.Bank)<1.e-9,"maintain actual attitude despite changed flight path");
    Controls Track;Track.GroundCourseYaw=true;
    const Attitude Straight{0.,0.,0.};
    const auto GroundAligned=Control(Rig,Straight,{12,0,-2},{0,8,0},Track,1./30.);
    Check(std::abs(GroundAligned.Yaw)<1.e-10,"crosswind cannot crab the visible wing off the actual ground course");
    const auto DriftAligned=Control(Rig,Straight,{12,3,-2},{0,8,0},Track,1./30.);
    Check(DriftAligned.Yaw>0.,"ground-course changes steer the visible nose in actual travel direction");
    Controls RecoveryTrack;RecoveryTrack.GroundCourseYaw=true;RecoveryTrack.RecoverStall=true;
    Attitude CourseLag{.236,0.,-.08}; // measured 254 peak heading lag, calm air
    const auto StartYaw=CourseLag.Yaw;
    for(int step=0;step<12;++step){
        const auto Prior=CourseLag;CourseLag=Control(Rig,CourseLag,{18,0,-2},{0,0,0},RecoveryTrack,1./60.);
        Check(std::abs(Wrap(CourseLag.Yaw-Prior.Yaw))<.045,"bounded non-snapping course correction");
    }
    Check(std::abs(CourseLag.Yaw)<.025&&std::abs(CourseLag.Yaw)<StartYaw*.15,"recover measured heading lag within .2s");
    const Attitude Nose{.3,0.,0.};Controls Locked;Locked.YawFollow=LaunchYawFollow(.4);
    Check(Control(Rig,Nose,{12,0,-2},{0,8,0},Locked,1./60.).Yaw==Nose.Yaw,"crosswind cannot turn nose during launch hold");
    Scenario S{150,{14,0,-1.5},{},0,0,true};S.InitiallyLoaded=true;
    struct TurnMeasure{double Speed=0,EndSpeed=0,Heading=0,Height=0;unsigned Count=0;FlightResult Result;};
    const auto Trial=[&](bool Tuned){
        TurnMeasure M;NaturalBank BankResponse;
        M.Result=Fly(Rig,S,120,60,[&](const FlightPoint& P){if(P.Seconds>=3.&&P.Seconds<7.){M.Speed+=std::hypot(P.Velocity.x,P.Velocity.y);++M.Count;M.EndSpeed=std::hypot(P.Velocity.x,P.Velocity.y);M.Heading=P.Wing.Yaw;M.Height=P.Position.z;}},ConstantAir{},[&](double T,Vec,Vec,Controls C){
            const bool Turning=T>=3.&&T<7.;C.Bank=BankResponse.Step(Turning?1.:0.,1./120.);C.Pitch=T<3.?-.28:(Tuned?CoordinatedTurnTrim(0.,C.Bank):0.);return C;
        });M.Speed/=M.Count;return M;
    };
    const auto Old=Trial(false),New=Trial(true);
    std::printf("turn average horizontal %.3f -> %.3f m/s, exit %.3f -> %.3f, heading %.3f -> %.3f rad, height %.3f -> %.3f m\n",Old.Speed,New.Speed,Old.EndSpeed,New.EndSpeed,Old.Heading,New.Heading,Old.Height,New.Height);
    Check(New.Result.Valid&&New.Speed>Old.Speed+.2&&New.EndSpeed>Old.EndSpeed&&std::abs(New.Heading)>.35&&New.Result.MaxEnergyResidualJ<.1&&Old.Height-New.Height<10.,"coordinated bank retains horizontal momentum without hidden energy or absent turning");
    std::puts("Natural flight input response and suspended limb targets PASS");
}
