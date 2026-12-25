#include "../../Source/UnwrittenLands/WildwoodStudio/StudioVendorPPWind.h"
#include <cassert>
using namespace WildwoodStudio::VendorPP;
int main(){
 Calibration C; OwnerSample Air{3,0,1,true};
 assert(!Resolve(C,Air,1).Valid);
 C.GraphVerified=C.RootAndIndependentWoodVerified=C.RuntimeMaterialVerified=true;
 C.WorldDirectionVerified=C.ReversalVerified=C.NoTimePhaseJump=true;
 C.VectorKind=ControlKind::DirectionVector;C.ScalarKind=ControlKind::DisplacementAmplitude;
 C.XX=0;C.XY=-1;C.YX=1;C.YY=0;
 C.Speed[1]=2;C.Speed[2]=4;C.Speed[3]=6;
 C.Gain[1]=.2;C.Gain[2]=.5;C.Gain[3]=.8;
 auto F=Resolve(C,Air,1);assert(F.Valid&&F.X==0&&F.Y==1&&std::abs(F.Amplitude-.35)<1e-9);
 F=Resolve(C,{-3,0,1,true},1);assert(F.Valid&&F.Y==-1);
 F=Resolve(C,{0,0,1,true},1);assert(F.Valid&&F.Amplitude==0);
 assert(!Resolve(C,{7,0,1,true},1).Valid);
 assert(!Resolve(C,Air,1.06).Valid);
 C.ScalarKind=ControlKind::TimeFrequency;assert(!Resolve(C,Air,1).Valid);
 C.ScalarKind=ControlKind::DisplacementAmplitude;C.XY=0;assert(!Resolve(C,Air,1).Valid);
}
