#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include "../../Source/UnwrittenLands/Kestrel/PracticeSurface.h"
#include "../../Source/UnwrittenLands/Kestrel/FlightReadout.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
void Check(bool ok,const char* why){if(!ok){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
Controls Manual(double pitch,double bank){Controls c;c.Pitch=pitch;c.Bank=bank;c.PlayerAuthority=true;c.GroundCourseYaw=true;return c;}
int main(){
 const auto r=Derive(Example(Archetype::Sparrow)).R;
 const auto polar=ComparePolar(r,1.2);
 std::printf("stall speed %.3f best glide %.3f min sink %.3f\n",polar.StallSpeedMs,polar.BestRatio,polar.MinSinkMs);
 Check(polar.Valid&&polar.StallSpeedMs<8.50&&polar.BestRatio>=9.&&polar.MinSinkMs<1.40,"more efficient Sparrow polar");
 PracticeSurface surface;for(int i=0;i<180;++i)surface.Step(0.,40.,14.,-2.,1./60,true,&r,1.2,1.,65,false,true);
 Check(std::abs(surface.Command)<1.e-8,"bank no longer injects pitch or flap demand");
 // Held sprint W is a cruise request, not a dive. Fresh W once released
 // commands full dive. In mouse mode a stationary downward view at opening
 // similarly retains trim until the pilot intentionally moves it.
 PracticeSurface keys,mouse;
 for(int i=0;i<120;++i){
   keys.Step(-1.,45.,13.,-2.,1./60,i>=27,&r,1.2,0.,65,false,true,false);
   const auto view=FlightControls(true,0.,0.,-.24,0.,0.);
   mouse.Step(view.Pitch,45.,13.,-2.,1./60,i>=27,&r,1.2,0.,65,false,true,true);
 }
 Check(std::abs(keys.Command)<1.e-9,"launch sprint W retains efficient explicit cruise trim");
 Check(std::abs(mouse.Command)<1.e-9,"stationary down-facing launch view retains cruise trim");
 keys.Step(0.,40.,13.,-2.,1./60,true,&r,1.2,0.,65,false,true,false);
 for(int i=0;i<120;++i){
   keys.Step(-1.,40.,13.,-2.,1./60,true,&r,1.2,0.,65,false,true,false);
   const auto view=FlightControls(true,0.,0.,-.53,0.,0.);
   mouse.Step(view.Pitch,40.,13.,-2.,1./60,true,&r,1.2,0.,65,false,true,true);
 }
 Check(keys.Command<-.50&&mouse.Command<-.50,"new keyboard or intentional mouse dive retains full down input");

 // Native 328 release of the inherited sprint key latched the actual
 // launch attitude (+6.7 to +22.5 degrees) despite the zero trim command.
 // Opening W must never arm hold; deliberate fresh W/S and bank still do.
 for(int hz:{60,120,240}){
   PracticeSurface launchSurface;PilotHold latch;
   const auto step=[&](double raw,bool loaded,double bank=0.){
     const auto hold=latch.Resolve(false,false,false,{launchSurface.PitchInputForHold(raw),bank});
     launchSurface.Step(raw,50.,9.8,0.,1./hz,loaded,&r,1.2,bank,65,hold.Pitch,true);
     return hold;
   };
   for(int i=0;i<hz;++i)Check(!step(-1.,i>=hz/2).Pitch,"inherited sprint must not arm attitude hold");
   Check(!step(0.,true).Pitch&&!latch.PitchUsed,"release of inherited W must preserve neutral aerodynamic trim");
   Check(!step(-1.,true).Pitch&&latch.PitchUsed,"fresh W deliberately arms the pitch hold only on release");
   Check(step(0.,true).Pitch,"fresh W release retains requested attitude");
   Check(!step(1.,true,1.).Pitch,"fresh S overrides deliberate pitch hold");
   const auto both=step(0.,true);Check(both.Pitch&&both.Bank,"deliberate pitch and bank releases still hold actual attitudes");
 }
 // Reproduce recorded crosswind/rising-air launch and release at one second
 // with production force and hold functions. Old capture is an explicit
 // negative control, not a weaker native qualification substitute.
 for(int hz:{60,120,240}){
   struct LaunchMetric{double PeakAlpha=0.,ZeroLift=0.,Range=0.,PitchAt3=0.;bool HoldAfterLaunch=false;};
   const auto compare=[&](bool corrected){
     auto rig=r;rig.OpenSeconds=.45;
     Scenario s{45.,{-2.91,7.02,3.8},{6.7,2.23,2.67},0,0,true};s.InitialWing={112.5*Pi/180.,0.,0.};
     PracticeSurface surface;PilotHold hold;LaunchMetric metric;
     const auto atmosphere=[](Vec,double t,Vec){return Vec{6.7-.5*std::clamp(t/2.2,0.,1.),2.23-.17*std::clamp(t/2.2,0.,1.),(2.67-.97*std::clamp(t/2.2,0.,1.))*std::clamp(1.-(t-4.5)/4.,0.,1.)};};
     const auto result=Fly(rig,s,hz,60,[&](const FlightPoint& p){
       if(p.Seconds>1.&&p.Seconds<4.5){metric.PeakAlpha=std::max(metric.PeakAlpha,std::abs(p.Aero.AlphaRad)*180./Pi);if(p.Aero.LiftN<1.)metric.ZeroLift+=1./hz;}
       if(p.Seconds>2.9&&p.Seconds<3.1)metric.PitchAt3=p.Wing.Pitch*180./Pi;
     },atmosphere,[&](double t,Vec x,Vec v,Controls){
       const double raw=t<1.?-1.:0.;const auto h=hold.Resolve(false,false,false,{corrected?surface.PitchInputForHold(raw):raw,0.});
       if(t>1.)metric.HoldAfterLaunch|=h.Pitch;
       const auto wind=atmosphere(x,t,s.Wind);
       auto c=Manual(surface.Step(raw,x.z,(v-wind).Length(),v.z,1./hz,t>=.45,&rig,1.2,0.,65,h.Pitch,true),0.);c.HoldPitch=h.Pitch;c.YawFollow=LaunchYawFollow(t);return c;
     });
     Check(result.Valid&&result.Landed,"real force launch-release fixture must land");metric.Range=std::hypot(result.Position.x,result.Position.y);return metric;
   };
   const auto old=compare(false),fixed=compare(true);
   std::printf("launch-release %dHz alpha %.2f->%.2f deg, zero lift %.3f->%.3fs, range %.1f->%.1fm, pitch at3 %.2f->%.2fdeg\n",hz,old.PeakAlpha,fixed.PeakAlpha,old.ZeroLift,fixed.ZeroLift,old.Range,fixed.Range,old.PitchAt3,fixed.PitchAt3);
   Check(old.HoldAfterLaunch&&!fixed.HoldAfterLaunch,"only intentional pitch may latch actual attitude");
   Check(fixed.PeakAlpha<55.&&fixed.PeakAlpha+10.<old.PeakAlpha&&fixed.ZeroLift<=old.ZeroLift,"neutral release must avoid pathological angle and lift loss");
 }
 // Exact native launch conditions reproduced without inventing any force:
 // 7.6m/s sprint into the logged 6,2m/s wind, initial jump rise, and direct
 // input surface. The prior half-dive command is retained as a negative arm.
 auto launchRig=r;launchRig.OpenSeconds=.45;
 Scenario launch{45,{-5.374,-5.374,3.8},{6,2,0},0,0,true};
 launch.InitialWing={-3.*Pi/4.,0.,0.};
 for(int hz:{60,120,240}){
   PracticeSurface surfaceLaunch;double stable=0.,maxDown=0.;
   auto pilot=[&](double t,Vec x,Vec v,Controls){return Manual(surfaceLaunch.Step(-1.,x.z,(v-launch.Wind).Length(),v.z,1./hz,t>=.45,&launchRig,1.2,0.,65,false,true),0.);};
   const auto f=Fly(launchRig,launch,hz,60,[&](const FlightPoint& p){
     if(p.Open>=.99&&std::abs(p.Wing.Pitch)<Pi*40./180.&&std::hypot(p.Velocity.x,p.Velocity.y)>3.&&p.Velocity.z<1.&&p.Velocity.z>-6.5)stable+=1./hz;
     maxDown=std::max(maxDown,-p.Wing.Pitch);
   },ConstantAir{},pilot);
   const auto old=Fly(launchRig,launch,hz,60,NoTrace{},ConstantAir{},[](double,Vec,Vec,Controls){return Manual(-.28,0.);});
   std::printf("held-W launch %dHz range %.1fm loaded %.2fs stable %.2fs max dive %.1fdeg prior-half-dive range %.1fm\n",hz,std::hypot(f.Position.x,f.Position.y),f.LoadedSeconds,stable,maxDown*180./Pi,std::hypot(old.Position.x,old.Position.y));
   Check(f.Valid&&f.Landed&&f.LoadedSeconds>5.&&stable>3.&&std::hypot(f.Position.x,f.Position.y)>1.2*std::hypot(old.Position.x,old.Position.y),"matched launch must sustain useful glide, not inherit a half dive");
 }
 // Inherited W must not hide even a slight nose-down load. A real calm
 // glide retains velocity and altitude much longer than the prior -.04.
 for(int scenarioMode:{0,2}){
   struct CruiseMetric{double Range=0.,Stable=0.,MaxSink=0.;};
   const auto compare=[&](double trim){
     Scenario s{45,{-5.374,-5.374,3.8},scenarioMode?Vec{6,2,.5}:Vec{},0,0,true};
     s.InitialWing={-3.*Pi/4.,0.,0.};
     CruiseMetric m;
     const auto f=Fly(launchRig,s,120,60,[&](const FlightPoint& p){
       if(p.Open>=.99&&p.Velocity.z<1.&&p.Velocity.z>-6.5&&std::hypot(p.Velocity.x,p.Velocity.y)>3.)m.Stable+=1./120.;
       m.MaxSink=std::max(m.MaxSink,-p.Velocity.z);
     },[&](Vec,double t,Vec w){if(scenarioMode){const double a=std::clamp(t/15.,0.,1.);w={6.-2.6*a,2.-.9*a,.5-2.2*a};}return w;},
       [&](double,Vec,Vec,Controls){return Manual(trim,0.);});
     Check(f.Valid&&f.Landed,"real neutral-cruise physical fixture");m.Range=std::hypot(f.Position.x,f.Position.y);return m;
   };
   const auto biased=compare(-.04),neutral=compare(0.);
   std::printf("neutral versus inherited downward trim mode%d range %.2f->%.2fm, stable %.2f->%.2fs, max sink %.2f->%.2fm/s\n",scenarioMode,biased.Range,neutral.Range,biased.Stable,neutral.Stable,biased.MaxSink,neutral.MaxSink);
   Check(neutral.Range>biased.Range&&neutral.Stable>biased.Stable+3.&&neutral.MaxSink<biased.MaxSink*.65,"true inherited neutral improves calm and adverse glide without fake thrust");
 }
 // Explicit S flare pulse is not a whole-flight takeover. Real post-pulse
 // terrain-relative closure reduces load when the player has arrested sink.
 auto flare=Manual(.28,0.);flare.ApproachFlare=true;
 const Attitude wing{0,.08,0};
 auto braking=Control(r,wing,{15,0,0},{},flare,.02);
 auto settling=flare;settling.FlareRecovery=true;settling.FlareClosingMs=2.;
 auto settle=Control(r,wing,{15,0,0},{},settling,.02);
 Check(settle.Pitch<braking.Pitch,"explicit flare recovery must reduce upward load when climbing");
 auto resume=Manual(-.52,-1);
 const auto directAgain=Control(r,wing,{15,0,0},{},resume,.02);
 Check(directAgain.Pitch<wing.Pitch&&directAgain.Bank<0.,"player can directly exit flare and steer");
 for(int hz:{60,120,240}){
   Scenario approach{18.,{7.6,0,3.8},{},0,0,true};
   PracticeSurface landing;
   bool requested=false,pulsed=false;double armHeight=0.,maxRise=0.,minSpeed=1e9,landingSpeed=0.;
   auto landingPilot=[&](double t,Vec x,Vec v,Controls){
     if(t>.45&&!requested&&FlareApproachReady(x.z,v.Length(),v.z)){requested=true;armHeight=x.z;}
     const double trim=landing.Step(requested?1.:-1.,x.z,v.Length(),v.z,1./hz,t>=.45,&launchRig,1.2,0.,65,false,true);
     auto c=Manual(trim,0.);c.FlapDrag=landing.ExtraDrag(true);
     c.ApproachFlare=landing.Flaring||(landing.LandingArmed&&landing.Spent);
     c.FlareRecovery=landing.FlareRemaining<=0.;c.FlareClosingMs=v.z;
     pulsed|=landing.Flaring;
     return c;
   };
   const auto result=Fly(launchRig,approach,hz,60,[&](const FlightPoint& p){
      if(requested){maxRise=std::max(maxRise,p.Position.z-armHeight);minSpeed=std::min(minSpeed,p.Aero.SpeedMs);}
      landingSpeed=p.Aero.SpeedMs;
   },ConstantAir{},landingPilot);
   std::printf("direct flare %dHz landed %d pulse %d impact %.3fm/s min_speed %.3fm/s rise %.3fm retained %.3fm/s\n",hz,result.Landed,pulsed,-result.Velocity.z,minSpeed,maxRise,landingSpeed);
   Check(result.Valid&&result.Landed&&pulsed&&-result.Velocity.z<=2.5&&maxRise<1.5&&minSpeed>8.5,"explicit flare produces gentle physical touchdown without balloon or stall");
 }
 // Same real force/deployment controller, same pilot inputs and same air;
 // compare the only changed attached-flow maneuver flap drag coefficient.
 // This is a playable tuning check, not a separate invented flight solver.
 struct PullResult{double Rise=0.,Speed=0.,Loss=0.,EnergyAt8=0.;};
 const auto pull=[&](bool loweredDrag){
   PracticeSurface input;double low=175.;PullResult metric{};
   Scenario flight{175.,{17,0,-1},{},0,0,true};flight.InitiallyLoaded=true;flight.InitialWing={0,.03,0};
   const auto trial=Fly(r,flight,120,60,[&](const FlightPoint& p){
      if(p.Seconds<=8.)metric.EnergyAt8=p.EnergyJ/r.MassKg;
      if(p.Seconds<4.||p.Seconds>10.)return;
      low=std::min(low,p.Position.z);
      if(p.Aero.SpeedMs>=12.&&p.Velocity.z>0.&&p.Position.z-low>metric.Rise){metric.Rise=p.Position.z-low;metric.Speed=p.Aero.SpeedMs;}
   },ConstantAir{},[&](double t,Vec x,Vec v,Controls){
      const double raw=t<1.?0.:t<3.8?-1.:t<6.5?.78:0.;
      // Reproduce the launch-release rule and all input smoothing at 120Hz.
      const auto trim=input.Step(raw,x.z,v.Length(),v.z,1./120,true,&r,1.2,0.,65,false,true);
      auto c=Manual(trim,0.);c.FlapDrag=input.ExtraDrag(loweredDrag);return c;
   });
   Check(trial.Valid&&trial.Landed&&trial.MaxEnergyResidualJ<.15,"maneuver drag comparison must retain physical energy accounting");
   metric.Loss=trial.MaxEnergyResidualJ;return metric;
 };
 const auto oldPull=pull(false),newPull=pull(true);
 std::printf("same-input wing flap drag comparison rise %.3fm -> %.3fm at retained speed %.3f -> %.3fm/s, specific energy at 8s %.3f -> %.3f J/kg\n",oldPull.Rise,newPull.Rise,oldPull.Speed,newPull.Speed,oldPull.EnergyAt8,newPull.EnergyAt8);
 Check(newPull.Rise>5.&&newPull.Speed>oldPull.Speed+1.&&newPull.EnergyAt8>oldPull.EnergyAt8,"lower attached flow flap drag yields a more useful swoop without artificial energy");
 auto held=Attitude{0,.10,0};
 for(int i=0;i<240;++i)held=Control(r,held,{7,0,-1},{},Manual(0,1),1./120.);
 Check(held.Bank>.70,"bank must remain controllable below one-g stall speed");
 auto reverse=held; for(int i=0;i<240;++i)reverse=Control(r,reverse,{7,0,-1},{},Manual(0,-1),1./120.);
 Check(reverse.Bank<-.70,"opposite roll command must remain available during low-speed flight");
 auto hold=Manual(0,reverse.Bank/.75);hold.HoldPitch=true;
 const auto next=Control(r,reverse,{4,2,-3},{},hold,.016);
 Check(next.Pitch==reverse.Pitch&&std::abs(next.Bank-reverse.Bank)<1e-7,"no hidden attitude correction when holding angle");
 for(int hz:{60,120,240}){
   Scenario s{175,{17,0,-1},{},0,0,true};s.InitiallyLoaded=true;s.InitialWing={0,.03,0};
   double maxBank=0,peak=0,min=175,climb=0,retained=0,load=0,at8=0;
   auto f=Fly(r,s,hz,60,[&](const FlightPoint& p){if(p.Seconds<2)maxBank=std::max(maxBank,p.Wing.Bank);if(p.Seconds<4)peak=std::max(peak,p.Aero.SpeedMs);
      if(p.Seconds>3.5&&p.Seconds<12){if(p.Position.z<min){min=p.Position.z;}if(p.Aero.SpeedMs>=12.&&p.Position.z-min>climb){climb=p.Position.z-min;retained=p.Aero.SpeedMs;}load=std::max(load,p.Aero.LoadFactor);}
      if(p.Seconds<8)at8=p.Position.z;
   },ConstantAir{},[](double t,Vec,Vec,Controls){return Manual(t<2?0.:t<4?-.52:t<7?.22:0.,t<2?.75:0.);});
   std::printf("%dHz bank %.2f peak %.2f rise %.2f retained %.2f load %.2f energy error %.4f height8 %.2f valid %d landed %d\n",hz,maxBank,peak,climb,retained,load,f.MaxEnergyResidualJ,at8,f.Valid,f.Landed);
   auto hitch=s;hitch.HitchEveryFrames=19;const auto hf=Fly(r,hitch,hz,30,NoTrace{},ConstantAir{},[](double t,Vec,Vec,Controls){return Manual(t<2?0.:t<4?-.52:t<7?.22:0.,t<2?.75:0.);});
   Check(hf.Valid&&hf.Landed&&std::abs(hf.Time-f.Time)<1.e-10&&(hf.Position-f.Position).Length()<1.e-9,"presentation hitch cannot change fixed-step controlled flight");
   Check(f.Valid&&f.Landed&&peak>20&&climb>8&&retained>=12&&f.MaxEnergyResidualJ<.15&&maxBank>.45,"controlled bank, dive and pull-up with real energy");
 }
}
