#pragma once
#include "HomeRules.h"
#include "UObject/ObjectKey.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

// Private rendering adapter. Never change seed inputs, collision, the ledger or
// the residency cache. The island still owns admission, tile keys and eviction.
struct FHomeMeadow
{
    using FPad=FHomeGroundPad;
    using FCells=TMap<FIntPoint,TArray<FPad>>;
    using FBatches=TMap<FIntPoint,TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>>;
    FCells Cells;
    TSet<FIntPoint> Dirty;
    FGuid World;
    int32 Serial=-1;

    bool Sync(const UHomestead& H,double TileSize,const FBatches& Tiles)
    {
        Dirty.Reset();
        const bool Ready=H.CollisionReady();
        const auto& State=H.State();
        const int32 Revision=Ready ? State.Serial : 0;
        if (Serial!=Revision || World!=State.World)
        {
            Serial=Revision;
            World=State.World;
            FCells Next;
            for (const auto& Pad : H.GroundPads())
            {
                // Rotated half-diagonal plus extra room for a border clump.
                constexpr double Edge=465.;
                auto Cell=[TileSize](double V){return FMath::FloorToInt32(V/TileSize);};
                for (int X=Cell(Pad.At.X-Edge);X<=Cell(Pad.At.X+Edge);++X)
                    for (int Y=Cell(Pad.At.Y-Edge);Y<=Cell(Pad.At.Y+Edge);++Y)
                        Next.FindOrAdd(FIntPoint(X,Y)).Add(Pad);
            }
            for (const auto& Old : Cells)
            {
                const auto* New=Next.Find(Old.Key);
                if ((!New || *New!=Old.Value) && Tiles.Contains(Old.Key)) Dirty.Add(Old.Key);
            }
            for (const auto& New : Next)
                if (!Cells.Contains(New.Key) && Tiles.Contains(New.Key)) Dirty.Add(New.Key);
            Cells=MoveTemp(Next);
        }
#if WITH_EDITOR
        if (Probe==1 && !Cells.IsEmpty())
        {
            for (const auto& Cell : Cells) if (Tiles.Contains(Cell.Key) && Cell.Value[0].Tent)
            {
                TentId=Cell.Value[0].Id;
                if (const auto* Initial=Tiles.FindChecked(Cell.Key).Get())
                {
                    if (!Initial->IsRegistered()) { Probe=-1; return false; }
                    Seen.Add(Cell.Key,FObjectKey(Initial));
                }
                Before.Add(Cell.Key,Read(Tiles,Cell.Key));
            }
            if (!Before.IsEmpty()) Probe=2;
        }
        if (Probe==3)
        {
            // Retire these live tiles once more with the very same tent in place.
            for (const auto& Pair : Before) Dirty.Add(Pair.Key);
            Submitted.Reset();
            Probe=4;
        }
#endif
        return !Dirty.IsEmpty();
    }

    bool Filter(FIntPoint Key,TArray<FTransform>& Plants,const FBox& Mesh,double Clearance)
    {
        const auto* Pads=Cells.Find(Key);
        if (!Pads || !Mesh.IsValid) return false;
        const int Removed=Plants.RemoveAll([&](const FTransform& Plant)
        {
            const FBox Box=Mesh.TransformBy(Plant);
            for (const auto& Pad : *Pads)
                if (Pad.Covers(Box,Clearance)) return true;
            return false;
        });
#if WITH_EDITOR
        if ((Probe==2 || Probe==4) && Before.Contains(Key)) Submitted.Add(Key,Plants);
#endif
        return Removed>0;
    }

#if WITH_EDITOR
    // Private replay only. Read back the actual component transforms, including
    // original order, before placement, on both admissions and after removal.
    int Probe=0;
    FGuid TentId;
    TMap<FIntPoint,TArray<FTransform>> Before,Trimmed,Submitted;
    TMap<FIntPoint,FObjectKey> Seen;
    static TArray<FTransform> Read(const FBatches& Tiles,FIntPoint Key)
    {
        TArray<FTransform> Out;
        if (const auto* Batch=Tiles.FindChecked(Key).Get())
            for (int I=0; I<Batch->GetInstanceCount(); ++I)
            {
                FTransform T;
                if (Batch->GetInstanceTransform(I,T,false)) Out.Add(T);
            }
        return Out;
    }
    void Observe(const FBatches& Tiles)
    {
        if (Probe!=2 && Probe!=4 && Probe!=5) return;
        if (Probe==5 && !Cells.IsEmpty()) return;
        for (const auto& Pair : Before) if (!Tiles.Contains(Pair.Key)) return;
        int Raw=0,Shown=0;
        for (const auto& Pair : Before)
        {
            const auto* Pads=Cells.Find(Pair.Key);
            if (Probe!=5 && (!Pads || (*Pads)[0].Id!=TentId)) { Probe=-1; return; }
            const auto Plants=Read(Tiles,Pair.Key);
            const auto* Current=Tiles.FindChecked(Pair.Key).Get();
            if (!Plants.IsEmpty())
            {
                if (!Current || !Current->IsRegistered() ||
                    (Seen.Contains(Pair.Key) && Seen.FindChecked(Pair.Key)==FObjectKey(Current)))
                { Probe=-1; return; }
                Seen.Add(Pair.Key,FObjectKey(Current));
            }
            if (Probe!=5 && !Pair.Value.IsEmpty())
            {
                const auto* Sent=Submitted.Find(Pair.Key);
                if (!Sent || Sent->Num()!=Plants.Num()) { Probe=-1; return; }
                for (int I=0;I<Plants.Num();++I)
                    if (!(*Sent)[I].Equals(Plants[I],.002)) { Probe=-1; return; }
            }
            if (Probe==2) Trimmed.Add(Pair.Key,Plants);
            const auto& Expected=Probe==5 ? Pair.Value : Trimmed.FindChecked(Pair.Key);
            if (Expected.Num()!=Plants.Num()) { Probe=-1; return; }
            for (int I=0;I<Plants.Num();++I)
                if (!Expected[I].Equals(Plants[I],.0001)) { Probe=-1; return; }
            Raw+=Pair.Value.Num();
            Shown+=Trimmed.FindChecked(Pair.Key).Num();
        }
        UE_LOG(LogTemp,Display,TEXT("HOME_GRASS stage=%d tiles=%d original=%d masked=%d"),Probe,Before.Num(),Raw,Shown);
        if (Shown>=Raw) { Probe=-1; return; }
        if (++Probe==6) { Before.Reset(); Trimmed.Reset(); Submitted.Reset(); Seen.Reset(); }
    }
#endif
};
