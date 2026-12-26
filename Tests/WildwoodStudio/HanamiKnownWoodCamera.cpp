#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiKnownWoodCamera.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::HanamiPassage;
int main(){
 const WoodCell Cells[]={{0,0,1u<<6},{1,0,1u<<6},{0,1,1u<<6}};
 const Profile P{.25,.20,1.80,Cells};
 const auto Hit=KnownWoodCameraRay(P,{-2.,.125,1.30},{2.,.125,1.30},.20);
 assert(Hit.Valid&&Hit.Hit&&!Hit.StartsInside&&std::abs(Hit.Fraction-.45)<1.e-12);
 const auto Miss=KnownWoodCameraRay(P,{-2.,2.,1.30},{2.,2.,1.30},.20);assert(Miss.Valid&&!Miss.Hit&&Miss.Fraction==1.);
 const auto Above=KnownWoodCameraRay(P,{-2.,.125,2.20},{2.,.125,2.20},.20);assert(Above.Valid&&!Above.Hit);
 const auto Inside=KnownWoodCameraRay(P,{.1,.125,1.30},{2.,.125,1.30},.20);assert(Inside.Valid&&Inside.Hit&&Inside.StartsInside&&Inside.Fraction==0.);
 assert(!KnownWoodCameraRay(P,{-20.,0.,1.3},{20.,0.,1.3},.2).Valid);
 assert(!KnownWoodCameraRay(P,{-2.,0.,1.3},{2.,0.,1.3},.01).Valid);
 // An outer actual-shaped source envelope must be approached from
 // outside, with a positive interior hit; a near-only source cannot pass.
 const WoodCell Outer[]={{12,0,1u<<6},{13,0,1u<<6},{14,0,1u<<6}};
 const Profile OP{.25,.20,1.80,Outer};
 const auto Ch=FindKnownWoodCameraChallenge(OP);assert(Ch.Valid&&Ch.OuterM>=3.);
 const auto Positive=KnownWoodCameraRay(OP,Ch.Start,Ch.End,.16);
 assert(Positive.Valid&&Positive.Hit&&!Positive.StartsInside&&Positive.Fraction>0.&&Positive.Fraction<1.);
 assert(!FindKnownWoodCameraChallenge(P).Valid);
 std::printf("KNOWN_WOOD_CAMERA_SWEEP synthetic_only=1 fraction=%.6f actual_native=0 full_crown=0\n",Hit.Fraction);
}
