#pragma once
#include "CoreMinimal.h"
#include "ForestArtNative.h"
class AActor;class UPrimitiveComponent;
namespace WildwoodStudio {
class FStudioWildGrass{
 struct FState;TUniquePtr<FState> State;
public:
 FStudioWildGrass();~FStudioWildGrass();
 bool Begin(AActor& Owner,bool ExplicitArt);
 void Remember(FIntPoint Key,bool Canopy,const ForestArt::TilePlan& Plan);
 void Forget(AActor& Owner,FIntPoint Key,bool Canopy);
 bool Tick(AActor& Owner,UPrimitiveComponent& Surface,FVector2D Walker,FVector2D Velocity,FVector2D Wind,double Now,uint64 Seed,const ForestArt::CrownMetrics& Metrics,
     FVector2D Spawn,double SpawnYaw,const TFunction<ForestArt::Site(double,double)>& Sample);
 bool ReadyAt(FIntPoint Focus,bool Medium=false)const;
 bool Witness(FVector2D LocalM,int32 Station,bool Field,unsigned& Roots)const;
 bool Active()const{return State.IsValid();}
 bool NeedsCurrentWindSample()const;
 void End(AActor& Owner);
};
}
