#pragma once
#include "HanamiSpringDepositUndercoat.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RenderCommandFence.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/Crc.h"
#include <array>
namespace Verdant::Zephyr::HanamiGround::SpringCarpet::DepositUndercoat {
// One optional world owner, never a second deposit simulation. Queue only
// after actual native group acceptance, and clear the exact retired tile.
class FMaskOwner {
    static constexpr int32 Side=4096,HalfTiles=16;
    static constexpr int32 TileBytes=TilePixels*TilePixels;
    struct FUpload {
        FUpdateTextureRegion2D Region;
        std::array<uint8,TileBytes> Data{};
        explicit FUpload(FIntPoint K):Region((K.X+HalfTiles)*TilePixels,(K.Y+HalfTiles)*TilePixels,0,0,TilePixels,TilePixels){}
    };
    struct FDirty {FIntPoint Key;Mask Field;bool Clear=false;};
    TStrongObjectPtr<UTexture2D> Texture;TStrongObjectPtr<UTexture> DefaultMask;
    TWeakObjectPtr<UMaterialInstanceDynamic> MID;
    TArray<FDirty> Queue;TSet<FIntPoint> Resident;TOptional<FDirty> Pending;
    FRenderCommandFence Fence;
    bool Bound=false,Failed=false,VisualActive=false;
    static constexpr int32 QueueLimit=2*ResidentCap+2;
    static bool ValidKey(FIntPoint K){return K.X>=-HalfTiles&&K.X<HalfTiles&&K.Y>=-HalfTiles&&K.Y<HalfTiles;}
    static bool Ready(UTexture2D* T){return T&&T->GetResource()&&!T->HasPendingInitOrStreaming()&&!T->IsDefaultTexture()&&T->GetSizeX()==Side&&T->GetSizeY()==Side;}
    void Disable(){if(auto* M=MID.Get())M->SetScalarParameterValue(TEXT("StudioPetalDepositActive"),0.f);Bound=false;VisualActive=false;}
    bool Enqueue(FDirty&& D){
        if(!ValidKey(D.Key)||Failed)return false;
        for(auto& Old:Queue)if(Old.Key==D.Key){Old=MoveTemp(D);return true;}
        if(Queue.Num()>=QueueLimit){Failed=true;Disable();return false;}
        Queue.Add(MoveTemp(D));return true;
    }
public:
    ~FMaskOwner(){End();}
    bool Begin(UMaterialInstanceDynamic& Material){
        if(Texture.IsValid()||MID.IsValid())return false;
        float Active=-1.f;UTexture* Found=nullptr;
        if(!Material.GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioPetalDepositActive"))),Active)||Active!=0.f||
          !Material.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioPetalDepositMask"))),Found)||!Found)return false;
        DefaultMask.Reset(Found);
        for(const TCHAR* Param:{TEXT("StudioPetalDepositColorAlpha"),TEXT("StudioPetalDepositNormal"),TEXT("StudioPetalDepositRoughness")})
            if(!Material.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(Param)),Found)||!Found)return false;
        TArray64<uint8> Zero;Zero.SetNumZeroed(int64(Side)*Side);
        Texture.Reset(UTexture2D::CreateTransient(Side,Side,PF_G8,NAME_None,TConstArrayView64<uint8>(Zero.GetData(),Zero.Num())));
        if(!Texture.IsValid())return false;
        Texture->SRGB=false;Texture->NeverStream=true;Texture->Filter=TF_Bilinear;Texture->AddressX=TA_Clamp;Texture->AddressY=TA_Clamp;Texture->UpdateResource();
        MID=&Material;Material.SetScalarParameterValue(TEXT("StudioPetalDepositActive"),0.f);
        return true;
    }
    bool Submit(Mask&& Actual,unsigned NativeCount){
        const FIntPoint K(Actual.TileX,Actual.TileY);
        if(!Texture.IsValid()||Actual.Pixels.size()!=TileBytes||NativeCount!=Actual.AcceptedGroups||NativeCount>GroupCap)return false;
        if(!Resident.Contains(K)&&Resident.Num()>=int32(ResidentCap))return false;
        Resident.Add(K);return Enqueue(FDirty{K,MoveTemp(Actual),false});
    }
    bool Retire(FIntPoint K){
        if(!Texture.IsValid()||!Resident.Contains(K))return true;
        Resident.Remove(K);if(auto* Material=MID.Get())Material->SetScalarParameterValue(TEXT("StudioPetalDepositActive"),0.f);VisualActive=false;return Enqueue(FDirty{K,{},true});
    }
    bool IdleAt(FIntPoint K)const {if(Failed||!Bound||!VisualActive||!Resident.Contains(K))return false;
        if(Pending.IsSet()&&Pending->Key==K)return false;
        for(const auto& D:Queue)if(D.Key==K)return false;return true;}
    bool Tick(){
        if(Failed)return false;
        auto* Material=MID.Get();if(!Material||!Texture.IsValid())return false;
        if(!Ready(Texture.Get()))return true;
        if(!Bound){Material->SetTextureParameterValue(TEXT("StudioPetalDepositMask"),Texture.Get());UTexture* Actual=nullptr;
            if(!Material->GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioPetalDepositMask"))),Actual)||Actual!=Texture.Get()){Failed=true;Disable();return false;}
            Bound=true;}
        bool Clearing=Pending.IsSet()&&Pending->Clear;for(const auto& Dirty:Queue)Clearing|=Dirty.Clear;
        if(!Clearing&&!VisualActive){Material->SetScalarParameterValue(TEXT("StudioPetalDepositActive"),1.f);VisualActive=true;}
        if(Pending.IsSet()){
            if(!Fence.IsFenceComplete())return true;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_MASK_APPLIED tile=%d,%d retired=%d actual_groups=%u positive=%u strong=%u area_m2=%.6f crown_sources=%u crown_eligible=%u crown_positive=%u crown_strong=%u crown_weighted_m2=%.6f gpu_region_complete=1 stock=0 release=0"),
                 Pending->Key.X,Pending->Key.Y,int32(Pending->Clear),Pending->Field.AcceptedGroups,Pending->Field.Positive,Pending->Field.Strong,Pending->Field.WeightedAreaM2,Pending->Field.CrownSources,Pending->Field.CrownEligible,Pending->Field.CrownPositive,Pending->Field.CrownStrong,Pending->Field.CrownWeightedAreaM2);
            if(Pending->Field.PhysicalMantle)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PHYSICAL_PETAL_MANTLE_MASK tile=%d,%d actual_groups=%u strong=%u crown_strong=%u sparse_trace_max=.08 accepted_kernel_m=.20 actual_gpu_region=1 no_stock_claim=1 release=0"),
                Pending->Key.X,Pending->Key.Y,Pending->Field.AcceptedGroups,Pending->Field.Strong,Pending->Field.CrownStrong);
            Pending.Reset();
            return true; // at most one independent queue operation per owner slice
        }
        if(Queue.IsEmpty())return true;
        Pending=MoveTemp(Queue[0]);Queue.RemoveAt(0,EAllowShrinking::No);
        auto Upload=MakeShared<FUpload,ESPMode::ThreadSafe>(Pending->Key);
        if(!Pending->Clear)std::copy(Pending->Field.Pixels.begin(),Pending->Field.Pixels.end(),Upload->Data.begin());
        const uint32 CRC=FCrc::MemCrc32(Upload->Data.data(),TileBytes);
        Texture->UpdateTextureRegions(0,1,&Upload->Region,TilePixels,1,Upload->Data.data(),[Upload](uint8*,const FUpdateTextureRegion2D*){(void)Upload;});
        Fence.BeginFence();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_MASK_UPLOAD tile=%d,%d crc=%08x bytes=%d retired=%d queue=%d game_thread_wait=0"),
            Pending->Key.X,Pending->Key.Y,CRC,TileBytes,int32(Pending->Clear),Queue.Num());
        return true;
    }
    void End(){
        Disable();if(Pending.IsSet())Fence.Wait(); // teardown only
        Pending.Reset();Queue.Reset();Resident.Reset();if(auto* Material=MID.Get();Material&&DefaultMask.IsValid())Material->SetTextureParameterValue(TEXT("StudioPetalDepositMask"),DefaultMask.Get());MID.Reset();Texture.Reset();DefaultMask.Reset();
    }
};
}
