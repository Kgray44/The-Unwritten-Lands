#include "../../Source/UnwrittenLands/WildwoodStudio/StudioStableStreamPacing.h"
#include <cassert>
namespace S=WildwoodStudio::StableStreaming;
int main(){
    S::MotionLease M;assert(!M.Update(1.,0.));assert(M.Update(1.,150.));assert(M.Update(1.1,0.));assert(!M.Update(1.3,0.));
    assert(S::Choose(false,true,false,false)==S::Work::Ordinary);
    assert(S::Choose(true,false,false,false)==S::Work::Ordinary);
    assert(S::Choose(true,true,false,false)==S::Work::CriticalNear);
    assert(S::Choose(true,true,true,false)==S::Work::CriticalCanopy);
    assert(S::Choose(true,true,true,true)==S::Work::DeferOuter);
    const auto Complete=[](int,int){return true;};
    assert(S::Complete(0,0,S::CanopyFull,16,Complete));
    const auto Missing=[](int X,int Y){return X!=5||Y!=0;};
    assert(S::Complete(0,0,S::NearSafe,16,Missing));
    assert(!S::Complete(0,0,S::CanopyFull,16,Missing));
    const auto Failed=[](int X,int Y){return X!=-3||Y!=-3;}; // failed is not contained
    assert(!S::Complete(0,0,S::NearSafe,16,Failed));
    const auto Edge=[](int X,int Y){assert(X>=-16&&X<16&&Y>=-16&&Y<16);return true;};
    assert(S::Complete(-16,-16,S::CanopyFull,16,Edge));
}
