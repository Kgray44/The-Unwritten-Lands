#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiStockCanopyCameraPolicy.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::HanamiStockCamera;
int main(){
 const auto Original=ElevatedCrownCompression(29.611097,30.408728,33.164884,3.25,true);
 assert(Original.Valid&&std::abs(Original.Fraction-.309260)<.000002);
 assert(ShoulderRequested(-58.,true,true,false,true,true));
 assert(!ShoulderRequested(-58.,false,true,false,true,true));
 assert(!ShoulderRequested(-58.,true,false,false,true,true));
 assert(!ShoulderRequested(-58.,true,true,true,true,true));
 assert(!ShoulderRequested(-58.,true,true,false,true,false));
 assert(!ShoulderRequested(-20.,true,true,false,true,true));
 for(unsigned I=0;I<4;++I){assert(ShoulderNext(I,0)==I);std::array<bool,4> Used{};for(unsigned J=0;J<4;++J){const auto K=ShoulderNext(I,J);assert(K<4&&!Used[K]);Used[K]=true;}}
 assert(std::abs(ShoulderStep(.016)-3.52)<1.e-8&&ShoulderStep(1.)==11.&&ShoulderStep(-1.)==0.);
 assert(ShoulderReleaseSeconds>.2&&ShoulderOffsetsCm[0]==25.&&ShoulderOffsetsCm[1]==-25.&&ShoulderOffsetsCm[2]==45.&&ShoulderOffsetsCm[3]==-45.);
 std::puts("HANAMI_STOCK_SHOULDER_POLICY_PASS_SOURCE_ONLY_NO_NATIVE_CLEARANCE_CLAIM");
}
