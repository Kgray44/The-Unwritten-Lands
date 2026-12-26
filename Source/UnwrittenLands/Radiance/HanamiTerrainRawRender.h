#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "HanamiTerrainRaw.h"
#include "Readback.h"
#include "PixelFormat.h"
namespace Radiance::HanamiTerrainRaw {
// One exact 1280x720 already-produced main deferred family. Never infer that a
// raw physical GBuffer channel equals BaseColor or normal until actual layout
// metadata and UE decode are independently established.
struct FQueue{
 struct FRead{FRHIGPUTextureReadback Read{TEXT("HanamiTerrainRaw")};FPlane Plane;};
 struct FPending{FResult Result;TArray<TUniquePtr<FRead>> Reads;};
 TUniquePtr<FPending> Pending;
 void Observe(FRDGBuilder& Graph,const FSceneView& V){
  const uint64 Frame=V.Family->FrameCounter;
  if(Pending){
   if(Pending->Result.Frame>=Frame)return;
   for(const auto& R:Pending->Reads)if(!R->Read.IsReady())return;
   auto& S=*Pending;
   for(auto& R:S.Reads){
    int32 Pitch=0,Height=0;const auto* Ptr=static_cast<const uint8*>(R->Read.Lock(Pitch,&Height));
    const int32 W=S.Result.Size.X,H=S.Result.Size.Y,B=R->Plane.BytesPerPixel;
    if(Ptr&&Pitch>=W&&Height>=H&&B>0&&B<=16){
      R->Plane.Bytes.SetNumUninitialized(W*H*B);
      for(int32 Y=0;Y<H;++Y)FMemory::Memcpy(R->Plane.Bytes.GetData()+Y*W*B,Ptr+Y*Pitch*B,W*B);
    }
    if(Ptr)R->Read.Unlock();S.Result.Planes.Add(MoveTemp(R->Plane));
   }
   Publish(MoveTemp(S.Result));Pending.Reset();return;
  }
  const auto R=GetRequest();if(!R.Id||!V.GetViewKey()||V.bCameraCut||!V.ViewMatrices.IsPerspectiveProjection()||V.Family->EngineShowFlags.VisualizeBuffer||
    FVector::Dist(R.Eye,V.ViewLocation)>.25||FVector::DotProduct(R.Direction,V.GetViewDirection())<.999998||FMath::Abs(R.Fov-V.FOV)>.1)return;
  const auto Rect=UE::FXRenderingUtils::GetRawViewRectUnsafe(V);
  if(Rect.Min!=FIntPoint::ZeroValue||Rect.Size()!=FIntPoint(1280,720)||V.UnscaledViewRect!=Rect)return;
  const auto* T=UE::FXRenderingUtils::GetOrCreateSceneTextureUniformBuffer(Graph,MakeStridedView(sizeof(FSceneView),&V,1),V.GetFeatureLevel(),ESceneTextureSetupMode::All);
  if(!T)return;
  const FRDGTextureRef Sources[]={(*T)->GBufferATexture,(*T)->GBufferBTexture,(*T)->GBufferCTexture,(*T)->SceneColorTexture,(*T)->SceneDepthTexture,(*T)->GBufferDTexture};
  const TCHAR* Names[]={TEXT("GBufferA"),TEXT("GBufferB"),TEXT("GBufferC"),TEXT("SceneColor"),TEXT("DeviceDepthR32"),TEXT("GBufferD")};
  // Extra native CustomData only for the requested art Forest material view.
  // Existing plane order and all old five-plane requests remain unchanged.
  const int32 Count=R.IncludeTransmission?6:5;
  for(int32 I=0;I<Count;++I){const auto* Tex=Sources[I];if(!Tex||!Tex->HasBeenProduced()||Tex->Desc.NumSamples!=1||Tex->Desc.Dimension!=ETextureDimension::Texture2D||Tex->Desc.Extent.X<Rect.Max.X||Tex->Desc.Extent.Y<Rect.Max.Y)return;
    if(I!=4){const auto& F=GPixelFormats[Tex->Desc.Format];if(F.BlockSizeX!=1||F.BlockSizeY!=1||F.BlockBytes<=0||F.BlockBytes>16)return;}}
  Pending=MakeUnique<FPending>();auto& S=*Pending;S.Result.Id=R.Id;S.Result.Frame=Frame;S.Result.Size=Rect.Size();S.Result.Eye=V.ViewLocation;S.Result.Direction=V.GetViewDirection();S.Result.Fov=V.FOV;S.Result.Z=V.InvDeviceZToWorldZTransform;S.Result.PreExposure=V.State?V.State->GetPreExposure():0.f;
  // Capture the exact jittered primary view used to produce these raw pixels.
  S.Result.ClipToWorld=V.ViewMatrices.GetClipToWorld();S.Result.Jitter=V.ViewMatrices.GetTemporalAAJitter();S.Result.ViewOrigin=V.ViewMatrices.GetViewOrigin();
  for(int32 I=0;I<Count;++I){
    FRDGTextureRef Tex=Sources[I];
    if(I==4){const auto Desc=FRDGTextureDesc::Create2D(Rect.Size(),PF_R32_FLOAT,FClearValueBinding::None,TexCreate_ShaderResource|TexCreate_RenderTargetable);auto* Tile=Graph.CreateTexture(Desc,TEXT("Radiance.HanamiTerrainRawDepth"));AddDrawTexturePass(Graph,V,Tex,Tile,Rect.Min,FIntPoint::ZeroValue,Rect.Size());Tex=Tile;}
    auto Read=MakeUnique<FRead>();Read->Plane.Name=FName(Names[I]);Read->Plane.Format=int32(Tex->Desc.Format);Read->Plane.BytesPerPixel=GPixelFormats[Tex->Desc.Format].BlockBytes;Read->Plane.SRGB=EnumHasAnyFlags(Tex->Desc.Flags,TexCreate_SRGB);
    AddEnqueueCopyPass(Graph,&Read->Read,Tex);S.Reads.Add(MoveTemp(Read));
  }
 }
};
}
#endif
