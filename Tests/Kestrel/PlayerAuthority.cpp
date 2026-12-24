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
