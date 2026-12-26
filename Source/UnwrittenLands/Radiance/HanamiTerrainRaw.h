#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "Misc/ScopeLock.h"
namespace Radiance::HanamiTerrainRaw {
struct FRequest{uint32 Id=0;FVector Eye=FVector::ZeroVector,Direction=FVector::ZeroVector;double Fov=0.;bool IncludeTransmission=false;};
struct FPlane{FName Name;int32 Format=0,BytesPerPixel=0;bool SRGB=false;TArray<uint8> Bytes;};
struct FResult{uint32 Id=0;uint64 Frame=0;FIntPoint Size=FIntPoint::ZeroValue;FVector Eye=FVector::ZeroVector,Direction=FVector::ZeroVector;double Fov=0.;FVector4f Z=FVector4f(0,0,0,0);float PreExposure=0.f;FMatrix ClipToWorld=FMatrix::Identity;FVector2D Jitter=FVector2D::ZeroVector;FVector ViewOrigin=FVector::ZeroVector;TArray<FPlane> Planes;};
inline FCriticalSection Gate;inline FRequest Requested;inline FResult Completed;
inline bool Request(FRequest R){FScopeLock L(&Gate);if(!R.Id||Requested.Id||Completed.Id)return false;Requested=R;return true;}
inline FRequest GetRequest(){FScopeLock L(&Gate);return Requested;}
inline void Publish(FResult&& R){FScopeLock L(&Gate);if(Requested.Id==R.Id&&R.Id&&!Completed.Id){Completed=MoveTemp(R);Requested={};}}
inline bool Poll(uint32 Id,FResult& R){FScopeLock L(&Gate);if(!Id||Completed.Id!=Id)return false;R=MoveTemp(Completed);Completed={};return true;}
inline void Cancel(){FScopeLock L(&Gate);Requested={};Completed={};}
}
#endif
