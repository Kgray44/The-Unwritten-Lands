#pragma once

#include "CoreMinimal.h"
#include "HAL/PlatformMemory.h"
#include "UObject/ObjectKey.h"

// A game-thread cache of the exact arrays handed to AddInstances, scoped
// to one AIsland generation. No components or renderer resources stay alive.
struct FMeadowResidency
{
    struct FInputs
    {
        FGuid World;
        FObjectKey Mesh, Material;
        int32 Seed, Version;
        float Radius, Relief, Cover, Clearance;
        bool Slope;
        bool operator==(const FInputs&) const = default;
    };

    static constexpr SIZE_T Budget=1536*1024;
    static constexpr int32 MaxRetired=48;
    static constexpr int32 MaxKeys=176+MaxRetired;
    // A Windward sprint reversal can take 10.53 wall seconds before the last
    // patch is needed again. Slot and byte limits always evict sooner if full.
    static constexpr double ReturnSeconds=11.;
    struct FExpiry { FIntPoint Key; double Until; };
    TMap<FIntPoint,TArray<FTransform>> Arrays;
    TArray<FExpiry,TInlineAllocator<MaxRetired>> Retired;
    TOptional<FInputs> Inputs;
    SIZE_T Bytes=0;
    double Now=0.,NextCheck=0.;
    bool Allowed=false;
    int32 Hits=0,Reused=0;

    // A settled scan can skip up to one metre of travel. Remember the
    // unbuilt centres in that outer ring so a sprint cannot skip entry.
    static constexpr int32 MaxEdge=16;
    TArray<FVector,TInlineAllocator<MaxEdge>> Edge;
    double EdgeRadius=0.;
    bool EdgeOverflow=false;

    void BeginEdge(double Radius)
    {
        Edge.Reset();
        EdgeRadius=Radius;
        EdgeOverflow=false;
    }

    void NoteEdge(const FVector& Center)
    {
        if (Edge.Num()<MaxEdge) Edge.Add(Center);
        else EdgeOverflow=true;
    }

    bool Entered(const FVector& Eye,const FVector& Look,double Radius) const
    {
        if (EdgeOverflow || Radius!=EdgeRadius) return true;
        for (const auto& Center:Edge)
        {
            const FVector D=Center-Eye;
            if (D.SizeSquared()>Radius*Radius) continue;
            const double Distance=D.Size();
            if (Distance<=Radius && (Distance<=2750. || (D|Look)>=-.15*Distance)) return true;
        }
        return false;
    }

    void DiscardOldest()
    {
        const FIntPoint Key=Retired[0].Key;
        Bytes-=Arrays.FindChecked(Key).GetAllocatedSize();
        Arrays.Remove(Key);
        Retired.RemoveAt(0,1,EAllowShrinking::No);
    }

    void Begin(double Seconds,const FInputs& Current)
    {
        Now=Seconds;
        if (Now>=NextCheck)
        {
            const auto Stats=FPlatformMemory::GetStats();
            using EStatus=FPlatformMemoryStats::EMemoryPressureStatus;
            const auto Pressure=Stats.GetMemoryPressureStatus();
            Allowed=Stats.AvailablePhysical>=uint64(2048)*1024*1024 &&
                    Pressure!=EStatus::Warning && Pressure!=EStatus::Critical;
            NextCheck=Now+1.;
        }
        if (!Allowed || !Inputs || !(*Inputs==Current))
        {
            Arrays.Empty();
            Retired.Reset();
            Bytes=0;
            Inputs=Current;
        }
        while (!Retired.IsEmpty() && Retired[0].Until<Now) DiscardOldest();
    }

    void Retire(FIntPoint Key)
    {
        if (!Arrays.Contains(Key)) return;
        if (Retired.Num()==MaxRetired) DiscardOldest();
        Retired.Add(FExpiry{Key,Now+ReturnSeconds});
    }

    bool Take(FIntPoint Key,TArray<FTransform>& Plants)
    {
        if (!Arrays.Contains(Key)) return false;
        const int32 Index=Retired.IndexOfByPredicate([Key](const FExpiry& E){return E.Key==Key;});
        if (Index==INDEX_NONE) return false;
        Retired.RemoveAt(Index,1,EAllowShrinking::No);
        Arrays.RemoveAndCopyValue(Key,Plants);
        Bytes-=Plants.GetAllocatedSize();
        ++Hits;
        Reused+=Plants.Num();
        return true;
    }

    void Remember(FIntPoint Key,TArray<FTransform>&& Plants)
    {
        const SIZE_T Charge=Plants.GetAllocatedSize();
        if (!Allowed || Plants.IsEmpty() || Charge>Budget || Arrays.Contains(Key)) return;
        while (!Retired.IsEmpty() && (Bytes+Charge>Budget || Arrays.Num()>=MaxKeys)) DiscardOldest();
        if (Bytes+Charge>Budget || Arrays.Num()>=MaxKeys) return;
        Bytes+=Charge;
        Arrays.Add(Key,MoveTemp(Plants));
    }
};
