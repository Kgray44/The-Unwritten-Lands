#pragma once
#include "StudioBrackenNearPlan.h"
#include "StudioYoungGrowthNative.h"
namespace WildwoodStudio::BrackenNearNative {
struct FSource {BrackenNear::Form Form;const TCHAR* Mesh;const TCHAR* Material;const TCHAR* const* Textures;int32 TextureCount;FVector MinCm,MaxCm,AnchorCm;const FVector* Supports;int32 SupportCount;int32 Groups,Trunks;double MaxGapCm,MaxBurialCm;};
}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioBrackenNearPrivate.h")
#include "StudioBrackenNearPrivate.h"
#define STUDIO_BRACKEN_NEAR_PRIVATE 1
#else
#define STUDIO_BRACKEN_NEAR_PRIVATE 0
#endif
namespace WildwoodStudio::BrackenNearNative {
// The world-wide GPU lease counts the exact same private roster that Admit
// validates; neither inactive nor merely compiled-in private forms count.
inline int32 AssetCount(){
#if STUDIO_BRACKEN_NEAR_PRIVATE
 return BrackenNearScope()?int32(UE_ARRAY_COUNT(BrackenNearPrivate::Rows)):0;
#else
 return 0;
#endif
}
inline const FSource* Find(unsigned V){
#if STUDIO_BRACKEN_NEAR_PRIVATE
 for(const auto& S:BrackenNearPrivate::Rows)if(S.Form.Certificate.Variant==V)return &S;
#else
 (void)V;
#endif
 return nullptr;
}
inline std::vector<BrackenNear::Form> Forms(){std::vector<BrackenNear::Form> Result;for(unsigned V=0;V<4;++V)if(const auto* S=Find(V))Result.push_back(S->Form);return Result;}
inline bool SourceRead(USkeletalMesh* Mesh,const FSource& S){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!Mesh||Mesh->GetPathName()!=S.Mesh||Mesh->IsCompiling()||!Mesh->IsNaniteAssembly()||!Mesh->HasCachedNaniteAssemblyReferences()||Mesh->HasAnyDependenciesCompiling()||!Mesh->GetSkeleton())return false;
 const auto* Data=Mesh->GetResourceForRendering();const auto* Meta=Mesh->GetAssetUserData<UDynamicWindSkeletalData>();const int32 Bones=int32(S.Form.Certificate.Bones);
 if(!Data||!Data->HasValidNaniteData()||!Data->NaniteResourcesPtr||!Meta||!Meta->bIsEnabled||Meta->IsCompiling()||Meta->GetOuter()!=Mesh||Meta->MeshBoneData.Num()!=Bones||Mesh->GetRefSkeleton().GetRawBoneNum()!=Bones||Meta->SimulationGroups.Num()!=S.Groups)return false;
 int32 Trunks=0;for(const auto& G:Meta->SimulationGroups)Trunks+=G.bIsTrunkGroup?1:0;if(Trunks!=S.Trunks)return false;
 const auto& B=Data->NaniteResourcesPtr->MeshBounds;const FBox Bounds(FVector(B.Origin)-FVector(B.BoxExtent),FVector(B.Origin)+FVector(B.BoxExtent));
 const auto& Mats=Mesh->GetMaterials();if(!Bounds.IsValid||!Bounds.Min.Equals(S.MinCm,.2)||!Bounds.Max.Equals(S.MaxCm,.2)||Mats.Num()!=1)return false;
 auto* Mat=Mats[0].MaterialInterface.Get();HanamiMaterialEvidence::FSurface Read;if(!Mat||Mat->GetPathName()!=S.Material||!HanamiMaterialEvidence::ReadRuntimeSurface(Mat,Read))return false;
 TArray<UTexture*> Used;Mat->GetUsedTextures(Used);for(int32 I=0;I<S.TextureCount;++I){bool Found=false;for(auto* T:Used)if(T&&T->GetPathName()==S.Textures[I]){Found=true;break;}if(!Found)return false;}return true;
#else
 (void)Mesh;(void)S;return false;
#endif
}
inline bool Admit(ForestArt::FStudioWindModeLease& Wind,FString& Error){
 if(!BrackenNearRequested())return true;
#if STUDIO_BRACKEN_NEAR_PRIVATE
 FString Dir;const TCHAR* Args=FCommandLine::Get();if(!BrackenNearScope()||!FParse::Value(Args,TEXT("UserDir="),Dir)||!BrackenNearPrivate::Approved||!YoungGrowthNative::Match(Dir/TEXT("StudioBrackenNearReceipt.json"),BrackenNearPrivate::ReceiptSHA1)||UE_ARRAY_COUNT(BrackenNearPrivate::ContentFiles)!=UE_ARRAY_COUNT(BrackenNearPrivate::ContentSHA1)){Error=TEXT("Exact Bracken source and actual progressive frond optical or separate visible articulated pilot receipt required");return false;}
 TSet<FString> Paths;for(int32 I=0;I<int32(UE_ARRAY_COUNT(BrackenNearPrivate::ContentFiles));++I){const FString P=BrackenNearPrivate::ContentFiles[I];if(!P.StartsWith(TEXT("Content/"))||P.Contains(TEXT(".."))||Paths.Contains(P)||!YoungGrowthNative::Match(FPaths::Combine(FPaths::ProjectDir(),P),BrackenNearPrivate::ContentSHA1[I]))return false;Paths.Add(P);}
 TSet<unsigned> Variants;for(const auto& S:BrackenNearPrivate::Rows){const unsigned V=S.Form.Certificate.Variant;if(!BrackenNear::Eligible(S.Form)||V>=4||Variants.Contains(V)||!S.Mesh||!S.Material||!S.Supports||S.SupportCount<3||S.SupportCount>128||!S.Textures||S.TextureCount<2||S.TextureCount>16||S.Groups<1||S.Groups>3||S.Trunks<0||S.Trunks>S.Groups||!(S.MaxGapCm>0.&&S.MaxGapCm<=1.)||!(S.MaxBurialCm>0.&&S.MaxBurialCm<=1.5))return false;
  const TCHAR Letter=TCHAR('A'+V);const FString Exact=FString::Printf(TEXT("/Game/Megaplant_Library/Plant_Bracken_Fern/Plant_Bracken_Fern_01/Plant_Bracken_Fern_01_%c.Plant_Bracken_Fern_01_%c"),Letter,Letter);
  if(Exact!=S.Mesh||S.AnchorCm.ContainsNaN()||S.MinCm.ContainsNaN()||S.MaxCm.ContainsNaN())return false;
  const FVector Ext=FVector(FMath::Max(FMath::Abs(S.MinCm.X-S.AnchorCm.X),FMath::Abs(S.MaxCm.X-S.AnchorCm.X)),FMath::Max(FMath::Abs(S.MinCm.Y-S.AnchorCm.Y),FMath::Abs(S.MaxCm.Y-S.AnchorCm.Y)),0.);
  if(Ext.Size()*.01>S.Form.EnvelopeRadiusM||!((S.MaxCm-S.MinCm).Equals(FVector(S.Form.Certificate.NativeWidth,S.Form.Certificate.NativeDepth,S.Form.Certificate.NativeHeight)*100.,.2)))return false;
  for(int32 I=0;I<S.SupportCount;++I)if(S.Supports[I].ContainsNaN()||FVector2D(S.Supports[I].X-S.AnchorCm.X,S.Supports[I].Y-S.AnchorCm.Y).Size()*.01>S.Form.Certificate.RootReserve)return false;
  Variants.Add(V);auto* Mesh=LoadObject<USkeletalMesh>(nullptr,S.Mesh);if(Mesh){FAssetCompilingManager::Get().FinishAllCompilation();if(auto* Meta=const_cast<UDynamicWindSkeletalData*>(Mesh->GetAssetUserData<UDynamicWindSkeletalData>());Meta&&Mesh->HasCachedNaniteAssemblyReferences()&&Meta->MeshBoneData.Num()!=int32(S.Form.Certificate.Bones)&&!Meta->IsCompiling()){Meta->RegenerateMeshBoneDataIfNeeded();FAssetCompilingManager::Get().FinishAllCompilation();}}
  if(!SourceRead(Mesh,S)||!Wind.AdmitAsset(*Mesh,Error))return false;UE_LOG(LogTemp,Display,TEXT("STUDIO_BRACKEN_SOURCE variant=%u source=%s approved_optical=1 visible_articulated_pilot=%d progressive_qualified=%d root_samples=%d"),V,S.Mesh,int32(S.Form.Certificate.VisibleMotion==BotanicalFamily::Motion::VisibleArticulatedFrond),int32(S.Form.Certificate.VisibleMotion==BotanicalFamily::Motion::ProgressiveFrond),S.SupportCount);
 }
 return Variants.Num()==AssetCount()&&(HanamiPreview02RichMapComposite()?Variants.Num()==1&&Variants.Contains(3u):Variants.Num()>=1);
#else
 (void)Wind;Error=TEXT("Missing private progressive Bracken motion or separate visible articulated pilot and source support approval");return false;
#endif
}
inline bool PoseAndSupport(UPrimitiveComponent& Terrain,const FTransform& Frame,const BrackenNear::Proposal& Q,const FSource& S,FTransform& Pose,double& Delta){
 const auto& P=Q.Original;const FVector Pred(P.X*100.,P.Y*100.,(P.Z+P.EmbedM)*100.);const FVector World=Frame.TransformPosition(Pred);FHitResult Hit;
 if(!Terrain.LineTraceComponent(Hit,World+FVector(0,0,200),World-FVector(0,0,200),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=&Terrain||Hit.ImpactNormal.Z<.9)return false;
 const FVector Seat=Frame.InverseTransformPosition(Hit.ImpactPoint);Delta=FMath::Abs(Seat.Z-Pred.Z);if(Delta>1.5)return false;
 const FQuat Rotation=FRotator(0,FMath::RadiansToDegrees(P.Yaw),0).Quaternion();Pose=FTransform(Rotation,Seat-Rotation.RotateVector(S.AnchorCm),FVector::OneVector);
 for(int32 I=0;I<S.SupportCount;++I){const FVector W=Frame.TransformPosition(Pose.TransformPosition(S.Supports[I]));FHitResult Contact;
  if(!Terrain.LineTraceComponent(Contact,W+FVector(0,0,200),W-FVector(0,0,200),FCollisionQueryParams::DefaultQueryParam)||Contact.GetComponent()!=&Terrain)return false;const double D=W.Z-Contact.ImpactPoint.Z;if(D>S.MaxGapCm||-D>S.MaxBurialCm)return false;}
 return Pose.IsValid();
}
inline bool Register(AActor& Owner,USceneComponent& Root,UPrimitiveComponent& Terrain,const std::vector<BrackenNear::Proposal>& Rows,ForestArt::FNativeTile& Tile,ForestArt::FStudioWindModeLease& Wind){
 if(!BrackenNearScope())return false;const auto Frame=Root.GetComponentTransform();
 for(unsigned V=0;V<4;++V){TArray<FTransform> Poses;TArray<const BrackenNear::Proposal*> Accepted;TArray<double> Deltas;const auto* S=Find(V);for(const auto& Q:Rows)if(Q.SourceVariant==V){FTransform P;double D=0.;if(!S||!PoseAndSupport(Terrain,Frame,Q,*S,P,D))return false;Poses.Add(P);Accepted.Add(&Q);Deltas.Add(D);}if(Poses.IsEmpty())continue;
  auto* Mesh=LoadObject<USkeletalMesh>(nullptr,S->Mesh);if(!SourceRead(Mesh,*S))return false;auto* Provider=Wind.ProviderFor(*Owner.GetWorld(),*Mesh);if(!Provider||!Provider->IsGpuOnly())return false;
  auto* Batch=NewObject<UInstancedSkinnedMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Batch)return false;Batch->SetupAttachment(&Root);Owner.AddInstanceComponent(Batch);Tile.Components.Add(Batch);Batch->ComponentTags.Add(TEXT("WildwoodStudioArt"));Batch->ComponentTags.Add(TEXT("StudioNativeBracken"));Batch->SetSkinnedAssetAndUpdate(Mesh);Batch->SetTransformProvider(Provider);Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetGenerateOverlapEvents(false);Batch->SetCanEverAffectNavigation(false);Batch->SetCastShadow(true);Batch->SetEvaluateWorldPositionOffset(true);Batch->SetCullDistances(4240,5300);
  TArray<int32> Anim;Anim.Init(0,Poses.Num());const auto Ids=Batch->AddInstances(Poses,Anim,true,false);Batch->RegisterComponent();if(!Batch->IsRegistered()||Batch->GetInstanceCount()!=Poses.Num()||Ids.Num()!=Poses.Num()||Batch->GetTransformProvider()!=Provider||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Batch->CanEverAffectNavigation()||Batch->GetGenerateOverlapEvents()||!Batch->GetMaterial(0)||Batch->GetMaterial(0)->GetPathName()!=S->Material)return false;
  Owner.GetWorld()->SendAllEndOfFrameUpdates();FlushRenderingCommands();const auto* Proxy=Batch->GetSceneProxy();if(!Proxy)return false;bool NativeNanite=false;ENQUEUE_RENDER_COMMAND(BrackenNativeProxy)([Proxy,&NativeNanite](FRHICommandListImmediate&){NativeNanite=Proxy->IsNaniteMesh();});FlushRenderingCommands();if(!NativeNanite)return false;
  for(int32 I=0;I<Poses.Num();++I){FTransform Actual;if(!Batch->GetInstanceTransform(Ids[I],Actual,false)||!Actual.Equals(Poses[I],.001))return false;const auto& P=Accepted[I]->Original;
   ForestArt::FSeatedItem Item;Item.Id=P.Id;Item.AssemblyId=P.AssemblyId;Item.Kind=P.Kind;Item.Variant=P.Variant;Item.Component=Batch;Item.SkinId=Ids[I];Item.SourceHeel=S->AnchorCm;Item.InitialHeelWorld=Frame.TransformPosition(Actual.TransformPosition(S->AnchorCm));Item.EmbedCm=0.;Tile.SeatedItems.Add(Item);Tile.IdDigest=ForestArt::Mix(Tile.IdDigest^P.Id);const FMatrix44f M(Actual.ToMatrixWithScale());Tile.PoseDigest=FCrc::MemCrc32(&M,sizeof(M),Tile.PoseDigest);++Tile.Instances;++Tile.RootedGroundInstances;Tile.MaxSeatDeltaCm=FMath::Max(Tile.MaxSeatDeltaCm,Deltas[I]);
   UE_LOG(LogTemp,Display,TEXT("STUDIO_BRACKEN_REGISTER id=%llu source=%s variant=%u original_fern_variant=%u xy_m=%.6f,%.6f native_scale=1 seat_cm=%.6f actual_native=1 shared_gpu_provider=1 collision=0 nav=0 actual_supports=%d visible_articulated_pilot=%d progressive_qualified=%d release=0"),P.Id,S->Mesh,V,P.Variant,P.X,P.Y,Deltas[I],S->SupportCount,int32(S->Form.Certificate.VisibleMotion==BotanicalFamily::Motion::VisibleArticulatedFrond),int32(S->Form.Certificate.VisibleMotion==BotanicalFamily::Motion::ProgressiveFrond));}
 }
 return true;
}
}
