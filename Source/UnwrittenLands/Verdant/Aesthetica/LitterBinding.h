#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/StrongObjectPtr.h"
#include "../Biosphere/Woodland.h"
#include "LitterField.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../WoodlandDisplay.h"
#include "../Ecoregions/LitterView.h"
#endif
#include "WildwoodStudies.h"

namespace Verdant::Aesthetica::Litter
{
static_assert(Biosphere::Woodland::TextureSide==Grid::Size);
enum class EStage : uint8 { Fallback, Rows, Upload, Pending, Bound };

// Per island. Start on the existing wet ground MID once the Wildwood
// population is frozen. Retire before clearing or replacing that population.
// Borrow ReadyCanopy and ReadyValley only within each call on the game thread.
class FBinding
{
    TWeakObjectPtr<UMaterialInstanceDynamic> Surface;
    TStrongObjectPtr<UTexture2D> Live;
    FGuid Id;
    uint64 Snapshot=0;
    uint32 Digest=0,Producer=0;
    TUniquePtr<Grid> Rows;
    EStage Stage=EStage::Fallback;
    int Checks=0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    bool Regional=false,Grouped=false;
    uint32 FieldCRC=0;
#endif

    EStage Stop()
    {
        Reset();
        return EStage::Fallback;
    }

public:
    void Reset()
    {
        check(IsInGameThread());
        if (auto* Mid=Surface.Get())
        {
            Mid->SetScalarParameterValue(TEXT("CanopyValid"),0.f);
            // Drop the transient reference without leaving a null texture.
            if (auto* Default=Mid->K2_GetTextureParameterValue(TEXT("VlField")))
                Mid->SetTextureParameterValue(TEXT("VlCanopy"),Default);
        }
        Surface.Reset();
        Live.Reset();
        Rows.Reset();
        Stage=EStage::Fallback;
        Checks=0;
    }

