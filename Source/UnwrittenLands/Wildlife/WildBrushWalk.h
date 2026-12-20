#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"

class ALivingWilds;
class AIsland;
class UPoseableMeshComponent;
class UProceduralMeshComponent;
struct FStreamableHandle;
struct FWildSite;
struct FWildWalk;
class UBoxComponent;
namespace Wilds { struct Pose; }

// One private editor presentation per admitted walk. Never a world owner.
struct FWildBrushWalk
{
    uint64 Generation=0;
    void Present(ALivingWilds& Owner,const AIsland& Island,const FWildSite& Site,
                 const Wilds::Pose& Animal,double Now,UProceduralMeshComponent& Original,
                 const FWildWalk* Walk);
    bool Draws(const UProceduralMeshComponent* Original) const;
    void Clear();
private:
    TSharedPtr<FStreamableHandle> Load;
    TWeakObjectPtr<UPoseableMeshComponent> Body;
    TWeakObjectPtr<UProceduralMeshComponent> Fallback;
    TArray<FMatrix44f> Matrices;
    TArray<FVector3f> Skin;
    static bool ReadBarrier(const FWildWalk* Walk,const FWildSite& Site,bool& Trial,const UBoxComponent*& Box);
    void ReleaseBody();
    int32 OutsideLeg=INDEX_NONE;
    bool RunIn=false;
    bool Listening=false;
    double ListeningPitch[4]={};
    bool Rejected=false;
    double Last=-1.;
};
#endif
