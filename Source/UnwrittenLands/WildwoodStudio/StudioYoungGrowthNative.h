#pragma once
#include "YoungGrowthPalette.h"
#include "ForestArtNative.h"
#include "StudioRoute.h"
#include "StudioHanamiMaterialEvidence.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/NaniteResources.h"
#include "DynamicWindSkeletalData.h"
#include "Animation/TransformProviderData.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Misc/Crc.h"
#include "GameFramework/Actor.h"
#include "CollisionQueryParams.h"
#include "AssetCompilingManager.h"
#include "PrimitiveSceneProxy.h"
#include "RenderingThread.h"
#include "Engine/Texture2D.h"
namespace WildwoodStudio::YoungGrowthNative {
struct FSource{
 YoungGrowthPalette::Profile Profile;
 const TCHAR* Mesh;const TCHAR* Bark;const TCHAR* Foliage;const TCHAR* const* Textures;int32 TextureCount;
 FVector MinCm,MaxCm;int32 Bones,BranchParents;
 const FVector* Supports;int32 SupportCount;double RootZCm,MaxGapCm,MaxBuryCm,ProxyHalfM;
 bool NonBlockingApproved;
};
}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioYoungGrowthPrivate.h")
#include "StudioYoungGrowthPrivate.h"
#define STUDIO_YOUNG_GROWTH_PRIVATE 1
#else
#define STUDIO_YOUNG_GROWTH_PRIVATE 0
#endif
namespace WildwoodStudio::YoungGrowthNative {
inline int32 AssetCount(){
#if STUDIO_YOUNG_GROWTH_PRIVATE
 return YoungGrowthCommandScope()?int32(UE_ARRAY_COUNT(YoungGrowthPrivate::Rows)):0;
#else
 return 0;
#endif
}
inline const FSource* Find(uint64 Id){
#if STUDIO_YOUNG_GROWTH_PRIVATE
 for(const auto& S:YoungGrowthPrivate::Rows)if(S.Profile.SourceId==Id)return &S;
#else
 (void)Id;
#endif
 return nullptr;
}
inline std::vector<YoungGrowthPalette::Profile> Profiles(){
 std::vector<YoungGrowthPalette::Profile> P;
#if STUDIO_YOUNG_GROWTH_PRIVATE
 if(YoungGrowthCommandScope())for(const auto& S:YoungGrowthPrivate::Rows)P.push_back(S.Profile);
#endif
 return P;
}
inline bool Match(const FString& Path,const TCHAR* Hash){
 TArray<uint8> Bytes;if(!Hash||FCString::Strlen(Hash)!=40||!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;
 uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Hash,ESearchCase::IgnoreCase);
}
inline bool Materials(UMaterialInterface* A,UMaterialInterface* B,const FSource& S){
 HanamiMaterialEvidence::FSurface ARead,BRead;
 if(!A||!B||A->GetPathName()!=S.Bark||B->GetPathName()!=S.Foliage||!HanamiMaterialEvidence::ReadRuntimeSurface(A,ARead)||!HanamiMaterialEvidence::ReadRuntimeSurface(B,BRead)||!S.Textures||S.TextureCount<2||S.TextureCount>32)return false;
 TArray<UTexture*> Used,Other;A->GetUsedTextures(Used);B->GetUsedTextures(Other);Used.Append(Other);
 for(int32 I=0;I<S.TextureCount;++I){bool Found=false;for(auto* T:Used)if(T&&T->GetPathName()==S.Textures[I]){Found=true;break;}if(!Found)return false;}return true;
}
inline bool SourceRead(USkeletalMesh* Mesh,const FSource& S){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!Mesh||Mesh->GetPathName()!=S.Mesh||Mesh->IsCompiling()||!Mesh->IsNaniteAssembly()||!Mesh->HasCachedNaniteAssemblyReferences()||Mesh->HasAnyDependenciesCompiling()||!Mesh->GetSkeleton())return false;
 const auto* Data=Mesh->GetResourceForRendering();const auto* Meta=Mesh->GetAssetUserData<UDynamicWindSkeletalData>();
 if(!Data||!Data->HasValidNaniteData()||!Data->NaniteResourcesPtr||!Meta||!Meta->bIsEnabled||Meta->IsCompiling()||Meta->GetOuter()!=Mesh||Meta->SimulationGroups.Num()!=3||Meta->MeshBoneData.Num()!=S.Bones||Mesh->GetRefSkeleton().GetRawBoneNum()!=S.Bones)return false;
 int32 Trunks=0;for(const auto& G:Meta->SimulationGroups)Trunks+=G.bIsTrunkGroup?1:0;
 TArray<int32> Children;Children.Init(0,S.Bones);for(int32 I=0;I<S.Bones;++I){const int32 Parent=Mesh->GetRefSkeleton().GetRawParentIndex(I);if(Parent>=I||Parent<INDEX_NONE)return false;if(Parent>=0)++Children[Parent];}
 int32 Branches=0;for(int32 C:Children)Branches+=C>1?1:0;
 const auto& A=Data->NaniteResourcesPtr->MeshBounds;const FBox B(FVector(A.Origin)-FVector(A.BoxExtent),FVector(A.Origin)+FVector(A.BoxExtent));
 const auto& Mats=Mesh->GetMaterials();return Trunks==1&&Branches==S.BranchParents&&B.IsValid&&B.Min.Equals(S.MinCm,.2)&&B.Max.Equals(S.MaxCm,.2)&&B.GetSize().Equals(FVector(S.Profile.Bounds.WidthM,S.Profile.Bounds.DepthM,S.Profile.Bounds.HeightM)*100.,.2)&&Mats.Num()==2&&Materials(Mats[0].MaterialInterface.Get(),Mats[1].MaterialInterface.Get(),S);
#else
 (void)Mesh;(void)S;return false;
#endif
}
inline bool Admit(ForestArt::FStudioWindModeLease& Wind,FString& Error){
 if(!YoungGrowthRequested())return true;
#if STUDIO_YOUNG_GROWTH_PRIVATE
 FString Dir;const TCHAR* Args=FCommandLine::Get();
 if(!YoungGrowthCommandScope()||!FParse::Value(Args,TEXT("UserDir="),Dir)||!YoungGrowthPrivate::Approved||AssetCount()<2||AssetCount()>8||
 !Match(Dir/TEXT("StudioYoungGrowthReceipt.json"),YoungGrowthPrivate::ReceiptSHA1)||UE_ARRAY_COUNT(YoungGrowthPrivate::ContentFiles)!=UE_ARRAY_COUNT(YoungGrowthPrivate::ContentSHA1)){Error=TEXT("Exact private young-growth receipt required");return false;}
 TSet<FString> Seen;for(int32 I=0;I<int32(UE_ARRAY_COUNT(YoungGrowthPrivate::ContentFiles));++I){const FString P=YoungGrowthPrivate::ContentFiles[I];if(!P.StartsWith(TEXT("Content/"))||P.Contains(TEXT(".."))||Seen.Contains(P)||!Match(FPaths::Combine(FPaths::ProjectDir(),P),YoungGrowthPrivate::ContentSHA1[I])){Error=TEXT("Exact young-growth dependency seal differs");return false;}Seen.Add(P);}
 TSet<uint64> Ids;bool Maple=false,Beech=false;
 for(const auto& S:YoungGrowthPrivate::Rows){using Y=YoungGrowthPalette::Family;
  if((S.Profile.Species!=Y::Maple&&S.Profile.Species!=Y::Beech)||!S.Profile.Eligible()||Ids.Contains(S.Profile.SourceId)||!FString(S.Mesh).StartsWith(TEXT("/Game/Foundry/StudioYoungGrowth/"))||S.Bones<2||S.BranchParents<1||!S.Supports||S.SupportCount<3||S.SupportCount>1024||!FMath::IsFinite(S.RootZCm)||!(S.MaxGapCm>0.&&S.MaxGapCm<=1.5&&S.MaxBuryCm>0.&&S.MaxBuryCm<=2.)||
    (!S.NonBlockingApproved&&!(S.ProxyHalfM>=S.Profile.RootRadiusM&&S.ProxyHalfM<=.8))){Error=TEXT("Invalid reviewed young-growth root/role/source");return false;}
  Ids.Add(S.Profile.SourceId);Maple|=S.Profile.Species==Y::Maple;Beech|=S.Profile.Species==Y::Beech;
  auto* Mesh=LoadObject<USkeletalMesh>(nullptr,S.Mesh);if(Mesh){FAssetCompilingManager::Get().FinishAllCompilation();if(auto* Meta=const_cast<UDynamicWindSkeletalData*>(Mesh->GetAssetUserData<UDynamicWindSkeletalData>());Meta&&Mesh->HasCachedNaniteAssemblyReferences()&&Meta->MeshBoneData.Num()!=S.Bones&&!Meta->IsCompiling()){Meta->RegenerateMeshBoneDataIfNeeded();FAssetCompilingManager::Get().FinishAllCompilation();}}
  if(!SourceRead(Mesh,S)||!Wind.AdmitAsset(*Mesh,Error)){Error=TEXT("Exact young-growth native assembly/wind/material readback failed");return false;}
  UE_LOG(LogTemp,Display,TEXT("STUDIO_YOUNG_SOURCE id=%llu source=%s bones=%d branches=%d supports=%d gpu_owner=1 native_scale=1"),S.Profile.SourceId,S.Mesh,S.Bones,S.BranchParents,S.SupportCount);
 }
 return Maple&&Beech;
#else
 (void)Wind;Error=TEXT("No private Maple/Beech fresh, optical and assembled physical source approval");return false;
#endif
}
inline bool PoseAndSupport(UPrimitiveComponent& Terrain,const FTransform& Frame,const YoungGrowthPalette::Proposal& Q,const FSource& S,FTransform& Pose,double& Delta){
 const auto& P=Q.Seat;const FVector Pred(P.X*100.,P.Y*100.,(P.Z+P.EmbedM)*100.);const FVector World=Frame.TransformPosition(Pred);FHitResult Hit;
 if(!Terrain.LineTraceComponent(Hit,World+FVector(0,0,200),World-FVector(0,0,200),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=&Terrain||Hit.ImpactNormal.Z<.89)return false;
 const FVector Seat=Frame.InverseTransformPosition(Hit.ImpactPoint);Delta=FMath::Abs(Seat.Z-Pred.Z);if(Delta>1.5)return false;
 Pose=FTransform(FRotator(0,FMath::RadiansToDegrees(P.Yaw),0),FVector(Pred.X,Pred.Y,Seat.Z-P.EmbedM*100.-S.RootZCm),FVector::OneVector);
 for(int32 I=0;I<S.SupportCount;++I){const FVector W=Frame.TransformPosition(Pose.TransformPosition(S.Supports[I]));FHitResult Contact;
  if(!Terrain.LineTraceComponent(Contact,W+FVector(0,0,200),W-FVector(0,0,200),FCollisionQueryParams::DefaultQueryParam)||Contact.GetComponent()!=&Terrain)return false;
  const double D=W.Z-Contact.ImpactPoint.Z;if(D>S.MaxGapCm||-D>S.MaxBuryCm)return false;
 }
 return Pose.IsValid();
}
inline bool Register(AActor& Owner,USceneComponent& Root,UPrimitiveComponent& Terrain,const std::vector<YoungGrowthPalette::Proposal>& Rows,ForestArt::FNativeTile& Tile,ForestArt::FStudioWindModeLease& Wind){
 if(!YoungGrowthCommandScope())return false;const FTransform Frame=Root.GetComponentTransform();
 for(const auto& Q:Rows){const auto* S=Find(Q.SourceId);if(!S)return false;
  auto* Mesh=LoadObject<USkeletalMesh>(nullptr,S->Mesh);if(!SourceRead(Mesh,*S))return false;auto* Provider=Wind.ProviderFor(*Owner.GetWorld(),*Mesh);if(!Provider||!Provider->IsGpuOnly())return false;
  FTransform Pose;double Delta=0.;if(!PoseAndSupport(Terrain,Frame,Q,*S,Pose,Delta))return false;
  auto* Batch=NewObject<UInstancedSkinnedMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Batch)return false;
  Batch->SetupAttachment(&Root);Owner.AddInstanceComponent(Batch);Tile.Components.Add(Batch);Batch->ComponentTags.Add(TEXT("WildwoodStudioArt"));Batch->ComponentTags.Add(TEXT("StudioNativeTree"));
  Batch->SetSkinnedAssetAndUpdate(Mesh);Batch->SetTransformProvider(Provider);Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetGenerateOverlapEvents(false);Batch->SetCanEverAffectNavigation(false);Batch->SetCastShadow(true);Batch->SetEvaluateWorldPositionOffset(true);Batch->SetCullDistances(17000,23000);
  TArray<FTransform> Poses{Pose};TArray<int32> Anim{0};const auto Ids=Batch->AddInstances(Poses,Anim,true,false);Batch->RegisterComponent();FTransform Actual;
  if(!Batch->IsRegistered()||Batch->GetInstanceCount()!=1||Ids.Num()!=1||Batch->GetTransformProvider()!=Provider||!Batch->GetInstanceTransform(Ids[0],Actual,false)||!Actual.Equals(Pose,.001)||!Materials(Batch->GetMaterial(0),Batch->GetMaterial(1),*S))return false;
  Owner.GetWorld()->SendAllEndOfFrameUpdates();FlushRenderingCommands();const auto* Proxy=Batch->GetSceneProxy();if(!Proxy)return false;bool NativeNanite=false;ENQUEUE_RENDER_COMMAND(YoungGrowthActualProxy)([Proxy,&NativeNanite](FRHICommandListImmediate&){NativeNanite=Proxy->IsNaniteMesh();});FlushRenderingCommands();if(!NativeNanite)return false;
  UCapsuleComponent* Trunk=nullptr;if(!S->NonBlockingApproved){
   Trunk=NewObject<UCapsuleComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Trunk)return false;Trunk->SetupAttachment(&Root);Owner.AddInstanceComponent(Trunk);Tile.Components.Add(Trunk);
   const float Radius=float(S->Profile.RootRadiusM*100.),Half=float(S->ProxyHalfM*100.);Trunk->SetCapsuleSize(Radius,Half);Trunk->SetRelativeLocation(FVector(Q.Seat.X*100.,Q.Seat.Y*100.,Pose.GetLocation().Z+S->RootZCm+Q.Seat.EmbedM*100.+Half));Trunk->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Trunk->SetCollisionObjectType(ECC_WorldStatic);Trunk->SetCollisionResponseToAllChannels(ECR_Block);Trunk->SetGenerateOverlapEvents(false);Trunk->SetCanEverAffectNavigation(false);Trunk->SetHiddenInGame(true);Trunk->RegisterComponent();
   const FVector C=Trunk->GetComponentLocation(),Axis=FVector::ForwardVector*(Radius+25.);FHitResult Contact;if(!Trunk->IsRegistered()||!Trunk->LineTraceComponent(Contact,C+Axis,C-Axis,FCollisionQueryParams::DefaultQueryParam))return false;++Tile.TreeColliders;
  }
  ForestArt::FSeatedItem Item;Item.Id=Q.Seat.Id;Item.AssemblyId=Q.Seat.AssemblyId;Item.Kind=Q.Seat.Kind;Item.Variant=Q.Seat.Variant;Item.Component=Batch;Item.PhysicalCollider=Trunk;Item.SkinId=Ids[0];Item.SourceHeel=FVector(0,0,S->RootZCm);Item.InitialHeelWorld=Frame.TransformPosition(Actual.TransformPosition(Item.SourceHeel));Item.EmbedCm=Q.Seat.EmbedM*100.;Tile.SeatedItems.Add(Item);
  Tile.IdDigest=ForestArt::Mix(Tile.IdDigest^Q.Seat.Id);const FMatrix44f M(Actual.ToMatrixWithScale());Tile.PoseDigest=FCrc::MemCrc32(&M,sizeof(M),Tile.PoseDigest);++Tile.Instances;Tile.MaxSeatDeltaCm=FMath::Max(Tile.MaxSeatDeltaCm,Delta);
  UE_LOG(LogTemp,Display,TEXT("STUDIO_YOUNG_REGISTER id=%llu parent=%llu source=%s replace=%d pose=%.6f,%.6f,%.6f scale=1 seat_cm=%.6f exact_instance=1 actual_nanite=1 shared_gpu_provider=1 collision=%d actual_supports=%d release=0"),Q.Seat.Id,Q.Seat.ParentId,S->Mesh,int32(Q.ReplacesAnchor),Actual.GetLocation().X,Actual.GetLocation().Y,Actual.GetLocation().Z,Delta,int32(Trunk!=nullptr),S->SupportCount);
 }
 return true;
}
}
