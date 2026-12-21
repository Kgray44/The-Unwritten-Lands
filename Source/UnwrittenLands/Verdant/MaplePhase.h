#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Math/RandomStream.h"
#include "Misc/Crc.h"

namespace Verdant::Wildwood
{
// The HISM cluster builder advances its random stream once per logical
// instance, before reordering for rendering. Always sample the entire
// original roster, even when this component gets only a subset.
inline bool MaplePhases(int32 Seed,int32 OriginalCount,TConstArrayView<int32> Ordinals,TArray<float>& Values)
{
    if (Seed<=0 || OriginalCount<=0 || Ordinals.IsEmpty() || !Values.IsEmpty()) return false;
    FRandomStream Stream(Seed);
    for (int32 Row=0;Row<OriginalCount;++Row)
    {
        const float Phase=Stream.GetFraction();
        if (Ordinals.IsValidIndex(Values.Num()) && Ordinals[Values.Num()]==Row) Values.Add(Phase);
    }
    return Values.Num()==Ordinals.Num();
}

// Calibration with unchanged memberships. Refuse a changed roster even
// when material creation succeeded. This reads GT data only.
struct FMapleCalibration
{
    struct FExpected { unsigned Key; int32 Count; uint32 Pose; };
    static constexpr FExpected Groups[]={
        {11202,955,0xa419bd53u},{11203,305,0x9c48ed98u},{808,99,0x24ce1a2bu},
        {809,100,0xc16f7d6eu},{810,98,0xb7189654u},{812,29,0xa2218f05u},{813,38,0xfb8eb11cu}};
    uint32 Seen=0;
    bool Complete() const { return Seen==(1u<<UE_ARRAY_COUNT(Groups))-1u; }

    static bool Populate(UHierarchicalInstancedStaticMeshComponent& Group,const TArray<FTransform>& Rows)
    {
        if (Group.GetInstanceCount() || Group.NumCustomDataFloats || Group.IsRegistered()) return false;
        TArray<int32> Ordinals;
        for (int32 I=0;I<Rows.Num();++I) Ordinals.Add(I);
        TArray<float> Values;
        if (!MaplePhases(Group.InstancingRandomSeed,Rows.Num(),Ordinals,Values)) return false;
        Group.bAutoRebuildTreeOnInstanceChanges=false;
        Group.SetNumCustomDataFloats(1);
        Group.AddInstances(Rows,false,false,false);
        for (int32 I=0;I<Values.Num();++I)
            if (!Group.SetCustomDataValue(I,0,Values[I],false)) return false;
        Group.bAutoRebuildTreeOnInstanceChanges=true;
        Group.BuildTreeIfOutdated(false,true);
        return true;
    }

    bool Read(const UHierarchicalInstancedStaticMeshComponent& Group,unsigned Key,uint32 Pose,int32 Seed)
    {
        const auto& Data=Group.PerInstanceSMCustomData;
        if (Group.InstancingRandomSeed!=Seed || Group.NumCustomDataFloats!=1 ||
            !Group.AdditionalRandomSeeds.IsEmpty() || Data.Num()!=Group.GetInstanceCount()) return false;
        for (uint32 I=0;I<UE_ARRAY_COUNT(Groups);++I)
        {
            const auto& G=Groups[I];
            if (Key!=G.Key) continue;
            if ((Seen&(1u<<I)) || Pose!=G.Pose || Data.Num()!=G.Count) return false;
            FRandomStream Stream(Seed);
            for (float Value:Data) if (Value!=Stream.GetFraction()) return false;
            Seen|=1u<<I;
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_ORDINAL key=%u seed=%d n=%d crc=%08x"),
                Key,Seed,G.Count,FCrc::MemCrc32(Data.GetData(),int32(Data.Num()*sizeof(float))));
            return true;
        }
        return false;
    }
};
}
#endif
