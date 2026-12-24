#include "../../../Source/UnwrittenLands/Verdant/Zephyr/Drift.h"
#include <cstdlib>
#include <cstdio>
using namespace Verdant::Zephyr;
int main(){
 Breeze calm{},up{},down{};up.VerticalMs=2.;down.VerticalMs=-2.;
 for(auto kind:{Kind::Dust,Kind::Pollen,Kind::Tuft,Kind::Samara,Kind::Maple}){
  Flake a{};a.Type=kind;a.State=Phase::Air;a.Life=20.;a.P={0.,0.,1.};a.Tint=.3;auto b=a,c=a;
  for(int i=0;i<60;++i){Move(a,calm,1./60.);Move(b,up,1./60.);Move(c,down,1./60.);}
  if(!(b.P.Z>a.P.Z+.25&&c.P.Z<a.P.Z-.25))return 1;
 }
 for(auto kind:{Kind::Twig,Kind::Drop,Kind::Grit,Kind::Gnat,Kind::Bee}){Flake a{};a.Type=kind;a.State=Phase::Air;if(SharedVerticalDrift(a,up)!=0.)return 2;}
 Flake distant{};distant.Type=Kind::Pollen;distant.State=Phase::Air;distant.P={11.,0.,0.};if(SharedVerticalDrift(distant,up)!=0.)return 3;
 distant.P={};distant.State=Phase::Float;if(SharedVerticalDrift(distant,down)!=0.)return 4;
 // Actual measured weak isolated contribution in native build 238.
 // Compare motion at constant air facts; do not confuse slower settling
 // with absolute upward drift or extend the clue to a distant core.
 Breeze weak{};weak.VerticalMs=.718;
 for(auto kind:{Kind::Dust,Kind::Pollen,Kind::Tuft,Kind::Samara}){
  Flake a{};a.Type=kind;a.State=Phase::Air;a.Life=20.;a.P={0.,0.,1.};a.Tint=.3;auto b=a;
  for(int i=0;i<60;++i){Move(a,calm,1./60.);Move(b,weak,1./60.);}
  std::printf("weak %.3f kind=%d calm_dz=%.3f heated_dz=%.3f\n",weak.VerticalMs,int(kind),a.P.Z-1.,b.P.Z-1.);
  if(!(b.P.Z>a.P.Z+.20))return 5;
  if(kind==Kind::Samara&&b.P.Z>=1.)return 6;
  if(kind!=Kind::Samara&&b.P.Z<=1.)return 7;
 }
 std::puts("PASS natural nearby material responds to signed air; no rain, insects, twigs, floating or distant influence");
}
