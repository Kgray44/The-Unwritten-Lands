#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/StaticMesh.h"
#include "StudioBedrockTriangleSeat.h"
class UPrimitiveComponent;class UStaticMeshComponent;class AActor;
namespace WildwoodStudio {class AdaptiveMesh;}
namespace WildwoodStudio::RiverSuccession {
// Sole independent, reviewed natural shoreline shelf. No terrain writes,
// runtime resampling, source replacement, save authority or hidden collider.
struct FStudioBankShelfNative {
 bool Begin(AActor& Owner,const FString& Dir,bool TypedAdmitted);
 bool Advance(AActor& Owner,UPrimitiveComponent& Surface,const AdaptiveMesh& Terrain,uint64 Seed,const FVector2D& Walker,
     TFunctionRef<int32(const FBox&,const FTransform&,const FBox&)> ClearActual);
 bool Active()const{return Enabled;}
 void InvalidateHalo(FIntPoint Key);
 bool Reserved()const{return Enabled&&!Held;}
 bool BlocksEnvelope(const FBox& WorldBounds,const FTransform& Frame)const;
 void End(AActor& Owner);
private:
 struct FWork {bool Valid=false;TArray<FVector> Rim,Top;FVector Negative=FVector::ZeroVector;FBox Bounds=FBox(ForceInit);};
 bool Enabled=false,Held=false,Planning=false,Prepared=false,Registered=false,NeedsClearance=false,ViewWitness=false;
 TStrongObjectPtr<UStaticMesh> Mesh;
 TWeakObjectPtr<UStaticMeshComponent> Component;
 BedrockTriangleSeat::Indexed Geometry;
 BedrockTriangleSeat::Rim Rim;
 TFuture<FWork> Future;
 FWork Work;
 FTransform LocalPose=FTransform::Identity,ActualPose=FTransform::Identity;
 int32 ContactIndex=0;uint64 LastFrame=MAX_uint64;
 double MaxContactError=0.,MinBurial=1.e9,MaxBurial=0.;
 bool Hold(AActor& Owner,const TCHAR* Reason);
 void Remove(AActor& Owner);
};
}
