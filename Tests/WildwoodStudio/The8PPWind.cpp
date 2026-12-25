#include "../../Source/UnwrittenLands/WildwoodStudio/StudioThe8PPWind.h"
#include <cassert>
using namespace WildwoodStudio::VendorPP;
int main(){
 The8Slot S{true,true,1,{.03,0,10,.009174}};
 Frame F{1,0,.5,1,true};
 auto O=The8SlotFrame(S,F,1,0);
 assert(O.Valid&&O.Write&&O.Rotation[0]==.015&&O.Rotation[2]==10&&O.Rotation[3]==.009174);
 F.Amplitude=0;O=The8SlotFrame(S,F,1,0);assert(O.Valid&&O.Rotation[0]==0&&O.Rotation[2]==10);
 F.Amplitude=1;F.X=-1;O=The8SlotFrame(S,F,-1,0);assert(O.Valid&&O.X[0]==-1&&O.Y[1]==-1&&O.Rotation[0]==.03);
 assert(!The8SlotFrame(S,F,1,0).Valid);
 F.Amplitude=1.1;assert(!The8SlotFrame(S,F,-1,0).Valid);
 F.Amplitude=.5;S={true,false,1,{.01,.02,.03,.04}};
 O=The8SlotFrame(S,F,-1,0);assert(O.Valid&&!O.Write&&O.Rotation[0]==.01);
 S={true,true,15,{.01,.01,.05,.05}};
 O=The8SlotFrame(S,F,-1,0);assert(O.Valid&&O.Rotation[0]==.005&&O.Rotation[3]==.025);
}
