#pragma once
#include "CoreMinimal.h"
#include "ReelRecord.generated.h"

USTRUCT()
struct FReelItemRecord
{
    GENERATED_BODY()
    UPROPERTY() uint64 Instance=0;
    UPROPERTY() uint64 Definition=0;
    UPROPERTY() uint64 Version=0;
    UPROPERTY() double AngleRad=0.;
};

// Waymark and the owning controller share this one record. Format 0 is
// reserved for legacy saves. No shot, speed, inventory grant or quote.
USTRUCT()
struct FReelRecord
{
    GENERATED_BODY()
    UPROPERTY() int32 Format=0;
    UPROPERTY() uint64 OwnerId=0;
    UPROPERTY() uint64 Device=0;
    UPROPERTY() uint64 Revision=0;
    UPROPERTY() uint64 Catalog=0;
    UPROPERTY() double EnergyJ=0.;
    UPROPERTY() TArray<FReelItemRecord> Items;

    // Send an entire revision together, including its returned parts.
    bool NetSerialize(FArchive& Ar,UPackageMap*,bool& Ok)
    {
        FReelRecord Copy=*this;
        Ar << Copy.Format << Copy.OwnerId << Copy.Device << Copy.Revision << Copy.Catalog << Copy.EnergyJ;
        const int32 Count=Copy.Format==1 ? 9 : 0;
        if (Copy.Format<0 || Copy.Format>1 || (Ar.IsSaving() && Copy.Items.Num()!=Count))
        {
            Ar.SetError();
            Ok=false;
            return true;
        }
        if (Ar.IsLoading()) Copy.Items.SetNum(Count);
        for (auto& P:Copy.Items) Ar << P.Instance << P.Definition << P.Version << P.AngleRad;
        Ok=!Ar.IsError();
        if (Ok && Ar.IsLoading()) *this=MoveTemp(Copy);
        return true;
    }
};

template<> struct TStructOpsTypeTraits<FReelRecord> : TStructOpsTypeTraitsBase2<FReelRecord>
{
    enum { WithNetSerializer=true };
};
