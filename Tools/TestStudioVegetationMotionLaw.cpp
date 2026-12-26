#include "StudioVegetationMotionLaw.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::VegetationMotion;
int main(){
 Node A{{1,2,3,4},{16,-16},{2.,-1.},.4,5.,.2,true,true,true},B=A;
 B.Seconds=5.5;B.WindMps={4.,1.};B.Gust=.8;
 auto M=Interpolate(A,B,5.25,5.6);assert(M.Valid&&M.Mps.X==3.&&M.Mps.Y==0.&&M.Gust==.5&&M.CanopyAvailable);
 assert(!Interpolate(A,B,5.6,5.6).Valid);assert(!Interpolate(A,B,5.25,7.1).Valid);
 B.Id.Canopy++;assert(!Interpolate(A,B,5.25,5.6).Valid);B=A;B.Seconds=5.5;B.WorldM.X++;assert(!Interpolate(A,B,5.25,5.6).Valid);
 Contact C{{5.,6.},{1.,0.},10.,.8,1.,12};
 assert(EvaluateContact(C,{5.,6.},10.).X==1.);
 assert(EvaluateContact(C,{6.,6.},10.).X==0.);
 assert(EvaluateContact(C,{5.,6.},9.99).X==0.);
 assert(EvaluateContact(C,{5.,6.},11.61).X==0.);
 assert(Recovery(.4)<0.&&Recovery(.8)>0.);
 assert(std::abs(Recovery(.8))<std::abs(Recovery(.4)));
 std::array<Contact,MaxContacts> Trail{};Trail.fill(C);
 assert(std::hypot(ContactSum(Trail,{5.,6.},10.).X,ContactSum(Trail,{5.,6.},10.).Y)<=1.000001);
 std::puts("PORTABLE_VEGETATION_MOTION_LAW_OWNER_IDENTITY_AND_DAMPED_CONTACT_PASS_NO_NATIVE_GPU_OR_OPTICAL");
}