    template<class Island>
    EStage Start(const Island& Land,UMaterialInstanceDynamic* Mid)
    {
        Reset();
        const auto* World=Land.ReadyValley();
        const auto* Trees=Land.ReadyCanopy();
        if (!World || !Trees || !Trees->Snapshot() || !Land.WorldId.IsValid() ||
            !IsValid(Mid) || !IsValid(Mid->Parent.Get()))
            return Stage;
        // Selection remains with the owner of the ground component. The
        // distance layer reuses the same canopy with no extra state.
        const FString Parent=Mid->Parent->GetPathName();
        if (!Verdant::Aesthetica::Study::LitterParent(Parent,Land.LanternComparison)) return Stage;
        if (Land.LanternComparison || Parent==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Drift/MI_Drift.MI_Drift") ||
            Verdant::Aesthetica::Study::Extra(Parent))
        {
            auto* Field=Mid->K2_GetTextureParameterValue(TEXT("VrField"));
            const float Mix=Mid->K2_GetScalarParameterValue(TEXT("DriftMix"));
            const float Relief=Mid->K2_GetScalarParameterValue(TEXT("DriftRelief"));
            const float Bank=Mid->K2_GetScalarParameterValue(TEXT("BankBlend"));
            if (!IsValid(Field) || Field->GetPathName()!=Verdant::Aesthetica::Study::LitterFieldPath(Parent,Land.LanternComparison) ||
                Mix!=1.f || Relief!=1.f || Bank!=1.f) return Stage;
        }
        else if (Parent!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Litter/MI_Litter.MI_Litter"))
            return Stage;
        const FTransform Pose=Land.GetActorTransform();
        if (!Pose.IsValid() || !Pose.GetRotation().Equals(FQuat::Identity) ||
            !Pose.GetScale3D().Equals(FVector::OneVector)) return Stage;
        auto* Pigment=Mid->K2_GetTextureParameterValue(TEXT("VlPigment"));
        auto* Detail=Mid->K2_GetTextureParameterValue(TEXT("VlField"));
        if (!IsValid(Pigment) || !IsValid(Detail) || Pigment==Detail ||
            Mid->K2_GetTextureParameterValue(TEXT("VlCanopy"))!=Detail ||
            Mid->K2_GetScalarParameterValue(TEXT("CanopyValid"))!=0.f ||
            Mid->K2_GetScalarParameterValue(TEXT("LitterMix"))<=0.f) return Stage;
        Id=Land.WorldId;
        Digest=World->Digest;
        Producer=World->Producer;
        Snapshot=Trees->Snapshot();
        Surface=Mid;
        Rows=MakeUnique<Grid>();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Regional=Land.Recipe.ForestVersion==2 && Land.GetNetMode()==NM_Standalone &&
            Wildwood::ReviewLayer(TEXT("V15Deposits")) && Wildwood::ReviewLayer(TEXT("WoodlandSample"));
        Grouped=Regional && Wildwood::ReviewLayer(TEXT("V15Stand"));
        FieldCRC=0;
#endif
        return Stage=EStage::Rows;
    }

    // Call once per game frame while building. No render-thread flush, no
    // background owner borrows. Check the current snapshot on invalidation.
    template<class Island>
    EStage Advance(const Island& Land,UMaterialInstanceDynamic* Mid)
    {
        check(IsInGameThread());
        if (Stage==EStage::Fallback) return Stage;
        const auto* World=Land.ReadyValley();
        const auto* Trees=Land.ReadyCanopy();
        if (!World || !Trees || Land.WorldId!=Id || World->Producer!=Producer ||
            World->Digest!=Digest || Trees->Snapshot()!=Snapshot || !Mid || Surface.Get()!=Mid)
            return Stop();
        if (Stage==EStage::Rows)
        {
            const double StartTime=FPlatformTime::Seconds();
            const bool Dense=Land.Recipe.ForestVersion!=0;
            for (int I=0;I<(Dense ? 7 : 3);++I)
            {
                const auto Result=
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    Regional ? Rows->Next(*World,Ecoregions::Regional::LitterView{*Trees,Land.RegionalProfiles(),Grouped},Snapshot) :
#endif
                    Rows->Next(*World,*Trees,Snapshot);
                if (Result==Grid::Result::Invalid) return Stop();
                if (Result==Grid::Result::Complete) return Stage=EStage::Upload;
                if (FPlatformTime::Seconds()-StartTime>=(Dense ? .00056 : .00019)) break;
            }
            return Stage;
        }
        if (Stage==EStage::Upload)
        {
            const auto Data=Rows->Pixels(*World,*Trees,Snapshot);
            if (Data.empty()) return Stop();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Wildwood::ReviewLayer(TEXT("WoodlandSample")))
                FieldCRC=FCrc::MemCrc32(Data.data(),int32(Data.size_bytes()));
#endif
            // CreateTransient with initial pixels would enqueue a first resource
            // before setting linear sampling, forcing a second initialization.
            Live.Reset(UTexture2D::CreateTransient(Grid::Size,Grid::Size,PF_R8G8B8A8));
            auto* Texture=Live.Get();
            if (!IsValid(Texture)) return Stop();
            auto* Storage=Texture->GetPlatformData();
            if (!Storage || Storage->Mips.Num()!=1) return Stop();
            auto& Mip=Storage->Mips[0].BulkData;
            if (Mip.GetBulkDataSize()!=int64(Data.size_bytes())) return Stop();
            void* Out=Mip.Lock(LOCK_READ_WRITE);
            if (Out) FMemory::Memcpy(Out,Data.data(),Data.size_bytes());
            Mip.Unlock();
            if (!Out) return Stop();
            Texture->SRGB=false;
            Texture->NeverStream=true;
            Texture->Filter=TF_Bilinear;
            Texture->AddressX=TA_Clamp;
            Texture->AddressY=TA_Clamp;
            Texture->UpdateResource();
            Mid->SetTextureParameterValue(TEXT("VlCanopy"),Texture);
            Rows.Reset();
            return Stage=EStage::Pending;
        }
        auto* Texture=Live.Get();
        if (!Texture || Mid->K2_GetTextureParameterValue(TEXT("VlCanopy"))!=Texture) return Stop();
        if (Stage==EStage::Pending)
        {
            bool Waiting=Texture->HasPendingInitOrStreaming();
#if WITH_EDITOR
            Waiting|=Texture->IsDefaultTexture();
#endif
            if (Waiting)
                return ++Checks<120 ? Stage : Stop();
            if (!Texture->GetResource() || Texture->GetSizeX()!=Grid::Size || Texture->GetSizeY()!=Grid::Size)
                return Stop();
            const auto P=Land.GetActorLocation();
            Mid->SetVectorParameterValue(TEXT("VlOrigin"),FLinearColor(float(P.X),float(P.Y),0.f,0.f));
            Mid->SetScalarParameterValue(TEXT("CanopyValid"),1.f);
            if (Mid->K2_GetScalarParameterValue(TEXT("CanopyValid"))!=1.f) return Stop();
            Stage=EStage::Bound;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Wildwood::ReviewLayer(TEXT("WoodlandSample")))
                UE_LOG(LogTemp,Display,TEXT("V15_DEPOSITS bound=1 trial=%d grouped=%d digest=%08x parents=%016llx crc=%08x"),
                    int(Regional),int(Grouped),Digest,(unsigned long long)Snapshot,FieldCRC);
#endif
        }
        return Stage;
    }
};
}
