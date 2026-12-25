#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "HanamiPrimaryDepth.h"
#include "Readback.h"
namespace Radiance::HanamiDepth
{
struct FPrimaryDepthQueue
{
    struct FPending { FRHIGPUTextureReadback Read{TEXT("HanamiDepth")}; FResult Result; };
    TUniquePtr<FPending> Pending;
    void Observe(FRDGBuilder& Graph,const FSceneView& V)
    {
        const uint64 Frame=V.Family->FrameCounter;
        if(Pending&&Pending->Result.Frame<Frame&&Pending->Read.IsReady())
        {
            auto& S=*Pending;int32 Pitch=0,Height=0;
            const float* Data=static_cast<const float*>(S.Read.Lock(Pitch,&Height));
            if(Data&&Pitch>=S.Result.Size.X&&Height>=S.Result.Size.Y)
            {
                S.Result.Device.SetNumUninitialized(S.Result.Size.X*S.Result.Size.Y);
                for(int32 Y=0;Y<S.Result.Size.Y;++Y)
                    FMemory::Memcpy(S.Result.Device.GetData()+Y*S.Result.Size.X,Data+Y*Pitch,S.Result.Size.X*sizeof(float));
            }
            if(Data)S.Read.Unlock();
            Publish(MoveTemp(S.Result));Pending.Reset();return;
        }
        if(Pending)return;
        const FRequest R=GetRequest();
        if(!R.Id||!V.GetViewKey()||V.bCameraCut||!V.ViewMatrices.IsPerspectiveProjection()||V.Family->EngineShowFlags.VisualizeBuffer||
           FVector::Dist(R.Eye,V.ViewLocation)>.25||FVector::DotProduct(R.Direction,V.GetViewDirection())<.999998||
           FMath::Abs(R.Fov-V.FOV)>.1)return;
        const auto Rect=UE::FXRenderingUtils::GetRawViewRectUnsafe(V);
        // Actual 1:1 primary/output only; never rescale or fill a guessed sample.
        if(Rect.Min!=FIntPoint::ZeroValue||Rect.Size()!=FIntPoint(1280,720)||V.UnscaledViewRect!=Rect)return;
        const auto* Textures=UE::FXRenderingUtils::GetOrCreateSceneTextureUniformBuffer(
            Graph,MakeStridedView(sizeof(FSceneView),&V,1),V.GetFeatureLevel(),ESceneTextureSetupMode::SceneDepth);
        FRDGTextureRef Depth=Textures?(*Textures)->SceneDepthTexture:nullptr;
        if(!Depth||!Depth->HasBeenProduced()||Depth->Desc.NumSamples!=1||Depth->Desc.Dimension!=ETextureDimension::Texture2D||
           Depth->Desc.Extent.X<Rect.Max.X||Depth->Desc.Extent.Y<Rect.Max.Y)return;
        Pending=MakeUnique<FPending>();auto& S=*Pending;
        S.Result.Id=R.Id;S.Result.Frame=Frame;S.Result.Size=Rect.Size();S.Result.Eye=V.ViewLocation;
        S.Result.Direction=V.GetViewDirection();S.Result.Fov=V.FOV;S.Result.Z=V.InvDeviceZToWorldZTransform;
        const auto Desc=FRDGTextureDesc::Create2D(Rect.Size(),PF_R32_FLOAT,FClearValueBinding::None,TexCreate_ShaderResource|TexCreate_RenderTargetable);
        auto* Tile=Graph.CreateTexture(Desc,TEXT("Radiance.HanamiPrimaryDepth"));
        AddDrawTexturePass(Graph,V,Depth,Tile,Rect.Min,FIntPoint::ZeroValue,Rect.Size());
        AddEnqueueCopyPass(Graph,&S.Read,Tile);
    }
};
}
#endif
