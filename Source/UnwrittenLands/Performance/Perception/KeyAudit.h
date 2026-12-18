#pragma once
#include "CoreMinimal.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "TileLedger.h"
#include <functional>
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

namespace Unwritten::Perception
{
// Instantiated only by the additional print-only KeyPatch experiment. A
// changed identity rejects the recording. No asset or pointer is exported.
class FKeyAudit final
{
    FTileLedger Ledger;
    FKeyJournal Journal;
    FGuid WorldId{};
    uint32 Digest{};
    int32 Revision{};
    bool Started{};

public:
    template<class TIsland>
    bool Observe(const TIsland& Land, const FMeadowRow& Row)
    {
        check(IsInGameThread());
        const double Begin=FPlatformTime::Seconds();
        // The owning meadow observer validates recipe, parameters and digest before every row.
        if (!Land.Ready || (Land.Recipe.Version!=5 && Land.Recipe.Version!=7) || !Land.WorldId.IsValid())
            return false;
        if (!Started)
        {
            WorldId=Land.WorldId;
            Digest=Land.Digest;
            Revision=Land.AuthoredRevision;
            Started=true;
        }
        if (WorldId!=Land.WorldId || Digest!=Land.Digest || Revision!=Land.AuthoredRevision) return false;
        const auto& Map=Land.AuditMeadowKeys();
        if (Map.Num()>Meadow::MaxResident) return false;
        std::array<FTileSample,Meadow::MaxResident> Scratch;
        std::array<UActorComponent*,Meadow::MaxResident> Members;
        unsigned Used=0, Populated=0;
        for (const auto& Item:Map)
        {
            int32 Population=0;
            if (!Item.Value.IsExplicitlyNull())
            {
                auto* Part=Item.Value.Get();
                if (!IsValid(Part) || !Land.GetComponents().Contains(Part) ||
                    !Part->IsRegistered() || Part->GetOwner()!=&Land ||
                    Part->GetStaticMesh()!=Land.Grass.Get()) return false;
                Members[Populated++]=Part;
                Population=Part->GetInstanceCount();
                if (Population<=0) return false;
            }
            Scratch[Used++]={Item.Key.X,Item.Key.Y,uint32(Population)};
        }
        // A distinct subset of the reference batches with the same count is
        // the same set. Do not retain the pointers beyond this callback.
        const auto End=Members.begin()+Populated;
        std::sort(Members.begin(),End,std::less<UActorComponent*>{});
        if (std::adjacent_find(Members.begin(),End)!=End) return false;
        const auto Counts=Ledger.Observe(std::span(Scratch).first(Used),Begin,
                                          Row.Potential+Row.Outside+Row.Unknown,Row.Instances);
        return Counts && Journal.Push(Row.Frame,*Counts,(FPlatformTime::Seconds()-Begin)*1.e6);
    }

    bool Emit(const TCHAR* Label, uint64 Start, uint32 Raw, const FMeadowSummary& Reference) const
    {
        check(IsInGameThread());
        const auto Report=Journal.Collect(Start,Raw,Reference);
        if (!Report) return false;
        const auto& S=Report->Sum;
        UE_LOG(LogTemp,Display,TEXT("GENESIS_TILE_KEYS role=%s n=%u start=%u end=%u peak=%u keys=%u bare=%u added=%u removed=%u burst=%u plants=%u returned=%u same=%u same_bare=%u matched_plants=%u resized=%u expired=%u evicted=%u total_us=%.6f max_us=%.6f"),
               Label,Reference.Samples,Report->StartKeys,Report->EndKeys,Report->PeakKeys,S.Keys,S.Bare,
               S.Added,S.Removed,Report->MaxRemoved,S.NewPlants,S.Returned,S.SamePopulation,S.SameBare,S.ReturnedPlants,
               S.Resized,S.Expired,S.Evicted,Report->TotalUs,Report->PeakUs);
        return true;
    }
};
}
#endif
