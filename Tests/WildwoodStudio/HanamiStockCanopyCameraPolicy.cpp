#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiStockCanopyCameraPolicy.h"
#include <cassert>
#include <cstdio>
namespace G=WildwoodStudio::HanamiStockCamera;
int main(){
 // actual d2f9 ground 29.611m and desired camera 33.1649m; a
 // plausible stock pivot at +.55m is analytic, not actual measured pivot.
 const auto Q=G::ElevatedCrownCompression(29.611,30.161,33.1649,3.25,true);
 assert(Q.Valid&&Q.Fraction<.5&&Q.Fraction*3.25>=.8);
 assert(std::abs(30.161+(33.1649-30.161)*Q.Fraction-(29.611+1.65))<1.e-10);
 assert(!G::ElevatedCrownCompression(29.611,30.161,33.1649,3.25,false).Valid);
 assert(!G::ElevatedCrownCompression(29.611,31.3,33.1649,3.25,true).Valid);
 assert(!G::ElevatedCrownCompression(29.611,30.161,31.1,3.25,true).Valid);
 assert(!G::ElevatedCrownCompression(29.611,30.161,33.1649,1.,true).Valid);
 std::printf("HANAMI_STOCK_CANOPY_CAMERA_ANALYTIC pass=1 synthetic_pivot=1 actual_geometry_claim=0\n");
}
