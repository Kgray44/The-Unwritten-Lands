#include "../../Source/UnwrittenLands/WildwoodStudio/PNConnectedBladeWindLaw.h"
#include <cassert>
#include <cstdio>
#include <limits>
int main(){
 namespace P=WildwoodStudio::PNConnectedBladeWindLaw;
 const auto A=P::Map(6.,2.,0.), B=P::Map(-6.,-2.,0.),C=P::Map(3.,1.,0.),D=P::Map(0.,0.,B.DirectionDegrees);
 assert(A.Valid&&B.Valid&&A.Saturated&&B.Saturated&&A.Strength==1.&&B.Strength==1.);
 assert(std::abs(A.SpeedMps-6.324555320336759)<1.e-12&&A.SpeedMps==B.SpeedMps);
 assert(std::abs(A.DirectionDegrees-18.434948822922)<1.e-10&&std::abs(B.DirectionDegrees-A.DirectionDegrees-180.)<1.e-10);
 assert(C.Valid&&!C.Saturated&&std::abs(C.Strength-std::sqrt(10.)/6.)<1.e-12);
 assert(D.Valid&&!D.Saturated&&D.Strength==0.&&D.DirectionDegrees==B.DirectionDegrees);
 assert(!P::Map(std::numeric_limits<double>::infinity(),0.,0.).Valid);
 std::printf("ACTUAL_PN_CONNECTED_WIND_LAW positive=%.9f negative=%.9f real_owner_speed=%.9f saturated_gain=%.6f calm_gain=%.6f NO_NATIVE_OR_OPTICAL\n",A.DirectionDegrees,B.DirectionDegrees,A.SpeedMps,A.Strength,D.Strength);
}
