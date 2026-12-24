#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <cstdio>
namespace A=WildwoodStudio::ForestArt;
int main()
{
    A::CrownMetrics m{{8.,6.,4.},{5.,3.,2.}};
    const A::Site humid{true,12.,0.,0.,0.,1.,.1,.78,.55,.48,.65,.18,4.,false,false};
    assert(!A::AlderHabitat(humid,.1,&m,0));
    for(unsigned i=0;i<3;++i)m.Scans[unsigned(A::Role::AlderYoung)][i]={.8,.8,1.}; // synthetic shape fixture
    for(unsigned i=0;i<3;++i){assert(A::AlderHabitat(humid,.1,&m,i));auto wet=humid;wet.Wet=true;assert(!A::AlderHabitat(wet,.1,&m,i));auto dry=humid;dry.Moisture=.2;assert(!A::AlderHabitat(dry,.1,&m,i));}
    for(unsigned i=0;i<1000;++i){const double scale=A::AlderNativeScale(i);assert(scale>=.93&&scale<=1.07);}
    assert(A::Variants(A::Role::AlderYoung)==3&&A::Young(A::Role::AlderYoung)&&A::StaticYoung(A::Role::AlderYoung)&&!A::Mature(A::Role::AlderYoung));
    std::puts("PASS Alder scoped source, dry habitat and native scale");
}
