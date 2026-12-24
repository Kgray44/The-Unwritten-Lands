#include "../../Source/UnwrittenLands/Kestrel/LandingCorridor.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include "../../Source/UnwrittenLands/Kestrel/PracticeSurface.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
void Check(bool c,const char* s){if(!c){std::fprintf(stderr,"FAIL %s\n",s);std::exit(1);}}
static_assert(Kestrel::SwoopCorridor(false).Checkpoints>=55);
static_assert(Kestrel::SwoopCorridor(false).LandingFirst<=48&&Kestrel::SwoopCorridor(false).LandingLast>=50);
static_assert(Kestrel::SwoopCorridor(false).LaunchDeckCm==8000.);
static_assert(Kestrel::SwoopCorridor(true).LaunchDeckCm==25500.);
static_assert(Kestrel::SwoopCorridor(true).Checkpoints>=60);
static_assert(Kestrel::SwoopCorridor(true).LaunchDeckCm-15000.-Kestrel::SwoopCorridor(true).PreTriggerRiseMaxCm>=8500.);
static_assert(Kestrel::SwoopCorridor(false).DryShoulderCm>=600.);
static_assert(Kestrel::SwoopCorridor(true).Checkpoints>40);
static_assert(Kestrel::SwoopCorridor(true).PostRecoveryTrimDeg<-10.);
static_assert(Kestrel::SwoopCorridor(true).LandingLast<=Kestrel::SwoopCorridor(true).Checkpoints);
static_assert(CalmFlareLattices==4);
static_assert(CalmFlareOffset(0).X==0.&&CalmFlareOffset(0).Y==0.);
static_assert(CalmFlareOffset(1).X==.5&&CalmFlareOffset(1).Y==0.);
static_assert(CalmFlareOffset(2).X==0.&&CalmFlareOffset(2).Y==.5);
static_assert(CalmFlareOffset(3).X==.5&&CalmFlareOffset(3).Y==.5);
int main(){
 LandingScreen a; a.HeadwindMs=4.;a.CrosswindMs=1.;a.ClearanceM=12.;a.MeanSinkMs=.3;a.Dry=true;a.RisingCount=20;a.MeanRisingMs=.25;a.PeakRisingMs=.7;a.LandingCount=30;a.GentleSites=22;a.PeakUphill=.15;a.PeakSideSlope=.18;a.MeanUphill=.04;
 auto good=ScreenFlare(a);Check(good==FlareReject::None,"qualified dry aligned terrain");
 auto bad=a;bad.CrosswindMs=5.;Check(ScreenFlare(bad)==FlareReject::Crosswind,"strong drift excluded");
 bad=a;bad.PeakSideSlope=.55;Check(ScreenFlare(bad)==FlareReject::SideSlope,"wing clearance side slope");
 bad=a;bad.Dry=false;Check(ScreenFlare(bad)==FlareReject::DryRunout,"insufficient dry corridor");
 bad=a;bad.MeanRisingMs=1.8;Check(ScreenFlare(bad)==FlareReject::RisingAir,"soaring path not a controlled landing lane");
 bad=a;bad.GentleSites=2;Check(ScreenFlare(bad)==FlareReject::LandingCoverage,"insufficient gentle landing sample coverage");
 bad=a;bad.Calm=true;bad.HeadwindMs=0;bad.CrosswindMs=0;Check(ScreenFlare(bad)==FlareReject::None,"measured calm dry terrain is a valid private landing fixture");
 bad.Calm=false;Check(ScreenFlare(bad)==FlareReject::Headwind,"natural headwind screening stays unchanged");
 bad.Calm=true;bad.CrosswindMs=1;Check(ScreenFlare(bad)==FlareReject::Invalid,"calm fixture cannot claim nonzero wind");
 // Build331 selected almost perpendicular to wind and landed dry, but only
 // 1.62m along the lane; its real geometry cannot certify a forward glide.
 Check(ScreenCruiseAlignment(4.12,4.78)==FlareReject::Crosswind,"actual 331 crosswind route excluded");
 Check(ScreenCruiseAlignment(5.8,2.2)==FlareReject::None,"moderate aligned actual weather allowed without calm override");
 Check(ScreenCruiseAlignment(7.,0.)==FlareReject::Headwind,"excessive opposed wind excluded");
 Check(CruiseAlignmentPenalty(5.8,2.2)>CruiseAlignmentPenalty(6.1,.7),"favor directional route margin over slight headwind preference");
 Check(DriftPredictionCm(120.,2.)==1000.,"expected half-crosswind displacement at 12 m/s");
 // Physical same-command laboratory: representative aligned weather, real
 // flight forces and hold latch, not a substitute for either native arm.
 // Require a real forward landing and explicit independent negative flap.
 for(int hz:{60,120,240}){
   auto rig=Derive(Example(Archetype::Sparrow)).R;rig.OpenSeconds=.45;
   Scenario flight{45.,{7.6,0.,3.8},{-5.8,2.2,.2},0,0,true};
   PracticeSurface surface;PilotHold latch;double stable=0.,switchAt=0.,flap=0.;int phase=0;
   const auto result=Fly(rig,flight,hz,60,[&](const FlightPoint& p){
       if(p.Open>=.99&&std::abs(p.Wing.Pitch)<40.*Pi/180.&&std::hypot(p.Velocity.x,p.Velocity.y)>3.&&p.Velocity.z<1.&&p.Velocity.z>-6.5)stable+=1./hz;
     },ConstantAir{},[&](double t,Vec x,Vec v,Controls){
       if(phase==0&&stable>=3.&&x.z>18.){phase=1;switchAt=t;}
       if(phase==1&&t-switchAt>.15){phase=2;switchAt=t;}
       if(phase==2&&surface.Deflection()<-12.*Pi/180.&&t-switchAt>.20){flap=surface.Deflection();phase=3;}
       if(phase==3&&surface.Deflection()>=0.)phase=4;
       const double raw=phase==0||phase==2?-1.:phase==3?1.:0.;
       const auto h=latch.Resolve(false,false,false,{surface.PitchInputForHold(raw),0.});
       Controls c;c.Pitch=surface.Step(raw,x.z,(v-flight.Wind).Length(),v.z,1./hz,t>=.45,&rig,1.2,0.,65,h.Pitch,true);c.HoldPitch=h.Pitch;c.PlayerAuthority=true;c.GroundCourseYaw=true;c.YawFollow=LaunchYawFollow(t);c.FlapDrag=surface.ExtraDrag(true);return c;
     });
   std::printf("aligned cruise %dHz forward %.2fm range %.2fm stable %.2fs loaded %.2fs flap %.2fdeg phase %d\n",hz,result.Position.x,std::hypot(result.Position.x,result.Position.y),stable,result.LoadedSeconds,flap*180./Pi,phase);
   Check(result.Valid&&result.Landed&&result.Position.x>6.5&&std::hypot(result.Position.x,result.Position.y)>25.&&stable>=3.&&result.LoadedSeconds>=5.&&phase==4&&flap<-12.*Pi/180.,"aligned representative weather preserves actual forward glide and commanded flap");
 } std::puts("PASS aligned physical landing corridor screen reasons and bounded drift prediction");
}
