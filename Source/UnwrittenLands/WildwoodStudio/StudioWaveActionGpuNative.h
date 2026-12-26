#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StudioWaveActionRender.h"
#include "StudioMappedWaveNative.h"
#include "StudioWaveActionMaterialScope.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RenderCommandFence.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/Crc.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#if __has_include("StudioWaveActionGpuPrivate.h")
#include "StudioWaveActionGpuPrivate.h"
#define STUDIO_WAVE_ACTION_GPU_PIN 1
#else
#define STUDIO_WAVE_ACTION_GPU_PIN 0
#endif
#if __has_include("StudioWaveActionSeamPrivate.h")
#include "StudioWaveActionSeamPrivate.h"
#define STUDIO_WAVE_ACTION_SEAM_PIN 1
#else
#define STUDIO_WAVE_ACTION_SEAM_PIN 0
#endif
namespace WildwoodStudio::WaveActionGpuNative {
inline bool Requested(){return MappedWaveNative::Requested()||FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionGpuTrial"));}
inline bool VerifyMaterial(){
#if STUDIO_WAVE_ACTION_GPU_PIN
    if(!WaveActionGpuPrivate::Approved)return false;
    TArray<uint8> bytes;
    if(!FFileHelper::LoadFileToArray(bytes,*(FPaths::ProjectContentDir()/TEXT("UnwrittenLands/Environment/M_WildwoodStudioInlandWaterWaveAction.uasset"))))return false;
    uint8 digest[20];FSHA1::HashBuffer(bytes.GetData(),bytes.Num(),digest);
    if(!BytesToHex(digest,20).Equals(UTF8_TO_TCHAR(WaveActionGpuPrivate::MaterialSHA1),ESearchCase::IgnoreCase))return false;
    if(!WaveActionMaterialScope::SeamRequested())return true;
#if STUDIO_WAVE_ACTION_SEAM_PIN
    if(!MappedWaveNative::Requested()||!WaveActionSeamPrivate::Approved)return false;
    if(!FFileHelper::LoadFileToArray(bytes,*(FPaths::ProjectContentDir()/TEXT("UnwrittenLands/Environment/M_WildwoodStudioInlandWaterWaveActionSeam.uasset"))))return false;
    FSHA1::HashBuffer(bytes.GetData(),bytes.Num(),digest);
    return BytesToHex(digest,20).Equals(UTF8_TO_TCHAR(WaveActionSeamPrivate::MaterialSHA1),ESearchCase::IgnoreCase);
#else
    return false; // no independently authored/fresh/reviewed seam derivative
#endif
#else
    return false; // no actual privately authored/fresh/reviewed derivative
#endif
}
class FAtlasOwner {
    static constexpr int32 Side=11,Width=Side*WaveActionRender::TexelsPerCell;
    static constexpr int32 Floats=Width*Side*4;
    struct FUpload {FUpdateTextureRegion2D Region{0,0,0,0,Width,Side};std::array<float,Floats> Data{};};
    struct FSlot {TStrongObjectPtr<UTexture2D> Texture;double Seconds=0.;uint64 Geometry=0;uint32 CRC=0;};
    FSlot Slots[3];FRenderCommandFence Fence;
    int32 Before=INDEX_NONE,After=INDEX_NONE,Pending=INDEX_NONE,BoundBefore=INDEX_NONE,BoundAfter=INDEX_NONE;
    uint64 Geometry=0;double OriginX=0.,OriginY=0.,Spacing=0.,Epoch=0.;uint32 Uploads=0;
    bool Active=false,Held=false,Bound=false;
    static bool Ready(UTexture2D* T){return T&&T->GetResource()&&!T->HasPendingInitOrStreaming()&&!T->IsDefaultTexture()&&T->GetSizeX()==Width&&T->GetSizeY()==Side;}
    static UTexture2D* Create(){
        const std::array<float,Floats> zero{};
        auto* tex=UTexture2D::CreateTransient(Width,Side,PF_A32B32G32R32F,NAME_None,TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(zero.data()),sizeof(zero)));
        if(tex){tex->SRGB=false;tex->NeverStream=true;tex->Filter=TF_Nearest;tex->AddressX=TA_Clamp;tex->AddressY=TA_Clamp;tex->UpdateResource();}return tex;
    }
    void Publish(){
        if(Pending==INDEX_NONE||!Fence.IsFenceComplete())return;
        Before=After;After=Pending;Pending=INDEX_NONE;
    }
    void Disable(UMaterialInstanceDynamic& MID){
        if(Bound){MID.SetScalarParameterValue(TEXT("StudioWaveActionValid"),0.f);Bound=false;}
    }
public:
    ~FAtlasOwner(){if(Pending!=INDEX_NONE)Fence.Wait();}
    bool Begin(UMaterialInstanceDynamic& MID){
        if(!Requested())return true;
        if(!VerifyMaterial()||!MID.GetMaterial()||MID.GetMaterial()->GetPathName()!=WaveActionMaterialScope::MaterialPath())return false;
        UTexture* tex=nullptr;FLinearColor grid,phase;float valid=1.f;
        if(!MID.GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionValid"))),valid)||valid!=0.f||
           !MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionBefore"))),tex)||!tex||
           !MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionAfter"))),tex)||!tex||
           !MID.GetVectorParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionGrid"))),grid)||
           !MID.GetVectorParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionPhase"))),phase))return false;
        for(auto& slot:Slots){slot.Texture.Reset(Create());if(!slot.Texture.IsValid())return false;}
        Active=true;MID.SetScalarParameterValue(TEXT("StudioWaveActionValid"),0.f);return true;
    }
    void Stop(UMaterialInstanceDynamic& MID){Disable(MID);Held=true;}
    void Hold(double seconds,const TCHAR* reason){
        if(Active&&!Held)UE_LOG(LogTemp,Warning,TEXT("STUDIO_WAVE_ACTION_GPU_HOLD seconds=%.6f reason=%s actual_gpu_pixels=0 release=0"),seconds,reason);
        Held=true;
    }
    bool Push(const WaveAction::Domain& domain,const WaveActionRender::Atlas& atlas){
        if(!Active)return true;if(Held)return false;Publish();
        if(atlas.Width!=Width||atlas.Height!=Side||atlas.RGBA.size()!=std::size_t(Floats)||domain.Side!=Side||domain.Dx!=2.||atlas.Geometry!=domain.GeometryIdentity())return false;
        if(!Geometry){Geometry=atlas.Geometry;OriginX=domain.OriginX;OriginY=domain.OriginY;Spacing=domain.Dx;Epoch=atlas.Seconds;}
        if(Geometry!=atlas.Geometry||OriginX!=domain.OriginX||OriginY!=domain.OriginY||Spacing!=domain.Dx||!WaveAction::In(atlas.Seconds-Epoch,0.,3600.)||
           (After!=INDEX_NONE&&!WaveAction::In(atlas.Seconds-Slots[After].Seconds,1.e-5,1.)))return false;
        if(Pending!=INDEX_NONE)return false; // never overwrite queued render bytes or silently skip accepted state
        int32 free=INDEX_NONE;for(int32 i=0;i<3;++i)if(i!=Before&&i!=After){free=i;break;}
        if(free==INDEX_NONE||!Ready(Slots[free].Texture.Get()))return false;
        auto upload=MakeShared<FUpload,ESPMode::ThreadSafe>();std::copy(atlas.RGBA.begin(),atlas.RGBA.end(),upload->Data.begin());
        auto& slot=Slots[free];slot.Geometry=Geometry;slot.Seconds=atlas.Seconds;slot.CRC=FCrc::MemCrc32(upload->Data.data(),int32(sizeof(upload->Data)));
        slot.Texture->UpdateTextureRegions(0,1,&upload->Region,Width*4*sizeof(float),4*sizeof(float),reinterpret_cast<uint8*>(upload->Data.data()),[upload](uint8*,const FUpdateTextureRegion2D*){(void)upload;});
        Fence.BeginFence();Pending=free;++Uploads;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_GPU_UPLOAD serial=%u seconds=%.6f geometry=%llu crc=%08x width=%d height=%d rgba32f=1 render_fenced=1 actual_gpu_pixels=0"),Uploads,atlas.Seconds,Geometry,slot.CRC,Width,Side);
        return true;
    }
    void Tick(UMaterialInstanceDynamic& MID,double now){
        if(!Active)return;Publish();
        if(Held||Before==INDEX_NONE||After==INDEX_NONE||!Ready(Slots[Before].Texture.Get())||!Ready(Slots[After].Texture.Get())){Disable(MID);return;}
        const auto& a=Slots[Before];const auto& b=Slots[After];
        if(a.Geometry!=Geometry||b.Geometry!=Geometry||!WaveAction::In(b.Seconds-a.Seconds,1.e-5,1.)||!WaveAction::In(now-b.Seconds,0.,1.)){Disable(MID);return;}
        // Existing owner detail's 0.25s latency; endpoints may be held but
        // never predicted or extrapolated. Phase clock never resets on upload.
        const double display=std::clamp(now-.25,a.Seconds,b.Seconds),blend=(display-a.Seconds)/(b.Seconds-a.Seconds);
        if(!WaveAction::In(display-Epoch,0.,3600.)){Hold(now,TEXT("phase_epoch"));Disable(MID);return;}
        if(BoundBefore!=Before||BoundAfter!=After||!Bound){
            MID.SetTextureParameterValue(TEXT("StudioWaveActionBefore"),a.Texture.Get());MID.SetTextureParameterValue(TEXT("StudioWaveActionAfter"),b.Texture.Get());
            MID.SetVectorParameterValue(TEXT("StudioWaveActionGrid"),FLinearColor(float(OriginX),float(OriginY),float(Spacing),float(Side)));
            UTexture* actualA=nullptr;UTexture* actualB=nullptr;
            if(!MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionBefore"))),actualA)||actualA!=a.Texture.Get()||
               !MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionAfter"))),actualB)||actualB!=b.Texture.Get()){
                Hold(now,TEXT("native_mid_binding_readback"));Disable(MID);return;
            }
            BoundBefore=Before;BoundAfter=After;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_GPU_BIND seconds=%.6f display_s=%.6f phase_s=%.6f before_s=%.6f after_s=%.6f blend=%.9f before_crc=%08x after_crc=%08x geometry=%llu actual_mid_binding=1 actual_gpu_pixels=0 prediction=0"),now,display,display-Epoch,a.Seconds,b.Seconds,blend,a.CRC,b.CRC,Geometry);
        }
        MID.SetVectorParameterValue(TEXT("StudioWaveActionPhase"),FLinearColor(float(blend),float(display-Epoch),0.f,0.f));
        MID.SetScalarParameterValue(TEXT("StudioWaveActionValid"),1.f);Bound=true;
    }
    bool Readback(const UMaterialInstanceDynamic& MID,double now,const FString& stage)const{
        if(!Requested())return true;
        if(!Active||Held||!Bound||Before==INDEX_NONE||After==INDEX_NONE)return false;
        const auto& a=Slots[Before];const auto& b=Slots[After];
        if(!WaveAction::In(now-b.Seconds,0.,1.)||!WaveAction::In(b.Seconds-a.Seconds,1.e-5,1.))return false;
        UTexture* actualA=nullptr;UTexture* actualB=nullptr;FLinearColor grid,phase;float valid=0.f;
        const double display=std::clamp(now-.25,a.Seconds,b.Seconds);
        const bool actual=MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionBefore"))),actualA)&&actualA==a.Texture.Get()&&
            MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionAfter"))),actualB)&&actualB==b.Texture.Get()&&
            MID.GetVectorParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionGrid"))),grid)&&grid.Equals(FLinearColor(float(OriginX),float(OriginY),float(Spacing),float(Side)),.001f)&&
            MID.GetVectorParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionPhase"))),phase)&&phase.Equals(FLinearColor(float((display-a.Seconds)/(b.Seconds-a.Seconds)),float(display-Epoch),0.f,0.f),.005f)&&
            MID.GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioWaveActionValid"))),valid)&&valid==1.f;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_GPU_READBACK stage=%s seconds=%.6f display_s=%.6f phase_s=%.6f before_crc=%08x after_crc=%08x actual_mid=%d actual_gpu_pixels=0 prediction=0 release=0"),*stage,now,display,display-Epoch,a.CRC,b.CRC,int32(actual));return actual;
    }

};
}
#endif
