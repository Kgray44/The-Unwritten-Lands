#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Radiance/HanamiTerrainRaw.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/World.h"
#include "Components/DirectionalLightComponent.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInterface.h"
#include "PixelFormat.h"
namespace StudioShadowWitness {
// Bounds and physical ray hits nominate possible casters, never prove which
// rendered shadow ray was occluded (non-query WPO foliage is not a trace mesh).
struct FState{uint32 Id=0;uint64 Frame=0;FVector Eye=FVector::ZeroVector,Aim=FVector::ZeroVector;double Fov=0.;};
enum class EState{Pending,Failed,Complete};
inline bool CrossBounds(const FBox& Box,const FVector& Start,const FVector& Ray){
 double Lo=0.,Hi=4000.;for(int32 Axis=0;Axis<3;++Axis){const double D=Ray[Axis];if(FMath::Abs(D)<1.e-9){if(Start[Axis]<Box.Min[Axis]||Start[Axis]>Box.Max[Axis])return false;continue;}double A=(Box.Min[Axis]-Start[Axis])/D,B=(Box.Max[Axis]-Start[Axis])/D;if(A>B)Swap(A,B);Lo=FMath::Max(Lo,A);Hi=FMath::Min(Hi,B);if(Lo>Hi)return false;}return Hi>.5;
}
FORCENOINLINE EState Capture(FState& S,APlayerCameraManager& Cam,UWorld& World,uint32 Id,const TCHAR* Scene){
 using namespace Radiance::HanamiTerrainRaw;
 if(!S.Id){S={Id,GFrameCounter,Cam.GetCameraLocation(),Cam.GetCameraRotation().Vector(),Cam.GetFOVAngle()};if(!Request({Id,S.Eye,S.Aim,S.Fov})){S={};return EState::Failed;}return EState::Pending;}
 if(S.Id!=Id||FVector::Dist(Cam.GetCameraLocation(),S.Eye)>.25||FVector::DotProduct(Cam.GetCameraRotation().Vector(),S.Aim)<.999998||FMath::Abs(Cam.GetFOVAngle()-S.Fov)>.03){Cancel();S={};return EState::Failed;}
 FResult R;if(!Poll(Id,R))return EState::Pending;
 if(R.Frame<S.Frame||R.Size!=FIntPoint(1280,720)||R.Planes.Num()!=5||!FMath::IsFinite(R.PreExposure)||R.PreExposure<=0.f||FVector::Dist(R.Eye,S.Eye)>.25||FVector::DotProduct(R.Direction,S.Aim)<.999998||FMath::Abs(R.Fov-S.Fov)>.1){S={};return EState::Failed;}
 const TCHAR* PlaneNames[]={TEXT("GBufferA"),TEXT("GBufferB"),TEXT("GBufferC"),TEXT("SceneColor"),TEXT("DeviceDepthR32")};
 for(int32 I=0;I<5;++I){const auto& P=R.Planes[I];if(P.Name!=FName(PlaneNames[I])||P.BytesPerPixel<=0||P.BytesPerPixel>16||P.Bytes.Num()!=1280*720*P.BytesPerPixel||(I==4&&(P.BytesPerPixel!=4||P.Format!=int32(PF_R32_FLOAT)))){S={};return EState::Failed;}const FString Path=FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("ShadowWitness"))+Scene+PlaneNames[I]+TEXT(".bin"));if(FPaths::FileExists(Path)||!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(P.Bytes.GetData(),P.Bytes.Num()),*Path)){S={};return EState::Failed;}UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_SHADOW_PLANE scene=%s frame=%llu name=%s format=%d bpp=%d srgb=%d bytes=%d"),Scene,R.Frame,PlaneNames[I],P.Format,P.BytesPerPixel,int32(P.SRGB),P.Bytes.Num());}
 // Fixed, prior-image declared regions: three inner/three exterior samples.
 const FIntPoint Bank[]={ {1090,600},{1120,625},{1150,610},{1000,600},{1215,625},{1120,500} };
 const FIntPoint Ground[]={ {962,337},{982,348},{991,358},{925,375},{1040,350},{960,305} };
 const FIntPoint Shift[]={ {750,316},{776,328},{795,337},{715,360},{850,325},{765,280} };
 const FIntPoint* Pixels=Id==0x53480401u?Bank:(Id==0x53480402u?Ground:Shift);
 TArray<FVector> Suns;for(TActorIterator<ADirectionalLight> It(&World);It;++It){auto* Light=It->GetLightComponent();if(IsValid(Light)&&Light->IsRegistered()&&Light->IsVisible()&&Light->Intensity>0.f){Suns.Add(-Light->GetComponentTransform().GetUnitAxis(EAxis::X));UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_SHADOW_LIGHT scene=%s frame=%llu index=%d path=%s direction=%.9f,%.9f,%.9f intensity=%.6f"),Scene,R.Frame,Suns.Num()-1,*Light->GetPathName(),Suns.Last().X,Suns.Last().Y,Suns.Last().Z,Light->Intensity);}}
 if(Suns.Num()!=1){S={};return EState::Failed;}
 for(int32 Row=0;Row<4;++Row)UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_SHADOW_MATRIX scene=%s frame=%llu row=%d values=%.17g,%.17g,%.17g,%.17g"),Scene,R.Frame,Row,R.ClipToWorld.M[Row][0],R.ClipToWorld.M[Row][1],R.ClipToWorld.M[Row][2],R.ClipToWorld.M[Row][3]);
 const auto& Depth=R.Planes[4].Bytes;const FVector Sun=Suns[0];
 for(int32 I=0;I<6;++I){const auto P=Pixels[I];float Z=0;FMemory::Memcpy(&Z,Depth.GetData()+4*(P.Y*1280+P.X),4);if(!FMath::IsFinite(Z)||Z<=0.f||Z>1.f){S={};return EState::Failed;}const FVector4 C=R.ClipToWorld.TransformFVector4(FVector4(2.*(P.X+.5)/1280.-1.,1.-2.*(P.Y+.5)/720.,Z,1.));if(!FMath::IsFinite(C.W)||FMath::Abs(C.W)<1.e-8){S={};return EState::Failed;}const FVector Point(C.X/C.W,C.Y/C.W,C.Z/C.W);if(Point.ContainsNaN()){S={};return EState::Failed;}
  const FVector View=(Point-R.Eye).GetSafeNormal();FHitResult Receiver,Solar;FCollisionQueryParams Params(SCENE_QUERY_STAT(AstraShadowWitness),true);Params.bReturnFaceIndex=true;const bool Hit=World.LineTraceSingleByChannel(Receiver,R.Eye,Point+View*20.,ECC_Visibility,Params);const bool SunHit=World.LineTraceSingleByChannel(Solar,Point+Sun*2.,Point+Sun*4000.,ECC_Visibility,Params);auto* Rec=Receiver.GetComponent();auto* Occ=Solar.GetComponent();
  UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_SHADOW_SAMPLE scene=%s frame=%llu sample=%d inner=%d pixel=%d,%d depth=%.9g world_cm=%.6f,%.6f,%.6f receiver_hit=%d receiver_error_cm=%.6f receiver=%s receiver_face=%d sun_query_hit=%d sun_query=%s query_only=1"),Scene,R.Frame,I,int32(I<3),P.X,P.Y,Z,Point.X,Point.Y,Point.Z,int32(Hit),Hit?FVector::Dist(Point,Receiver.ImpactPoint):-1.,Rec?*Rec->GetPathName():TEXT("NONE"),Receiver.FaceIndex,int32(SunHit),Occ?*Occ->GetPathName():TEXT("NONE"));
  if(Rec){for(int32 Slot=0;Slot<Rec->GetNumMaterials();++Slot){auto* Mat=Rec->GetMaterial(Slot);UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_SHADOW_RECEIVER_SLOT scene=%s sample=%d slot=%d material=%s collision_face_assignment=0"),Scene,I,Slot,Mat?*Mat->GetPathName():TEXT("NONE"));}}
  int32 Candidates=0;for(TActorIterator<AActor> It(&World);It;++It){TInlineComponentArray<UPrimitiveComponent*> Components(*It);for(auto* Prim:Components){if(!IsValid(Prim)||!Prim->IsRegistered()||!Prim->CastShadow||(!Prim->IsVisible()&&!Prim->bCastHiddenShadow)||Prim==Rec||!CrossBounds(Prim->Bounds.GetBox(),Point+Sun*2.,Sun))continue;++Candidates;if(Candidates<=32){UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_SHADOW_CANDIDATE scene=%s sample=%d ordinal=%d primitive=%s class=%s visible=%d hidden_shadow=%d bounds_only=1 optical_caster=0"),Scene,I,Candidates,*Prim->GetPathName(),*Prim->GetClass()->GetName(),int32(Prim->IsVisible()),int32(Prim->bCastHiddenShadow));}}}
  UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_SHADOW_CENSUS scene=%s sample=%d candidates=%d truncated=%d max_ray_cm=4000 optical_caster=0"),Scene,I,Candidates,int32(Candidates>32));
 }
 UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_SHADOW_COMPLETE scene=%s frame=%llu samples=6 pre=%.9g eye=%.6f,%.6f,%.6f aim=%.9f,%.9f,%.9f fov=%.6f raw_main=1 visual_caster_proven=0 light_changed=0 material_changed=0"),Scene,R.Frame,R.PreExposure,R.Eye.X,R.Eye.Y,R.Eye.Z,R.Direction.X,R.Direction.Y,R.Direction.Z,R.Fov);S={};return EState::Complete;
}
}
#endif
