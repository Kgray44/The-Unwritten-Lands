#include "StudioHanamiAggregateVisualNative.h"
#include "StudioHanamiPreview02Native.h"
#include "../RunningBuild.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Radiance/HanamiAggregateVisual.h"
#include "EngineUtils.h"
#include "Components/PrimitiveComponent.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "RenderingThread.h"
#endif
namespace WildwoodStudio::HanamiAggregateVisual {
bool Scope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!HanamiPreview02ArtCarpetBankApronScope()||!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPetalAggregateSurface")))return false;
 FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;
 FPaths::NormalizeDirectoryName(Dir);return FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronAggregateOptical-r01"),*FString(Genesis::RunningBuild::Revision).Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterPacketOptical-r01"),*FString(Genesis::RunningBuild::Revision).Left(4)),ESearchCase::CaseSensitive);
#else
 return false;
#endif
}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace {
using namespace Radiance::HanamiAggregateVisual;
struct Lease {uint32 Id=0;uint64 Start=0;int32 Station=-1,View=-1,Band=-1;FString Patch;TWeakObjectPtr<UPrimitiveComponent> Selected;TArray<TWeakObjectPtr<UPrimitiveComponent>> Crown;};
Lease Current;TSet<FString> Attempted;uint32 Serial=0;
void Restore(){
 if(auto* C=Current.Selected.Get())C->SetRenderCustomDepth(false);
 for(const auto& W:Current.Crown)if(auto* C=W.Get())C->SetRenderCustomDepth(true);
 Current={};Radiance::HanamiAggregateVisual::Cancel();
}
FString PatchId(const UPrimitiveComponent& C){for(const FName& Tag:C.ComponentTags){FString S=Tag.ToString();if(S.RemoveFromStart(TEXT("HanamiAggregateId_")))return S;}return {};}
}
bool Active(){return Current.Id!=0;}
bool Exclusive(UWorld& World){
 if(!Active()||!Current.Selected.IsValid())return false;int32 Count=0;
 for(TActorIterator<AActor> It(&World);It;++It){TInlineComponentArray<UPrimitiveComponent*> Cs;It->GetComponents(Cs);for(const auto* C:Cs)if(C&&C->IsRegistered()&&C->bRenderCustomDepth){if(C!=Current.Selected.Get())return false;++Count;}}
 return Count==1;
}
void Begin(UWorld& World,int32 Station,int32 View,FVector Eye,FVector Direction,double Fov){
 if(!Scope()||HanamiPreview02GroupPhase()!=HanamiPreview02::GroupPhase::Forest||Active()||Serial>=9||View<0||(View>2&&View!=7)||Fov!=90.)return;
 const auto* Depth=IConsoleManager::Get().FindConsoleVariable(TEXT("r.CustomDepth"));const auto* Jitter=IConsoleManager::Get().FindConsoleVariable(TEXT("r.CustomDepthTemporalAAJitter"));
 if(!Depth||Depth->GetInt()<=0||!Jitter||Jitter->GetInt()!=1)return;
 UPrimitiveComponent* Best=nullptr;double Near=1200.01;int32 Band=-1;FString Id;TArray<TWeakObjectPtr<UPrimitiveComponent>> Crown;
 for(TActorIterator<AActor> It(&World);It;++It){TInlineComponentArray<UPrimitiveComponent*> Cs;It->GetComponents(Cs);for(auto* C:Cs){
  if(!C||!C->IsRegistered())continue;
  if(C->bRenderCustomDepth){if(!C->ComponentHasTag(TEXT("StudioHanamiDetachedPetalsStudy")))return;Crown.Add(C);}
  if(!C->ComponentHasTag(TEXT("StudioHanamiPetalAggregate"))||!Cast<UProceduralMeshComponent>(C)||C->bRenderCustomDepth)continue;
  const FVector Delta=C->Bounds.Origin-Eye;const double D=Delta.Size();const int32 B=D<=180.?0:D<=350.?1:2;const FString K=PatchId(*C);
  // Bounds/frustum and distance only, decided before any raster or pigment sample.
  if(K.IsEmpty()||D>1200.||FVector::DotProduct(Delta.GetSafeNormal(),Direction)<.65||Attempted.Contains(K+FString::FromInt(B)))continue;
  if(D<Near||(D==Near&&K.Compare(Id)<0)){Best=C;Near=D;Band=B;Id=K;}
 }}
 if(!Best||Crown.Num()!=3)return; // preserve the already-proven exclusive 3 authored airborne groups
 Attempted.Add(Id+FString::FromInt(Band));Current.Id=++Serial;Current.Selected=Best;Current.Crown=MoveTemp(Crown);Current.Patch=Id;Current.Station=Station;Current.View=View;Current.Band=Band;Current.Start=GFrameCounter;
 for(const auto& W:Current.Crown)if(auto* C=W.Get())C->SetRenderCustomDepth(false);
 Best->SetRenderCustomDepth(true);
 // Bounded diagnostic synchronization of actual proxy state; never waits in movement.
 FlushRenderingCommands();
 if(!Exclusive(World)||!Radiance::HanamiAggregateVisual::Request({Current.Id,Eye,Direction,Fov})){Restore();return;}
 UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_AGGREGATE_VISUAL_REQUEST id=%u patch=%s station=%d view=%d band=%d frame=%llu range_cm=%.6f custom_only=1 world_visibility_unchanged=1 release=0"),Current.Id,*Id,Station,View,Band,Current.Start,Near);
}
bool Poll(const FString& LitFile,uint64 RequestFrame){
 if(!Active())return true;
 Radiance::HanamiAggregateVisual::FResult D;if(!Radiance::HanamiAggregateVisual::Poll(Current.Id,D)){
  if(GFrameCounter-Current.Start<120)return false;
  UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_AGGREGATE_VISUAL_HOLD id=%u reason=readback_timeout release=0"),Current.Id);Restore();return true;}
 const bool Ok=D.Size==FIntPoint(1280,720)&&D.Custom.Num()==1280*720&&D.Scene.Num()==1280*720&&D.Frame>=RequestFrame&&IFileManager::Get().FileSize(*LitFile)>8192;
 bool Saved=Ok;const FString Stem=LitFile+TEXT(".Aggregate");if(Ok)for(const auto* P:{&D.Custom,&D.Scene}){
  const FString Path=Stem+(P==&D.Custom?TEXT("Only.r32"):TEXT("Scene.r32"));
  Saved=Saved&&!FPaths::FileExists(Path)&&FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(reinterpret_cast<const uint8*>(P->GetData()),P->Num()*sizeof(float)),*Path);}
 FString Matrix;for(int32 I=0;I<4;++I)for(int32 J=0;J<4;++J){if(!Matrix.IsEmpty())Matrix+=TEXT(",");Matrix+=FString::Printf(TEXT("%.17g"),D.ClipToWorld.M[I][J]);}
 UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_AGGREGATE_VISUAL_READ id=%u patch=%s station=%d view=%d band=%d request=%llu render=%llu width=%d height=%d eye=%.6f,%.6f,%.6f direction=%.9f,%.9f,%.9f fov=%.6f z=%.12g,%.12g,%.12g,%.12g clip_to_world=%s saved=%d same_main_depth=1 same_pose_lit_only=1 resolved_lit_same_frame=0 optical=0 release=0"),Current.Id,*Current.Patch,Current.Station,Current.View,Current.Band,RequestFrame,D.Frame,D.Size.X,D.Size.Y,D.Eye.X,D.Eye.Y,D.Eye.Z,D.Direction.X,D.Direction.Y,D.Direction.Z,D.Fov,D.Z.X,D.Z.Y,D.Z.Z,D.Z.W,*Matrix,int32(Saved));
 Restore();return true;
}
void Cancel(){if(Active())Restore();}
#endif
}
