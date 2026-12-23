#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include "../../Source/UnwrittenLands/Kestrel/PracticeSurface.h"
#include "../../Source/UnwrittenLands/Kestrel/FlightReliability.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include <cstdlib>
#include <cstdio>
using namespace Kestrel;
void Check(bool c,const char* why){if(!c){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
 auto r=Derive(Example(Archetype::Sparrow)).R;Scenario s{20,{13,0,-1.8},{},0,0,true};s.InitiallyLoaded=true;
 auto flat=Fly(r,s,120,60);PlanarGround hill{.12,0};auto up=Fly(r,s,120,60,NoTrace{},ConstantAir{},ConstantControls{},hill);
 Check(flat.Valid&&flat.Landed&&up.Valid&&up.Landed&&up.Time<flat.Time&&up.Position.z>0.,"planar uphill contact occurs at actual surface not world Z=0");
 const auto surface=hill(up.Position);auto impact=LandingResponse(up.Velocity,{},surface.Normal);Check(impact.Valid&&impact.NormalImpactMs>std::abs(up.Velocity.z),"terrain normal impact includes horizontal uphill closure");
 PracticeSurface flare;bool flareHeld=false;auto controls=[&](double,Vec x,Vec v,Controls c){const double clearance=x.z-hill(x).Height;const double closing=v.z-.12*v.x;flareHeld=flareHeld||FlareApproachReady(clearance,v.Length(),closing);c.Pitch=flare.Step(flareHeld?1.:0.,clearance,v.Length(),closing,1./120,true,&r);c.FlapDrag=flare.ExtraDrag();return c;};
 auto soft=Fly(r,s,120,60,NoTrace{},ConstantAir{},controls,hill);auto contact=LandingResponse(soft.Velocity,{},hill(soft.Position).Normal);Check(soft.Valid&&soft.Landed&&contact.Valid&&contact.NormalImpactMs<impact.NormalImpactMs,"actual aerodynamic flare reduces sloped normal impact");
 Check(std::abs(soft.Position.z-hill(soft.Position).Height)<1e-6&&soft.MaxEnergyResidualJ<.05,"contact lies on terrain without invented energy");
 std::printf("PASS planar contact baseline normal %.3f m/s; flare %.3f m/s; uphill range %.2f m\n",impact.NormalImpactMs,contact.NormalImpactMs,up.Position.x);
 // Reconstruct the reported fast-closure flight state as a synthetic planar
 // control fixture (not a replay of the Unreal terrain or world position).
 Scenario fast{17.05,{10.76,0,-7.96},{-6.7,0,0},0,0,true};fast.InitiallyLoaded=true;fast.InitialWing={0,-20.8*Pi/180.,0};PlanarGround shallow{.07,0};
 PracticeSurface recovery;recovery.Command=-.28;recovery.Angle=-18.*Pi/180.;
 double recoverySeconds=0.;auto fastControls=[&](double,Vec x,Vec v,Controls c){const double h=x.z-shallow(x).Height;const double closing=v.z-.07*v.x;c.Pitch=recovery.Step(1.,h,(v-fast.Wind).Length(),closing,1./120,true,&r,1.2);c.FlapDrag=recovery.ExtraDrag();if(recovery.RecoveryActive)recoverySeconds+=1./120.;return c;};
 auto landed=Fly(r,fast,120,60,NoTrace{},ConstantAir{},fastControls,shallow);auto contactFast=LandingResponse(landed.Velocity,{},shallow(landed.Position).Normal);
 std::printf("fast closure synthetic recovery %.3f s, actual normal impact %.3f m/s, vertical %.3f m/s\n",recoverySeconds,contactFast.NormalImpactMs,landed.Velocity.z);
 Check(landed.Valid&&landed.Landed&&contactFast.Valid&&recoverySeconds>.3&&contactFast.NormalImpactMs<2.5&&landed.MaxEnergyResidualJ<.05,"fast closure landing recovery remains force-driven and reduces actual impact");
}
