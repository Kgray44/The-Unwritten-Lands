#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiGpuAnchorContract.h"
#include <cassert>
using namespace Unwritten::Hanami;
int main(){
    AnchorSample A{1,2,3,4,10,1,2,3,{2.,1.,4.},{1.9,1.,4.},2.,2.02,true,true,true,true,true};
    AnchorSample B=A;B.RenderFrame=11;B.PreviousWorldM=A.CurrentWorldM;B.CurrentWorldM={2.1,1.01,3.98};B.ActualOwnerTime=2.05;B.SampleDeliveredTime=2.07;
    const auto R=ActualRelease(A,B,2.08);assert(R.Qualified&&std::abs(R.InheritedVelocityMps.X-2.)<1.e-9);
    auto Wrong=B;Wrong.InstanceGeneration=9;assert(!ActualRelease(A,Wrong,2.08).Qualified);Wrong=B;Wrong.RenderFrame=12;assert(!ActualRelease(A,Wrong,2.08).Qualified);
    Wrong=B;Wrong.NativeSourcePoint=false;assert(!ActualRelease(A,Wrong,2.08).Qualified);Wrong=B;Wrong.ExactTimeAssociation=false;assert(!ActualRelease(A,Wrong,2.08).Qualified);
    Wrong=B;Wrong.PreviousWorldM.X+=.1;assert(!ActualRelease(A,Wrong,2.08).Qualified);assert(!ActualRelease(A,B,2.3).Qualified);
}
