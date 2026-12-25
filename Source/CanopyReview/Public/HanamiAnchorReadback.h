#pragma once
#include "CoreMinimal.h"
#include "CanopyReadback.h"
#include "InstanceDataTypes.h"

class USkeletalMesh;
class UInstancedSkinnedMeshComponent;
namespace CanopyReview
{
// Bounded private renderer witness only. The native original part point must
// already have been matched to a real authored source petal by separate
// native geometry/UV evidence. No arbitrary nearest bone or source index.
struct FSingleBoneAnchorBinding
{
    int32 SourceNode=INDEX_NONE,EncodedPart=INDEX_NONE,BoneIndex=INDEX_NONE;
    FVector3f BindLocalCm=FVector3f::ZeroVector,PartLocalCm=FVector3f::ZeroVector;
    FVector4f AssemblyRows[3]{}; // exact cooked transposed affine transform
};
CANOPYREVIEW_API bool ResolveCookedSingleBoneAnchor(const USkeletalMesh& Mesh,int32 NativeSourceNode,
    const FString& ExactPartObject,FVector3f ActualNativePartPointCm,FSingleBoneAnchorBinding& Out);

struct FNativeSurfacePoint
{
    uint64 SourcePointIdentity=0;
    FVector3f NativePartCm=FVector3f::ZeroVector;
};
struct FCookedPartWitness
{
    uint64 SourcePointIdentity=0;
    FSingleBoneAnchorBinding Binding;
};
struct FCookedPartWitnessSet
{
    int32 MatchingSourceNodes=0,ExaminedSourceNodes=0,VerifiedNodes=0;
    int32 RejectedSourceNodes=0,DuplicateBones=0;
    TArray<FCookedPartWitness> Points;
};
// Native original triangle/UV receipt supplies the input coordinates. Scan
// actual assembly nodes, take only exact unique cooked mappings, and require
// two distinct authored bone indices. No nearest/guessed node fallback.
CANOPYREVIEW_API bool ResolveCookedPartWitness(const USkeletalMesh& Mesh,const FString& ExactPartObject,
    TConstArrayView<FNativeSurfacePoint> NativePoints,FCookedPartWitnessSet& Out);
struct FAttachedPointSlot
{
    FSlot Tree;
    uint64 StableTreeId=0,SourcePointIdentity=0;
    FSingleBoneAnchorBinding Binding;
};
struct FAttachedPointSample
{
    uint64 StableTreeId=0,SourcePointIdentity=0;
    int32 SourceNode=INDEX_NONE,EncodedPart=INDEX_NONE,BoneIndex=INDEX_NONE;
    FVector CurrentWorldCm=FVector::ZeroVector,PreviousWorldCm=FVector::ZeroVector;
    FMatrix ActualGpuInstanceToWorld=FMatrix::Identity;
    uint32 RenderFrame=0;
    double CapturedSeconds=0.;
};
// Read current and previous actual skinned point from renderer GPU Scene.
// Empty means unproved; callback consumer must revalidate source instance
// generation, residency and time before a future Zephyr release.
CANOPYREVIEW_API void ReadAttachedPoints(FSceneInterface* Scene,TArray<FAttachedPointSlot> Slots,
    TFunction<void(TArray<FAttachedPointSample>)> Finish);
// Exact game-thread stable native instance binding, independent of skinned
// CPU index order. Read all actual GPU rows (up to64), uniquely match the
// authoritative root affine, verify it again in the same anchor readback.
// No viewport/material WPO, world-time or inherited velocity claim.
CANOPYREVIEW_API void ReadSkinnedPartWitness(UInstancedSkinnedMeshComponent& Batch,FPrimitiveInstanceId SkinId,
    uint64 StableTreeId,const FString& ExactPartObject,TConstArrayView<FNativeSurfacePoint> NativePoints,
    TFunction<void(TArray<FAttachedPointSample>)> Finish);
}
