#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "TemporalVelocityState.h"
#include "Readback.h"
#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
namespace Radiance::TemporalVelocity
{
inline constexpr int PatchSize=128;
struct FCameraSample
{
    uint64 Frame=0;uint32 Key=0;FIntRect Rect;FMatrix NoAA=FMatrix::Identity,Jittered=FMatrix::Identity;
    FVector2D Jitter=FVector2D::ZeroVector;FVector Eye=FVector::ZeroVector;
};
inline FString MatrixText(const FMatrix& M)
{
    FString Out;for(int32 Y=0;Y<4;++Y)for(int32 X=0;X<4;++X)Out.Appendf(TEXT("%s%.17g"),X||Y?TEXT(","):TEXT(""),M.M[Y][X]);return Out;
}
struct FCapture
{
    FRHIGPUTextureReadback Motion{TEXT("StudioVelocityRaw")},Depth{TEXT("StudioVelocityDepth")},Color{TEXT("StudioVelocitySceneColor")};
    FPhase Phase;FCameraSample Current,Previous;
    FIntPoint Start;int32 Channels=0,Crop=0;
    bool Ready(){return Motion.IsReady()&&Depth.IsReady()&&Color.IsReady();}
    static bool Read(FRHIGPUTextureReadback& R,int32 BytesPerPixel,TArray<uint8>& Out)
    {
        int32 Pitch=0,Height=0;const uint8* Data=static_cast<const uint8*>(R.Lock(Pitch,&Height));
        const bool Valid=Data&&Pitch>=PatchSize&&Height>=PatchSize;
        if(Valid){Out.SetNumUninitialized(PatchSize*PatchSize*BytesPerPixel);
            for(int32 Y=0;Y<PatchSize;++Y)FMemory::Memcpy(Out.GetData()+Y*PatchSize*BytesPerPixel,Data+Y*Pitch*BytesPerPixel,PatchSize*BytesPerPixel);}
        if(Data)R.Unlock();return Valid;
    }
    void Commit()
    {
        TArray<uint8> V,Z,C;
        if(!Read(Motion,Channels*2,V)||!Read(Depth,4,Z)||!Read(Color,8,C)){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_TEMPORAL_VELOCITY_DROP frame=%llu reason=map"),Current.Frame);return;}
        const FPhase SavedPhase=Phase;const FCameraSample Now=Current,Prior=Previous;
        const FIntPoint Origin=Start;const int32 Ch=Channels,Role=Crop;
        // Render thread returns only actual immutable bytes, no UObject or borrowed GPU pointer.
        AsyncTask(ENamedThreads::GameThread,[SavedPhase,Now,Prior,Origin,Ch,Role,V=MoveTemp(V),Z=MoveTemp(Z),C=MoveTemp(C)](){
            const FString Dir=SavedPhase.Directory/TEXT("Saved/TemporalVelocity");
            if(!IFileManager::Get().MakeDirectory(*Dir,true)&&!IFileManager::Get().DirectoryExists(*Dir))return;
            const FString Base=Dir/FString::Printf(TEXT("phase%llu_%s_frame%llu_crop%d"),SavedPhase.Serial,*SavedPhase.Label,Now.Frame,Role);
            const FString VP=Base+TEXT(".velocity.u16"),DP=Base+TEXT(".device.f32"),CP=Base+TEXT(".scene.rgba16f"),MP=Base+TEXT(".meta.txt");
            if(IFileManager::Get().FileExists(*VP)||IFileManager::Get().FileExists(*DP)||IFileManager::Get().FileExists(*CP)||IFileManager::Get().FileExists(*MP))return;
            const FString Meta=FString::Printf(TEXT("phase=%s\nserial=%llu\nframe=%llu\nprevious_observed_frame=%llu\nkey=%u\nrect=%d,%d,%d,%d\ncrop=%d,%d,%d,%d\nchannels=%d\ncolor_format=PF_FloatRGBA\nowner_wind=%.9g,%.9g\nowner_gust=%.9g\nowner_tick_frame=%llu\nsubmitted_frame=%llu\nowner_tick_lag=1\nowner_tick_same_as_gpu_constant=0\ncollection_current_valid=%d\ncollection_current_frame=%llu\ncollection_current=%.9g,%.9g\ncollection_previous_valid=%d\ncollection_previous_frame=%llu\ncollection_previous=%.9g,%.9g\ncollection_gpu_constant_claim=0\ncurrent_eye_cm=%.9g,%.9g,%.9g\nprevious_eye_cm=%.9g,%.9g,%.9g\ncurrent_jitter=%.9g,%.9g\nprevious_jitter=%.9g,%.9g\ncurrent_noaa=%s\ncurrent_jittered=%s\nprevious_observed_noaa=%s\nprevious_observed_jittered=%s\nengine_previous_camera_claim=0\nraw_velocity_contains_camera_and_object=1\nzero_clear_not_zero_motion=1\nprepost_scene_color_not_final_output=1\n"),
                *SavedPhase.Label,SavedPhase.Serial,Now.Frame,Prior.Frame,Now.Key,Now.Rect.Min.X,Now.Rect.Min.Y,Now.Rect.Max.X,Now.Rect.Max.Y,Origin.X,Origin.Y,PatchSize,PatchSize,Ch,SavedPhase.WindX,SavedPhase.WindY,SavedPhase.Gust,SavedPhase.Frame,SavedPhase.SubmittedFrame,int32(SavedPhase.Collection.Current.Valid),SavedPhase.Collection.Current.Frame,SavedPhase.Collection.Current.X,SavedPhase.Collection.Current.Y,int32(SavedPhase.Collection.Previous.Valid),SavedPhase.Collection.Previous.Frame,SavedPhase.Collection.Previous.X,SavedPhase.Collection.Previous.Y,Now.Eye.X,Now.Eye.Y,Now.Eye.Z,Prior.Eye.X,Prior.Eye.Y,Prior.Eye.Z,Now.Jitter.X,Now.Jitter.Y,Prior.Jitter.X,Prior.Jitter.Y,
                *MatrixText(Now.NoAA),*MatrixText(Now.Jittered),*MatrixText(Prior.NoAA),*MatrixText(Prior.Jittered));
            if(FFileHelper::SaveArrayToFile(V,*VP)&&FFileHelper::SaveArrayToFile(Z,*DP)&&FFileHelper::SaveArrayToFile(C,*CP)&&FFileHelper::SaveStringToFile(Meta,*MP,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
                UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_VELOCITY_COMMIT phase=%s serial=%llu frame=%llu previous_observed=%llu crop=%d x=%d y=%d width=128 height=128 channels=%d velocity_bytes=%d depth_bytes=%d color_bytes=%d actual_owner_wind=%.6f,%.6f actual_owner_gust=%.6f owner_tick_frame=%llu submitted_frame=%llu owner_tick_lag=1 raw=1 diagnostic_only=1"),*SavedPhase.Label,SavedPhase.Serial,Now.Frame,Prior.Frame,Role,Origin.X,Origin.Y,Ch,V.Num(),Z.Num(),C.Num(),SavedPhase.WindX,SavedPhase.WindY,SavedPhase.Gust,SavedPhase.Frame,SavedPhase.SubmittedFrame);
        });
    }
};
struct FQueue
{
    TArray<TUniquePtr<FCapture>> Pending;
    TMap<uint32,FCameraSample> History;
    uint64 Serial=0;int32 Captures=0;
    void Observe(FRDGBuilder& Graph,const FSceneView& V,const FIntRect& Rect,const FPhase& Phase)
    {
        const uint64 Frame=V.Family->FrameCounter;
        for(int32 I=Pending.Num()-1;I>=0;--I)if(Pending[I]->Current.Frame<Frame&&Pending[I]->Ready()){Pending[I]->Commit();Pending.RemoveAtSwap(I);}
        if(!Requested())return;
        const uint32 Key=V.GetViewKey();
        // Bounded early-window rejection diagnostics, not an altered admission rule.
        const auto GateReason=[&](const TCHAR* Reason,uint64 PriorFrame=0){
            if(Phase.Serial&&Frame>=Phase.Start&&Frame-Phase.Start<=16)
                UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_VELOCITY_ADMISSION phase=%s serial=%llu family_frame=%llu owner_frame=%llu start=%llu previous_observed=%llu key=%u stereo=%d perspective=%d feature=%d cut=%d visual=%d pending=%d captures=%d reason=%s"),
                    *Phase.Label,Phase.Serial,Frame,Phase.Frame,Phase.Start,PriorFrame,Key,int32(V.StereoPass),int32(V.ViewMatrices.IsPerspectiveProjection()),int32(V.GetFeatureLevel()),int32(V.bCameraCut),int32(V.Family->EngineShowFlags.VisualizeBuffer),Pending.Num(),Captures,Reason);
        };
        if(!Key||V.GetFeatureLevel()<ERHIFeatureLevel::SM5||!V.ViewMatrices.IsPerspectiveProjection()||V.StereoPass!=EStereoscopicPass::eSSP_FULL){GateReason(TEXT("view_identity"));return;}
        if(History.Num()>=4&&!History.Contains(Key))History.Reset();
        const FCameraSample Current{Frame,Key,Rect,V.ViewMatrices.GetWorldToView()*V.ViewMatrices.GetViewToClipNoAA(),V.ViewMatrices.GetWorldToClip(),V.ViewMatrices.GetTemporalAAJitter(),V.ViewLocation};
        auto& Last=History.FindOrAdd(Key);const FCameraSample Previous=Last;Last=Current;
        if(!Phase.Serial)return;
        if(!Phase.ValidSubmission||Phase.SubmittedFrame!=Frame||!OwnerTickForFamily(Phase.Frame,Frame)){GateReason(TEXT("owner_family_submission_mismatch"),Previous.Frame);return;}
        if(V.bCameraCut||Previous.Frame+1!=Frame||Previous.Rect!=Rect||V.Family->EngineShowFlags.VisualizeBuffer){GateReason(TEXT("previous_view_or_cut"),Previous.Frame);return;}
        if(Serial!=Phase.Serial){Serial=Phase.Serial;Captures=0;}
        const uint64 Age=Frame-Phase.Start;
        // Six bounded reads, adjacent pairs at three actual primary-view heights.
        if(Age<3||Age>12||!(Age==3||Age==4||Age==7||Age==8||Age==11||Age==12)||Captures>=6||Pending.Num()>=4){GateReason(TEXT("age_or_queue_capacity"),Previous.Frame);return;}
        GateReason(TEXT("eligible"),Previous.Frame);
        const auto* Quality=IConsoleManager::Get().FindConsoleVariable(TEXT("r.MotionBlurQuality"));
        if(!Quality||Quality->GetInt()!=0||!FMath::IsNearlyZero(V.FinalPostProcessSettings.MotionBlurAmount)){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_TEMPORAL_VELOCITY_DROP frame=%llu reason=motion_blur_not_zero"),Frame);return;}
        const int32 Crop=Age<=4?0:Age<=8?1:2;
        if(Rect.Width()<PatchSize*2||Rect.Height()<PatchSize*2)return;
        const FIntPoint Start(Rect.Min.X+Rect.Width()/2-PatchSize/2,Rect.Min.Y+(Crop+1)*Rect.Height()/4-PatchSize/2);
        const FIntPoint End=Start+FIntPoint(PatchSize,PatchSize);
        const auto* Textures=UE::FXRenderingUtils::GetOrCreateSceneTextureUniformBuffer(Graph,MakeStridedView(sizeof(FSceneView),&V,1),V.GetFeatureLevel(),ESceneTextureSetupMode::SceneColor|ESceneTextureSetupMode::SceneDepth);
        FRDGTextureRef Depth=Textures?(*Textures)->SceneDepthTexture:nullptr,Color=Textures?(*Textures)->SceneColorTexture:nullptr;
        FRDGTextureRef Motion=UE::FXRenderingUtils::GetSceneVelocityTexture(V);
        const auto Fits=[&](FRDGTextureRef T){return T&&T->HasBeenProduced()&&T->Desc.NumSamples==1&&T->Desc.Dimension==ETextureDimension::Texture2D&&T->Desc.Extent.X>=End.X&&T->Desc.Extent.Y>=End.Y;};
        if(!Fits(Depth)||!Fits(Color)||!Fits(Motion)||Color->Desc.Format!=PF_FloatRGBA||(Motion->Desc.Format!=PF_G16R16&&Motion->Desc.Format!=PF_A16B16G16R16)){
            UE_LOG(LogTemp,Warning,TEXT("STUDIO_TEMPORAL_VELOCITY_DROP frame=%llu reason=actual_texture_or_format color=%d velocity=%d"),Frame,Color?int32(Color->Desc.Format):-1,Motion?int32(Motion->Desc.Format):-1);return;}
        auto& R=*Pending.Add_GetRef(MakeUnique<FCapture>());R.Phase=Phase;R.Current=Current;R.Previous=Previous;R.Start=Start;R.Crop=Crop;R.Channels=Motion->Desc.Format==PF_G16R16?2:4;
        const auto Desc=FRDGTextureDesc::Create2D(FIntPoint(PatchSize,PatchSize),PF_R32_FLOAT,FClearValueBinding::None,TexCreate_ShaderResource|TexCreate_RenderTargetable);
        auto* Tile=Graph.CreateTexture(Desc,TEXT("Radiance.VelocityDepth"));
        AddDrawTexturePass(Graph,V,Depth,Tile,Start,FIntPoint::ZeroValue,FIntPoint(PatchSize,PatchSize));
        AddEnqueueCopyPass(Graph,&R.Depth,Tile);
        AddEnqueueCopyPass(Graph,&R.Motion,Motion,FResolveRect(Start.X,Start.Y,End.X,End.Y));
        AddEnqueueCopyPass(Graph,&R.Color,Color,FResolveRect(Start.X,Start.Y,End.X,End.Y));++Captures;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_VELOCITY_QUEUE serial=%llu phase=%s frame=%llu crop=%d actual_raw=1"),Phase.Serial,*Phase.Label,Frame,Crop);
    }
};
}
#endif
