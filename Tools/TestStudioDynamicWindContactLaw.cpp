#include "StudioDynamicWindContactLaw.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::DynamicWindContactStudy;
int main(){
 auto C=ActualCapsule({10.,20.,100.},{0.,0.,1.},44.,96.,true);
 assert(C.Valid&&C.A.Z==48.&&C.B.Z==152.&&C.RadiusCm==44.);
 assert(!ActualCapsule({10.,20.,100.},{0.,0.,1.},44.,96.,false).Valid);
 assert(!ActualCapsule({10.,20.,100.},{0.,0.,2.},44.,96.,true).Valid);
 assert(!ActualCapsule({10.,20.,100.},{0.,0.,1.},44.,43.,true).Valid);
 Budget B;assert(!B.Add(1958,0,256,8));assert(!B.Add(1958,2,4,8));assert(B.Add(1958,0,4,8));assert(B.Transforms==46992);
 assert(B.Add(1044,0,4,8));assert(B.Add(422,0,4,8));assert(!B.Add(10,0,4,8));
 std::puts("PORTABLE_DYNAMIC_WIND_CONTACT_SOURCE_CAP_AND_CAPSULE_PASS_NO_NATIVE_OPTICAL");
}
