#pragma once
#include <cmath>
#include <cstdint>
namespace Unwritten::Hanami
{
// Portable validation of two real renderer position samples. Source identity,
// actual frame and time association must be established by native witness.
// Never calculate a velocity from screenshot timing or assumed target FPS.
struct AnchorVec {double X=0.,Y=0.,Z=0.;};
struct AnchorSample
{
    std::uint64_t TreeId=0,InstanceGeneration=0,PartIdentity=0,SourcePointIdentity=0;
    std::uint32_t RenderFrame=0;
    int SourceNode=-1,EncodedPart=-1,BoneIndex=-1;
    AnchorVec CurrentWorldM{},PreviousWorldM{};
    double ActualOwnerTime=0.,SampleDeliveredTime=0.;
    bool ActualGpuScene=false,ExactCookedSingleBone=false,NativeSourcePoint=false,ExactTimeAssociation=false,CurrentInstanceRevalidated=false;
};
struct AnchorRelease {AnchorVec PositionWorldM{},InheritedVelocityMps{};bool Qualified=false;};
inline bool Finite(AnchorVec V){return std::isfinite(V.X+V.Y+V.Z);}
inline bool ReadyAnchor(const AnchorSample& A){
    return A.TreeId&&A.InstanceGeneration&&A.PartIdentity&&A.SourcePointIdentity&&A.RenderFrame&&A.SourceNode>=0&&A.EncodedPart>=0&&A.BoneIndex>=0&&Finite(A.CurrentWorldM)&&Finite(A.PreviousWorldM)&&std::isfinite(A.ActualOwnerTime+A.SampleDeliveredTime)&&
        A.SampleDeliveredTime>=A.ActualOwnerTime&&A.SampleDeliveredTime-A.ActualOwnerTime<=.12&&A.ActualGpuScene&&A.ExactCookedSingleBone&&A.NativeSourcePoint&&A.ExactTimeAssociation&&A.CurrentInstanceRevalidated;
}
inline AnchorRelease ActualRelease(const AnchorSample& A,const AnchorSample& B,double Now){
    if(!ReadyAnchor(A)||!ReadyAnchor(B)||A.TreeId!=B.TreeId||A.InstanceGeneration!=B.InstanceGeneration||A.PartIdentity!=B.PartIdentity||A.SourcePointIdentity!=B.SourcePointIdentity||
       A.SourceNode!=B.SourceNode||A.EncodedPart!=B.EncodedPart||A.BoneIndex!=B.BoneIndex||B.RenderFrame!=A.RenderFrame+1||!std::isfinite(Now)||Now<B.SampleDeliveredTime||Now-B.ActualOwnerTime>.12)return {};
    const double Dt=B.ActualOwnerTime-A.ActualOwnerTime;if(!(Dt>0.&&Dt<=.08))return {};
    // The prior renderer position on B must be the first actual position A.
    // This rejects stale/recycled provider rows or a different render frame.
    const auto Prior=B.PreviousWorldM,Current=A.CurrentWorldM;
    if(std::hypot(std::hypot(Prior.X-Current.X,Prior.Y-Current.Y),Prior.Z-Current.Z)>.001)return {};
    const AnchorVec V{(B.CurrentWorldM.X-A.CurrentWorldM.X)/Dt,(B.CurrentWorldM.Y-A.CurrentWorldM.Y)/Dt,(B.CurrentWorldM.Z-A.CurrentWorldM.Z)/Dt};
    if(!Finite(V))return {};
    return {B.CurrentWorldM,V,true};
}
}
