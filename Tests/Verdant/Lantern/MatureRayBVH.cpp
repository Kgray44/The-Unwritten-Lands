// Portable exact-ray/BVH contract; compile only in a separately admitted slot.
#include "../../../Source/CanopyReview/Private/LanternCoverageBVH.h"
#include <cassert>
#include <iostream>
using namespace LanternRayWitness;
int main()
{
    Tree T;
    std::vector<Triangle> Source={{{{0,0,2}},{{1,0,2}},{{0,1,2}},0},
                                  {{{0,0,4}},{{1,0,4}},{{0,1,4}},0},
                                  {{{0,0,6}},{{1,0,6}},{{0,1,6}},1}};
    // Exercise a proper branch split, preserving distinct material roles.
    for(int32_t I=0;I<100;++I)
        Source.push_back({{{10.+I,0.,2.}},{{11.+I,0.,2.}},{{10.+I,1.,2.}},2});
    assert(T.Build(std::move(Source)));
    Spans A;
    assert(T.Trace({{.2,.2,0}},{{0,0,1}},8,A));
    assert(A[0].Hit()&&A[0].Near==2&&A[0].Far==4&&A[1].Near==6&&!A[2].Hit());
    Spans Reverse;
    assert(T.Trace({{.2,.2,8}},{{0,0,-1}},8,Reverse));
    assert(Reverse[0].Near==4&&Reverse[0].Far==6&&Reverse[1].Near==2);
    Spans Scaled;
    // Local direction deliberately nonunit: world parameter t unchanged.
    assert(T.Trace({{.2,.2,0}},{{0,0,.5}},20,Scaled));
    assert(Scaled[0].Near==4&&Scaled[0].Far==8&&Scaled[1].Near==12);
    Spans Miss;assert(T.Trace({{3,3,0}},{{0,0,1}},8,Miss));assert(!Miss[0].Hit());
    std::cout<<"Mature BVH exact CPU rays PASS\n";
}
