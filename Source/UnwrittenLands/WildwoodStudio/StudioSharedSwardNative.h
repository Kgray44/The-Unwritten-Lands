#pragma once
#include "CoreMinimal.h"
#include "BermudaSharedSeatAtlas.h"
#include "HanamiMeadowStripDiagnostic.h"
#include "UObject/StrongObjectPtr.h"
class AActor;class UWorld;
class UPrimitiveComponent;
namespace WildwoodStudio {
namespace HanamiTravelGrassStock {struct ReadyPlan;}
// One world owner, auxiliary visual instances only. Never owns physical
// vegetation or writes the canonical art/terrain/water/wind plan.
class FStudioSharedSward {
    struct FState;
    TUniquePtr<FState> State;
public:
    FStudioSharedSward();
    ~FStudioSharedSward();
    bool Begin(AActor& Owner,bool ActualBroadEnabled);
    void Remember(FIntPoint Key,bool Canopy,const ForestArt::TilePlan& Plan);
    void Forget(AActor& Owner,FIntPoint Key,bool Canopy);
    void Advance(AActor& Owner,UPrimitiveComponent& Surface,const FVector2D& Walker,const FVector2D& Spawn,double SpawnYaw,double Now,uint64 Seed,
        const ForestArt::CrownMetrics& Metrics,const TFunction<ForestArt::Site(double,double)>& Sample);
    bool Witness(UWorld* World,const FVector2D& WindOwner,const FVector2D& LocalM,int32 Station,bool Field)const;
    bool StripWitness(const AActor& Owner,UPrimitiveComponent& Surface,const HanamiMeadowStripDiagnostic::Strip& Strip,
        const FVector2D& StationM,int32 Station,const FVector2D& Spawn,double SpawnYaw,uint64 Seed,
        const ForestArt::CrownMetrics& Metrics,const TFunction<ForestArt::Site(double,double)>& Sample,
        std::vector<HanamiMeadowStripDiagnostic::RootRecord> Roots,bool OrdinaryComplete)const;
    // 0=busy, -1=physical/budget reject, 1=reserved. All calls game thread.
    int ReserveTravel(const HanamiTravelGrassStock::ReadyPlan&,const ForestArt::TilePlan&,const ForestArt::CrownMetrics&);
    bool CommitTravel(const HanamiTravelGrassStock::ReadyPlan&,const ForestArt::TilePlan&,bool ActualRegistered);
    bool AbortTravel(const HanamiTravelGrassStock::ReadyPlan&,bool ActualNoComponent);
    bool ReleaseTravel(const HanamiTravelGrassStock::ReadyPlan&,bool ActualUnregistered);
    bool Active() const{return State.IsValid();}
    void End(AActor& Owner);
};
}
