#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "HanamiTravelGrassPlan.h"
namespace WildwoodStudio {
struct FStudioTravelGrassState {
    using Key=HanamiTravelGrassStock::Key;
    using Ready=HanamiTravelGrassStock::ReadyPlan;
    struct FPrepared {
        Ready Row;ForestArt::TilePlan Supplement;
        std::set<uint64> CanonicalNearIds,CanonicalOwnerIds;
    };
    struct FJob {
        FIntPoint Focus=FIntPoint::ZeroValue;
        bool RankOnly=false;
        std::vector<Key> Ranked;
        FPrepared Prepared;
    };
    bool Enabled=false,SharedReservation=false,Hold=false;
    TOptional<FIntPoint> RankedFocus;
    std::vector<Key> Ranked;
    std::size_t NextRank=0;
    std::map<Key,FPrepared> Cache;
    TFuture<FJob> Pending;
    HanamiTravelGrassStock::LeaseBook Book;
    uint64 Generation=0;
    double NextNativeAt=0.;
    void Wait(){if(Pending.IsValid()){Pending.Wait();Pending.Reset();}}
};
}
