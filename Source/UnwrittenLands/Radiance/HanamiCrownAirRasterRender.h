#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Readback.h"
namespace Radiance::HanamiCrownAirRaster {
// Actual masked native petal custom depth and main primary depth, same jittered
// main view. Game-thread source ownership excludes all other custom-depth
// primitives. This is pre-AA geometric pixel visibility, NOT resolved Lit hue.
struct FQueue {
 struct FPending{FRHIGPUTextureReadback Petals{TEXT("CrownAirOnly")},Scene{TEXT("CrownAirScene")};uint64 Frame=0;FIntPoint Size=FIntPoint::ZeroValue;FVector4f Z=FVector4f(0,0,0,0);};
 TUniquePtr<FPending> Pending;
 void Observe(FRDGBuilder& Graph,const FSceneView& V,bool Requested){
  const uint64 Frame=V.Family->FrameCounter;
  if(Pending){auto& P=*Pending;if(P.Frame>=Frame||!P.Petals.IsReady()||!P.Scene.IsReady())return;
   int32 PP=0,PH=0,SP=0,SH=0;const auto* A=static_cast<const float*>(P.Petals.Lock(PP,&PH));const auto* B=static_cast<const float*>(P.Scene.Lock(SP,&SH));
   unsigned Custom=0,Visible=0,Occluded=0,Missing=0,Bands[3]={};const bool Read=A&&B&&PP>=P.Size.X&&SP>=P.Size.X&&PH>=P.Size.Y&&SH>=P.Size.Y;
   if(Read){const auto Cm=[&](float D){return D*P.Z.X+P.Z.Y+1.f/(D*P.Z.Z-P.Z.W);};
    for(int32 Y=0;Y<P.Size.Y;++Y)for(int32 X=0;X<P.Size.X;++X){const float D=A[Y*PP+X],Main=B[Y*SP+X];if(!(D>0.f&&D<=1.f&&FMath::IsFinite(D)))continue;++Custom;
      if(!(Main>0.f&&Main<=1.f&&FMath::IsFinite(Main))){++Missing;continue;}const float C=Cm(D),M=Cm(Main);
      if(!FMath::IsFinite(C)||!FMath::IsFinite(M)||C<=0.f||M<=0.f){++Missing;continue;}
      if(FMath::Abs(C-M)<=.5f){++Visible;if(C>=50.f&&C<=800.f)++Bands[C<200.f?0:C<400.f?1:2];}else if(M<C)++Occluded;else ++Missing;}}
   if(A)P.Petals.Unlock();if(B)P.Scene.Unlock();
   UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CROWN_AIR_ACTUAL_RASTER frame=%llu observed=%llu width=%d height=%d readback=%d custom_only_pixels=%u primary_visible_pixels=%u primary_occluded_pixels=%u unmatched=%u visible_depth_05_2=%u visible_depth_2_4=%u visible_depth_4_8=%u same_main_frame=1 exclusive_source=1 pre_aa_depth_visibility=1 resolved_lit_claim=0 release=0"),P.Frame,Frame,P.Size.X,P.Size.Y,int32(Read),Custom,Visible,Occluded,Missing,Bands[0],Bands[1],Bands[2]);Pending.Reset();return;
  }
  if(!Requested||!V.GetViewKey()||V.bCameraCut||!V.ViewMatrices.IsPerspectiveProjection()||V.Family->EngineShowFlags.VisualizeBuffer)return;
  const auto Rect=UE::FXRenderingUtils::GetRawViewRectUnsafe(V);if(Rect.Min!=FIntPoint::ZeroValue||Rect.Size()!=FIntPoint(1280,720)||V.UnscaledViewRect!=Rect)return;
  const auto* T=UE::FXRenderingUtils::GetOrCreateSceneTextureUniformBuffer(Graph,MakeStridedView(sizeof(FSceneView),&V,1),V.GetFeatureLevel(),ESceneTextureSetupMode::All);if(!T)return;
  FRDGTextureRef A=(*T)->CustomDepthTexture,B=(*T)->SceneDepthTexture;
  for(const auto* Tex:{A,B})if(!Tex||!Tex->HasBeenProduced()||Tex->Desc.NumSamples!=1||Tex->Desc.Dimension!=ETextureDimension::Texture2D||Tex->Desc.Extent.X<Rect.Max.X||Tex->Desc.Extent.Y<Rect.Max.Y)return;
  Pending=MakeUnique<FPending>();auto& P=*Pending;P.Frame=Frame;P.Size=Rect.Size();P.Z=V.InvDeviceZToWorldZTransform;
  const auto Desc=FRDGTextureDesc::Create2D(Rect.Size(),PF_R32_FLOAT,FClearValueBinding::None,TexCreate_ShaderResource|TexCreate_RenderTargetable);
  auto* D0=Graph.CreateTexture(Desc,TEXT("Radiance.CrownAirOnly"));auto* D1=Graph.CreateTexture(Desc,TEXT("Radiance.CrownAirScene"));
  AddDrawTexturePass(Graph,V,A,D0,Rect.Min,FIntPoint::ZeroValue,Rect.Size());AddDrawTexturePass(Graph,V,B,D1,Rect.Min,FIntPoint::ZeroValue,Rect.Size());
  AddEnqueueCopyPass(Graph,&P.Petals,D0);AddEnqueueCopyPass(Graph,&P.Scene,D1);
 }
};
}
#endif
