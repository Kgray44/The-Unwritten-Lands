#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "HanamiAggregateVisual.h"
#include "Readback.h"
namespace Radiance::HanamiAggregateVisual {
struct FQueue {
 struct FPending{FRHIGPUTextureReadback Only{TEXT("AggregateOnly")},Scene{TEXT("AggregateScene")};FResult Result;};
 TUniquePtr<FPending> Pending;
 void Observe(FRDGBuilder& Graph,const FSceneView& V,bool Exclusive){
  const uint64 Frame=V.Family->FrameCounter;
  if(Pending){auto& P=*Pending;if(P.Result.Frame>=Frame||!P.Only.IsReady()||!P.Scene.IsReady())return;
   int32 AP=0,AH=0,BP=0,BH=0;const auto* A=static_cast<const float*>(P.Only.Lock(AP,&AH));const auto* B=static_cast<const float*>(P.Scene.Lock(BP,&BH));
   const int32 W=P.Result.Size.X,H=P.Result.Size.Y;
   if(A&&B&&AP>=W&&BP>=W&&AH>=H&&BH>=H){P.Result.Custom.SetNumUninitialized(W*H);P.Result.Scene.SetNumUninitialized(W*H);
    for(int32 Y=0;Y<H;++Y){FMemory::Memcpy(P.Result.Custom.GetData()+Y*W,A+Y*AP,W*sizeof(float));FMemory::Memcpy(P.Result.Scene.GetData()+Y*W,B+Y*BP,W*sizeof(float));}}
   if(A)P.Only.Unlock();if(B)P.Scene.Unlock();Publish(MoveTemp(P.Result));Pending.Reset();return;
  }
  const auto R=Get();if(!Exclusive||!R.Id||!V.GetViewKey()||V.bCameraCut||!V.ViewMatrices.IsPerspectiveProjection()||V.Family->EngineShowFlags.VisualizeBuffer||
      FVector::Dist(R.Eye,V.ViewLocation)>.25||FVector::DotProduct(R.Direction,V.GetViewDirection())<.999998||FMath::Abs(R.Fov-V.FOV)>.1)return;
  const auto Rect=UE::FXRenderingUtils::GetRawViewRectUnsafe(V);if(Rect.Min!=FIntPoint::ZeroValue||Rect.Size()!=FIntPoint(1280,720)||V.UnscaledViewRect!=Rect)return;
  const auto* T=UE::FXRenderingUtils::GetOrCreateSceneTextureUniformBuffer(Graph,MakeStridedView(sizeof(FSceneView),&V,1),V.GetFeatureLevel(),ESceneTextureSetupMode::All);if(!T)return;
  FRDGTextureRef A=(*T)->CustomDepthTexture,B=(*T)->SceneDepthTexture;
  for(const auto* Tex:{A,B})if(!Tex||!Tex->HasBeenProduced()||Tex->Desc.NumSamples!=1||Tex->Desc.Dimension!=ETextureDimension::Texture2D||Tex->Desc.Extent.X<Rect.Max.X||Tex->Desc.Extent.Y<Rect.Max.Y)return;
  Pending=MakeUnique<FPending>();auto& P=*Pending;P.Result.Id=R.Id;P.Result.Frame=Frame;P.Result.Size=Rect.Size();P.Result.Eye=V.ViewLocation;P.Result.Direction=V.GetViewDirection();P.Result.Fov=V.FOV;P.Result.Z=V.InvDeviceZToWorldZTransform;P.Result.ClipToWorld=V.ViewMatrices.GetClipToWorld();
  const auto Desc=FRDGTextureDesc::Create2D(Rect.Size(),PF_R32_FLOAT,FClearValueBinding::None,TexCreate_ShaderResource|TexCreate_RenderTargetable);
  auto* D0=Graph.CreateTexture(Desc,TEXT("Radiance.AggregateOnly"));auto* D1=Graph.CreateTexture(Desc,TEXT("Radiance.AggregateScene"));
  AddDrawTexturePass(Graph,V,A,D0,Rect.Min,FIntPoint::ZeroValue,Rect.Size());AddDrawTexturePass(Graph,V,B,D1,Rect.Min,FIntPoint::ZeroValue,Rect.Size());
  AddEnqueueCopyPass(Graph,&P.Only,D0);AddEnqueueCopyPass(Graph,&P.Scene,D1);
 }
};
}
#endif
