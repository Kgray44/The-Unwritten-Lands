#pragma once
#include "WildAwareness.h"
#include "WildMotion.h"
#include "Engine/World.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif

namespace Wilds
{
struct Walker
{
    FVector Feet;
    double Speed,StillFor;
    double SightCm=StandingSightCm;

    bool SightBlocked(UWorld& World,FVector At,uint32 Key,double Now) const
    {
        const FVector Aim=Feet+FVector(0.,0.,SightCm);
        const bool Blocked=World.LineTraceTestByObjectType(At,Aim,FCollisionObjectQueryParams(ECC_WorldStatic));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        static const bool Inspect=FParse::Param(FCommandLine::Get(),TEXT("WildsAudit")) &&
                                  FParse::Param(FCommandLine::Get(),TEXT("WildPosture"));
        if (Inspect)
            UE_LOG(LogTemp,Display,TEXT("WILDS_SIGHT key=%u time=%.6f from=%.3f,%.3f,%.3f feet=%.3f,%.3f,%.3f aim_z=%.3f speed=%.4f still=%.4f blocked=%d"),
                Key,Now,At.X,At.Y,At.Z,Feet.X,Feet.Y,Feet.Z,Aim.Z,Speed,StillFor,int32(Blocked));
#else
        (void)Key;
        (void)Now;
#endif
        return Blocked;
    }
};

inline bool OccupiedLane(const FWildSite& Site,TConstArrayView<Walker> Players)
{
    const FVector Across(-Site.Forward.Y,Site.Forward.X,0.);
    for (const auto& Player:Players)
    {
        const FVector Delta=(Player.Feet-Site.Origin)*.01;
        if (RefugeBlocked(Delta|Site.Forward,Delta|Across,Delta.Z,Player.Speed)) return true;
    }
    return false;
}

struct SenseWork
{
    int Positions=0,Traces=0,WaterTests=0,DeerSweeps=0;
    int SquirrelPlans=0,SquirrelProbes=0,SquirrelSweeps=0;
};

// Authority only. The render cache, viewer direction, photograph and journal
// have no part in deciding whether the animal sees or hears an approach.
inline Cue PlayerCue(UWorld& World,const AIsland& Land,const FWildSite& Site,double Now,
                     TConstArrayView<Walker> Players,SenseWork& Work,FVector& Away,bool Audit=false)
{
    if (Site.Kind>Squirrel || Players.IsEmpty()) return Cue::None;
    const auto Type=Species(Site.Kind);
    const auto& Definition=Catalogue[Type];
    const bool Directional=Type==Squirrel;
    Cue NearestCue=Cue::None;
    double Nearest=1.e20;
    const auto At=[&](FVector P)->Cue
    {
        for (const Walker& Visitor:Players)
        {
            const Encounter Approach{.0001*FVector::DistSquared2D(Visitor.Feet,P),
                (Visitor.Feet.Z-P.Z)*.01,Visitor.Speed,Visitor.StillFor};
            const Cue Result=Notice(Type,Approach,Site.bAlarm);
            if (Approach.PlanarSquared>Nearest) continue;
            Work.Traces+=int(Result==Cue::Sight);
            const bool Blocked=Result==Cue::Sight && Visitor.SightBlocked(World,P,Site.Key,Now);
            if (Audit && Directional && Approach.PlanarSquared<100.)
                UE_LOG(LogTemp,Display,TEXT("WILDS_ENCOUNTER key=%u clock=%.3f animal_cm=%.2f,%.2f,%.2f range_m=%.3f speed_mps=%.3f cue=%d tested=%d blocked=%d sensed=%d"),
                    Site.Key,Now,P.X,P.Y,P.Z,FMath::Sqrt(Approach.PlanarSquared),Visitor.Speed,int32(Result),
                    int32(Result==Cue::Sight),int32(Blocked),int32(Perceived(Result,Blocked)));
            if (Perceived(Result,Blocked))
            {
                if (!Directional) return Result;
                const auto Out=(P-Visitor.Feet).GetSafeNormal2D();
                if (Approach.PlanarSquared==Nearest &&
                    (Out.X<Away.X || (Out.X==Away.X && Out.Y<=Away.Y))) continue;
                Nearest=Approach.PlanarSquared;
                NearestCue=Result;
                Away=Out;
            }
        }
        return Cue::None;
    };

    // Preserve existing refuge checks. A climber is sensed at its current grip.
    if (Type!=Gull && Type!=Trout && Type!=Squirrel)
    {
        const double Height=Type==Rabbit ? 17. : 36.;
        const auto Home=At(Site.Origin+FVector(0,0,Height));
        if (Home!=Cue::None) return Home;
    }
    // The survey origin remains the persistent home. A traveller's
    // observer range and weather follow its current grip or bound.
    const FVector Centre=Directional ? SquirrelPoint(Site,Now) : Site.Origin;
    const double Radius=ReachCm[Type]+100.*AlertDistance(Type,6.5,Site.bAlarm);
    bool Relevant=false;
    for (const Walker& Visitor:Players)
        if (FVector::DistSquared2D(Visitor.Feet,Centre)<=Radius*Radius) {Relevant=true;break;}
    if (!Relevant) return Cue::None;
    const auto Sky=Land.ClimateAt(Now);
    const FVector Wind=FVector(Land.WindAt(Now),0.).GetClampedToMaxSize(40.);
    const double Gust=Land.GustAt(Centre,Now);
    const double ActivityLevel=Activity(Type,Sky.Elevation,Land.RainAt(Centre,Now),Wind.Size()+Gust,Site.Shelter);
    for (int Index=0;Index<Definition.Group;++Index)
    {
        ++Work.Positions;
        const auto Animal=Motion(Land,Site,Index,Now,ActivityLevel,Gust,Wind);
        if (!Animal.Valid) continue;
        const auto Response=At(Animal.Position);
        if (Response!=Cue::None) return Response;
    }
    return NearestCue;
}
}
