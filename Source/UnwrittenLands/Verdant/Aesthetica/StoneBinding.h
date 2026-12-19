#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"
#include "StoneContact.h"

namespace Verdant::Aesthetica::Contact
{
enum class EStage : uint8 { Fallback, Build, Upload, Pending, Bound };

// One per island. Pass only the fitted boulder MID and the final static
// terrain component. No detached borrows. Reset before regenerating the
// section or clearing the associated WetStone, even on a same-ID revisit.
class FBinding
{
    TWeakObjectPtr<UMaterialInstanceDynamic> Stone;
    TWeakObjectPtr<UProceduralMeshComponent> Terrain;
    TStrongObjectPtr<UTexture2D> Live;
    TUniquePtr<Grid> Build;
    FGuid Id;
    FTransform Origin;
    uint32 Producer=0,Digest=0;
    EStage Stage=EStage::Fallback;
    int Checks=0;

    EStage Stop()
    {
        Reset();
        return Stage;
    }

public:
    void Reset()
    {
        check(IsInGameThread());
        if (auto* Mid=Stone.Get())
        {
            Mid->SetScalarParameterValue(TEXT("SeatValid"),0.f);
            if (auto* Default=Mid->K2_GetTextureParameterValue(TEXT("VaORHMap")))
                Mid->SetTextureParameterValue(TEXT("SeatGrid"),Default);
        }
        Stone.Reset();
        Terrain.Reset();
        Live.Reset();
        Build.Reset();
        Stage=EStage::Fallback;
        Checks=0;
    }

    template<class Island>
    EStage Start(const Island& Land,UMaterialInstanceDynamic* Mid,UProceduralMeshComponent* Ground)
    {
        Reset();
        const auto* World=Land.ReadyValley();
        if (!World || !Land.IsWildwood() || World->Field.Seed!=204 ||
            !((World->Producer==0x54530107u && World->Digest==0x845b1ddbu) ||
              (World->Producer==0x54530109u && World->Digest==0xe5254341u)) ||
            !IsValid(Ground) || Ground->GetOwner()!=&Land || !IsValid(Mid) || !IsValid(Mid->Parent.Get()) ||
            Mid->Parent->GetPathName()!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/StoneSeat/MI_StoneSeat.MI_StoneSeat"))
            return Stage;
        Origin=Land.GetActorTransform();
        const auto* Mesh=Ground->GetProcMeshSection(0);
        auto* Typed=Mid->K2_GetTextureParameterValue(TEXT("VaORHMap"));
        if (!Mesh || !Origin.IsValid() || !Origin.GetRotation().Equals(FQuat::Identity) ||
            !Origin.GetScale3D().Equals(FVector::OneVector) || !Ground->GetComponentTransform().Equals(Origin) ||
            !IsValid(Typed) || Typed!=Mid->K2_GetTextureParameterValue(TEXT("SeatGrid")) ||
            Mid->K2_GetScalarParameterValue(TEXT("SeatValid"))!=0.f ||
            Mid->K2_GetScalarParameterValue(TEXT("SeatMix"))<=0.f) return Stage;
        Build=MakeUnique<Grid>();
        if (!Build->Begin(Mesh->ProcVertexBuffer.Num(),Mesh->ProcIndexBuffer.Num())) return Stop();
        Stone=Mid;
        Terrain=Ground;
        Id=Land.WorldId;
        Producer=World->Producer;
        Digest=World->Digest;
        return Stage=EStage::Build;
    }

    template<class Island>
    EStage Advance(const Island& Land,UMaterialInstanceDynamic* Mid,UProceduralMeshComponent* Ground)
    {
        check(IsInGameThread());
        if (Stage==EStage::Fallback) return Stage;
        const auto* World=Land.ReadyValley();
        if (!World || World->Producer!=Producer || World->Digest!=Digest || Land.WorldId!=Id ||
            !Mid || Stone.Get()!=Mid || !Ground || Terrain.Get()!=Ground ||
            !Ground->GetComponentTransform().Equals(Origin)) return Stop();
        if (Stage==EStage::Build)
        {
            const auto* Mesh=Ground->GetProcMeshSection(0);
            if (!Mesh) return Stop();
            const double StartTime=FPlatformTime::Seconds();
            for (int I=0;I<3;++I)
            {
                const auto Status=Build->Next(*World,Mesh->ProcVertexBuffer,Mesh->ProcIndexBuffer,
                    Mesh->ProcVertexBuffer.Num(),Mesh->ProcIndexBuffer.Num());
                if (Status==Grid::Result::Invalid) return Stop();
                if (Status==Grid::Result::Complete) return Stage=EStage::Upload;
                if (FPlatformTime::Seconds()-StartTime>=.00014) break;
            }
            return Stage;
        }
        if (Stage==EStage::Upload)
        {
            const auto& Data=Build->Pixels();
            if (Data.size()!=Width*Width) return Stop();
            const TConstArrayView64<uint8> Bytes(reinterpret_cast<const uint8*>(Data.data()),int64(Data.size()*sizeof(Pixel)));
            Live.Reset(UTexture2D::CreateTransient(Width,Width,PF_R8G8B8A8,NAME_None,Bytes));
            auto* Texture=Live.Get();
            if (!IsValid(Texture)) return Stop();
            Texture->SRGB=false;
            Texture->NeverStream=true;
            Texture->Filter=TF_Nearest;
            Texture->AddressX=TA_Clamp;
            Texture->AddressY=TA_Clamp;
            Texture->UpdateResource();
            Mid->SetTextureParameterValue(TEXT("SeatGrid"),Texture);
            Build.Reset();
            return Stage=EStage::Pending;
        }
        auto* Texture=Live.Get();
        if (!Texture || Mid->K2_GetTextureParameterValue(TEXT("SeatGrid"))!=Texture) return Stop();
        if (Stage==EStage::Pending)
        {
            bool Waiting=Texture->HasPendingInitOrStreaming();
#if WITH_EDITOR
            Waiting|=Texture->IsDefaultTexture();
#endif
            if (Waiting) return ++Checks<120 ? Stage : Stop();
            if (!Texture->GetResource() || Texture->GetSizeX()!=Width || Texture->GetSizeY()!=Width)
                return Stop();
            const auto P=Origin.GetTranslation();
            Mid->SetVectorParameterValue(TEXT("SeatOrigin"),FLinearColor(float(P.X),float(P.Y),float(P.Z),0.f));
            Mid->SetScalarParameterValue(TEXT("SeatValid"),1.f);
            if (Mid->K2_GetScalarParameterValue(TEXT("SeatValid"))!=1.f) return Stop();
            Stage=EStage::Bound;
        }
        return Stage;
    }
};
}
