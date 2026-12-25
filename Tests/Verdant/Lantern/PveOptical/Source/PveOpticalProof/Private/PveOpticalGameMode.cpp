#include "PveOpticalGameMode.h"
#include "PveWoodCrossSectionAudit.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Animation/TransformProviderData.h"
#include "DynamicWindSubsystem.h"
#include "DynamicWindSkeletalData.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/NaniteResources.h"
#include "Rendering/NaniteStreamingManager.h"
#include "PrimitiveSceneProxy.h"
#include "RenderingThread.h"
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#include "Materials/MaterialInterface.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UnrealClient.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,PveOpticalProof,"PveOpticalProof");
namespace {
constexpr TCHAR Package[]=TEXT("/ProceduralVegetationEditor/SampleAssets/StarterContent/DeciduousTree_01/PVE_Deciduous_Tree_01.PVE_Deciduous_Tree_01");
constexpr int32 Width=2560,Height=1600;
UDynamicWindSubsystem* ActualWind(UWorld* W){auto* Type=LoadClass<UWorldSubsystem>(nullptr,TEXT("/Script/DynamicWind.DynamicWindSubsystem"));return Type&&W?static_cast<UDynamicWindSubsystem*>(W->GetSubsystemBase(Type)):nullptr;}
int32 CVar(const TCHAR* Name){const auto* C=IConsoleManager::Get().FindConsoleVariable(Name);return C?C->GetInt():-1;}
}
APveOpticalGameMode::APveOpticalGameMode(){DefaultPawnClass=nullptr;HUDClass=nullptr;PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bStartWithTickEnabled=true;}
void APveOpticalGameMode::BeginPlay(){Super::BeginPlay();Started=FPlatformTime::Seconds();const TCHAR* Args=FCommandLine::Get();
 if(!FParse::Param(Args,TEXT("PveInstalledReadOnlyOptical"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("unattended"))||!GetWorld()->IsGameWorld()||IsRunningCommandlet()){End(2,TEXT("private game viewport admission"));return;}
 Folder=FPaths::ProjectSavedDir()/TEXT("PveOpticalProof");if(IFileManager::Get().DirectoryExists(*Folder)){End(3,TEXT("fresh evidence required"));return;}IFileManager::Get().MakeDirectory(*Folder,true);
}
void APveOpticalGameMode::End(int32 Code,const TCHAR* Why){if(bStopped)return;bStopped=true;
 if(auto* W=ActualWind(GetWorld())){FDynamicWindParameters P;P.WindSpeed=0;P.WindAmplitude=0;W->UpdateWindParameters(P);}
 if(Specimen&&Specimen->IsRegistered())Specimen->UnregisterComponent();
 if(PriorMode>=0)if(auto* M=IConsoleManager::Get().FindConsoleVariable(TEXT("DynamicWind.Mode")))M->SetWithCurrentPriority(PriorMode);
 for(const auto& Item:Textures)if(auto* T=Item.Get())T->SetForceMipLevelsToBeResident(0.f);
 UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_END code=%d reason=%s prior_mode=%d restored_mode=%d release=0"),Code,Why,PriorMode,CVar(TEXT("DynamicWind.Mode")));FPlatformMisc::RequestExitWithStatus(false,uint8(Code));
}
// Real engine preview-derived-data bake after actual assembly dependencies
// are ready. Never write authoring state, fabricate bone values or save assets.
int32 APveOpticalGameMode::PrepareSource(){
 if(!SourceMesh){
  SourceMesh=LoadObject<USkeletalMesh>(nullptr,Package);
  if(!SourceMesh||SourceMesh->GetPathName()!=Package)return -1;
 }
 const double Now=FPlatformTime::Seconds();
 if(Now-Started>300.)return -1;
 if(SourceMesh->IsCompiling()||!SourceMesh->HasCachedNaniteAssemblyReferences()||SourceMesh->HasAnyDependenciesCompiling())return 0;
 auto* Meta=const_cast<UDynamicWindSkeletalData*>(SourceMesh->GetAssetUserData<UDynamicWindSkeletalData>());
 if(!Meta||Meta->GetOuter()!=SourceMesh.Get()||!Meta->bIsEnabled||Meta->SimulationGroups.Num()!=3||SourceMesh->GetRefSkeleton().GetRawBoneNum()!=1564)return -1;
 if(!Meta->IsCompiling()&&Meta->MeshBoneData.Num()==1564){
  UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_BAKE_READY actual_data=%d requests=%d assembly_cached=1 dependency_compiling=0"),Meta->MeshBoneData.Num(),BakeRequests);
  return 1;
 }
 if(!Meta->IsCompiling()&&BakeRequests<2&&(LastBakeAt<0.||Now-LastBakeAt>5.)){
  ++BakeRequests;LastBakeAt=Now;
  // This is the exported native DynamicWind owner used from PostLoad.
  // It caches actual assembly geometry and reference skeleton, not fake data.
  Meta->RegenerateMeshBoneDataIfNeeded();
  UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_BAKE_REQUEST request=%d assembly_cached=1 actual_data=%d compiling=%d"),BakeRequests,Meta->MeshBoneData.Num(),int32(Meta->IsCompiling()));
 }
 if(LastBakeLog<0.||Now-LastBakeLog>5.){
  LastBakeLog=Now;
  UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_BAKE_WAIT requests=%d actual_data=%d compiling=%d manager_assets=%d"),BakeRequests,Meta->MeshBoneData.Num(),int32(Meta->IsCompiling()),FAssetCompilingManager::Get().GetNumRemainingAssets());
 }
 if(!Meta->IsCompiling()&&BakeRequests==2&&Now-LastBakeAt>15.)return -1;
 return 0;
}
bool APveOpticalGameMode::Setup(APlayerController& PC){
 const auto Reject=[](const TCHAR* Why){UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_REJECT clause=%s"),Why);return false;};
 auto* W=GetWorld();auto* VC=W->GetGameViewport();FVector2D Size;VC->GetViewportSize(Size);if(!PC.IsLocalController()||Size.X!=Width||Size.Y!=Height||CVar(TEXT("r.Nanite.AllowVoxels"))!=1||CVar(TEXT("r.Nanite.AllowAssemblies"))!=1||!ActualWind(W))return Reject(TEXT("viewport_or_wind_owner"));
 if(!SourceMesh||SourceMesh->GetPathName()!=Package)return Reject(TEXT("source_path"));
 const auto* Data=SourceMesh->GetResourceForRendering();const auto* Meta=SourceMesh->GetAssetUserData<UDynamicWindSkeletalData>();UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_ADMISSION loaded=1 compiling=%d native_data=%d nanite=%d metadata=%d groups=%d bones=%d wind_data=%d"),int32(SourceMesh->IsCompiling()),int32(Data!=nullptr),int32(Data&&Data->HasValidNaniteData()),int32(Meta!=nullptr),Meta?Meta->SimulationGroups.Num():0,SourceMesh->GetRefSkeleton().GetRawBoneNum(),Meta?Meta->MeshBoneData.Num():0);UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_DETAIL nanite_ptr=%d wind_compiling=%d enabled=%d skeleton=%d"),int32(Data&&Data->NaniteResourcesPtr),int32(Meta&&Meta->IsCompiling()),int32(Meta&&Meta->bIsEnabled),int32(SourceMesh->GetSkeleton()!=nullptr));
 if(SourceMesh->IsCompiling()||!Data||!Data->HasValidNaniteData()||!Data->NaniteResourcesPtr||!Meta||Meta->IsCompiling()||!Meta->bIsEnabled||Meta->SimulationGroups.Num()!=3||!SourceMesh->GetSkeleton())return Reject(TEXT("native_mesh_or_metadata_readiness"));
 const auto& Ref=SourceMesh->GetRefSkeleton();const int32 N=Ref.GetRawBoneNum();if(N!=1564||Meta->MeshBoneData.Num()!=N)return Reject(TEXT("exact_bone_count"));
 int32 TrunkGroup=INDEX_NONE;for(int32 G=0;G<3;++G)if(Meta->SimulationGroups[G].bIsTrunkGroup){if(TrunkGroup!=INDEX_NONE)return Reject(TEXT("multiple_trunk_groups"));TrunkGroup=G;}if(TrunkGroup==INDEX_NONE)return Reject(TEXT("no_trunk_group"));
 // UE5.9 CalculateExtendedBounds uses built Nanite bounds for assemblies,
 // then applies authored positive/negative extensions. Do not equate the
 // earlier unloaded asset box to the actual post-cache assembly envelope.
 const FBox Imported=SourceMesh->GetImportedBounds().GetBox(),Extended=SourceMesh->GetBounds().GetBox();
 const FVector Negative=SourceMesh->GetNegativeBoundsExtension(),Positive=SourceMesh->GetPositiveBoundsExtension();
 const auto& NaniteAssemblyBounds=Data->NaniteResourcesPtr->MeshBounds;
 const FVector Centre(NaniteAssemblyBounds.Origin),Half(NaniteAssemblyBounds.BoxExtent);
 const FBox B(Centre-Half,Centre+Half);
 const FBox RecordedBefore(Imported.Min-Negative,Imported.Max+Positive),ExpectedAfter(B.Min-Negative,B.Max+Positive);
 const FVector Ext=Extended.GetSize(),Prior=RecordedBefore.GetSize();
 const auto BoxLog=[](const TCHAR* Kind,const FBox& Box){UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_BOUND_SOURCE kind=%s min=%.6f,%.6f,%.6f max=%.6f,%.6f,%.6f"),Kind,Box.Min.X,Box.Min.Y,Box.Min.Z,Box.Max.X,Box.Max.Y,Box.Max.Z);};
 BoxLog(TEXT("imported"),Imported);BoxLog(TEXT("nanite"),B);BoxLog(TEXT("extended"),Extended);
 UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_BOUND_EXTENSION negative=%.6f,%.6f,%.6f positive=%.6f,%.6f,%.6f assembly=%d"),Negative.X,Negative.Y,Negative.Z,Positive.X,Positive.Y,Positive.Z,int32(SourceMesh->IsNaniteAssembly()));
 UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_BOUNDS x_cm=%.6f y_cm=%.6f z_cm=%.6f min_z_cm=%.6f trunk_group=%d"),Ext.X,Ext.Y,Ext.Z,Extended.Min.Z,TrunkGroup);
 // Preserve both independently observed boxes at the original 0.2 cm tolerance.
 // Verify the installed engine equation to tighter 0.01 cm precision.
 const bool PriorExact=Prior.Equals(FVector(800.173920,774.424530,1139.044506),.2)&&FMath::Abs(RecordedBefore.Min.Z+1.769482)<.2;
 const bool ExtendedExact=Ext.Equals(FVector(949.954224,894.614136,1216.997925),.2)&&FMath::Abs(Extended.Min.Z+1.769531)<.2;
 if(!SourceMesh->IsNaniteAssembly()||!Imported.IsValid||!B.IsValid||!Extended.IsValid||!PriorExact||!ExtendedExact||!ExpectedAfter.Min.Equals(Extended.Min,.01)||!ExpectedAfter.Max.Equals(Extended.Max,.01))return Reject(TEXT("native_scale_bounds_provenance"));
 // Seat from the actual built geometry envelope, not its culling extension.
 NativePose=FTransform(FVector(0,0,-B.Min.Z));Root=NativePose.TransformPosition(FVector(0,0,B.Min.Z));
 if(!NativePose.GetScale3D().Equals(FVector::OneVector,1.e-8)||FMath::Abs(Root.Z)>.01||FMath::Abs(B.Min.Z+1.769482)>.2)return Reject(TEXT("native_scale_bounds_seating"));
 TArray<FTransform> Global;Global.SetNum(N);TArray<int32> Parents,Groups,Top,BoneChildCounts;Parents.SetNum(N);Groups.SetNum(N);Top.Init(INDEX_NONE,N);BoneChildCounts.Init(0,N);
 const auto& Local=Ref.GetRawRefBonePose();int32 TrunkBone=INDEX_NONE;int32 GroupCounts[4]={0,0,0,0};double LowestTrunk=1.e20,HighestTrunk=-1.e20;double TrunkDistance=1.e20;
 for(int32 I=0;I<N;++I){const int32 P=Ref.GetRawParentIndex(I);if(P>=I||P<INDEX_NONE){UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_BONE_REJECT bone=%d parent=%d"),I,P);return Reject(TEXT("invalid_parent"));}Parents[I]=P;Groups[I]=Meta->GetBoneSimulationGroupIndex(I);if(Groups[I]<INDEX_NONE||Groups[I]>=3){UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_BONE_REJECT bone=%d group=%d"),I,Groups[I]);return Reject(TEXT("invalid_group"));}++GroupCounts[Groups[I]+1];if(P>=0)++BoneChildCounts[P];
  Global[I]=P>=0?Local[I]*Global[P]:Local[I];if(!Global[I].IsValid()){UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_BONE_REJECT bone=%d"),I);return Reject(TEXT("invalid_reference_pose"));}const auto V=NativePose.TransformPosition(Global[I].GetLocation());
  if(Groups[I]==TrunkGroup){LowestTrunk=FMath::Min(LowestTrunk,V.Z);HighestTrunk=FMath::Max(HighestTrunk,V.Z);const double D=FMath::Abs(V.Z-100.)+.5*FVector2D(V.X,V.Y).Size();if(V.Z>=30.&&V.Z<=200.&&D<TrunkDistance){TrunkDistance=D;TrunkBone=I;}}
  else if(Groups[I]>=0&&P>=0){if(Groups[P]==TrunkGroup)Top[I]=I;else Top[I]=Top[P];}
 }
 UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_GROUPS ungrouped=%d group0=%d group1=%d group2=%d trunk_bone=%d lowest_trunk_cm=%.6f highest_trunk_cm=%.6f"),GroupCounts[0],GroupCounts[1],GroupCounts[2],GroupCounts[3],TrunkBone,LowestTrunk,HighestTrunk);
 if(TrunkBone==INDEX_NONE)return Reject(TEXT("trunk_anchor_30_to_200_cm"));Trunk=NativePose.TransformPosition(Global[TrunkBone].GetLocation());int32 BranchParents=0;for(int32 C:BoneChildCounts)BranchParents+=C>1;if(BranchParents!=401){UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_TOPOLOGY branch_parents=%d"),BranchParents);return Reject(TEXT("branch_parent_count"));}
 struct FBranch{int32 Base=INDEX_NONE,Tip=INDEX_NONE;double Reach=0.;};TMap<int32,FBranch> Branches;int32 Descendants=0,WoodCandidates=0,ReachCandidates=0;double MaximumReach=0.,MaximumLength=0.,MaximumWoodArea=0.;
 for(int32 I=0;I<N;++I){const int32 Base=Top[I];if(Base<0||Parents[Base]<0||Groups[I]==TrunkGroup)continue;const auto& Bone=Meta->MeshBoneData[I];++Descendants;MaximumLength=FMath::Max(MaximumLength,double(Bone.LengthInMeters));MaximumWoodArea=FMath::Max(MaximumWoodArea,double(Bone.PhysicalArea-Bone.LeafArea));
  // A woody structural bone, not a leaf-only terminal; actual authored material
  // area/length is required and no synthetic skeleton is ever substituted.
  if(!(Bone.LengthInMeters>.08f&&Bone.PhysicalArea>0.f&&Bone.LeafArea<Bone.PhysicalArea*.8f))continue;
  ++WoodCandidates;const double D=FVector::Dist(Global[I].GetLocation(),Global[Base].GetLocation());MaximumReach=FMath::Max(MaximumReach,D);if(D<65.)continue;++ReachCandidates;auto& R=Branches.FindOrAdd(Base);if(D>R.Reach)R={Base,I,D};}
 UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_WOOD_CANDIDATES descendants=%d woody_bones=%d reach_qualified=%d distinct_branches=%d max_reach_cm=%.6f max_length_m=%.6f max_wood_area=%.6f"),Descendants,WoodCandidates,ReachCandidates,Branches.Num(),MaximumReach,MaximumLength,MaximumWoodArea);
 FBranch A,Other;double Score=0.;for(const auto& AP:Branches)for(const auto& BP:Branches){const auto& X=AP.Value;const auto& Y=BP.Value;if(X.Base>=Y.Base||X.Tip<0||Y.Tip<0)continue;
  const auto DX=Global[X.Tip].GetLocation()-Global[X.Base].GetLocation(),DY=Global[Y.Tip].GetLocation()-Global[Y.Base].GetLocation();if(FVector::DotProduct(DX.GetSafeNormal(),DY.GetSafeNormal())>.25)continue;
  const double D=FVector2D(Global[X.Tip].GetLocation()-Global[Y.Tip].GetLocation()).Size();if(D<150.)continue;const double R=D+X.Reach+Y.Reach;if(R>Score){Score=R;A=X;Other=Y;}}
 if(A.Tip<0||Other.Tip<0)return Reject(TEXT("two_independent_woody_branches"));const auto Pos=[&](int32 K){return NativePose.TransformPosition(Global[K].GetLocation());};AParent=Pos(A.Base);ATip=Pos(A.Tip);BParent=Pos(Other.Base);BTip=Pos(Other.Tip);const FVector Delta=ATip-BTip;ViewDirection=FVector(-Delta.Y,Delta.X,0).GetSafeNormal();if(ViewDirection.IsNearlyZero())return Reject(TEXT("branch_view_direction"));
 UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_GRAPH source=%s bones=%d branch_parents=%d groups=3 trunk_group=%d trunk_bone=%d a_base=%d a_tip=%d b_base=%d b_tip=%d distinct_subtrees=1 native_scale=1 height_cm=%.6f root_cm=%.6f"),Package,N,BranchParents,TrunkGroup,TrunkBone,A.Base,A.Tip,Other.Base,Other.Tip,B.GetSize().Z,Root.Z);
 for(const auto& Bn:{A,Other}){const auto& Bone=Meta->MeshBoneData[Bn.Tip];UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_BRANCH base=%d parent=%d parent_group=%d tip=%d tip_group=%d reach_cm=%.6f length_m=%.6f physical_area=%.6f leaf_area=%.6f actual_reference_hierarchy=1"),Bn.Base,Parents[Bn.Base],Groups[Parents[Bn.Base]],Bn.Tip,Groups[Bn.Tip],Bn.Reach,Bone.LengthInMeters,Bone.PhysicalArea,Bone.LeafArea);}
 for(const auto& S:SourceMesh->GetMaterials()){auto* M=S.MaterialInterface.Get();if(!M)return Reject(TEXT("post_graph_stage_2"));TArray<UTexture*> Used;M->GetUsedTextures(Used);for(auto* U:Used)if(auto* T=Cast<UTexture2D>(U))Textures.AddUnique(T);UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_MATERIAL path=%s"),*M->GetPathName());}if(SourceMesh->GetMaterials().Num()!=3||Textures.IsEmpty())return Reject(TEXT("post_graph_stage_2"));
 for(const auto& Item:Textures)if(auto* T=Item.Get())T->SetForceMipLevelsToBeResident(600.f);
 auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("DynamicWind.Mode"));if(!Mode)return Reject(TEXT("post_graph_stage_4"));PriorMode=Mode->GetInt();Mode->SetWithCurrentPriority(0);if(Mode->GetInt()!=0)return Reject(TEXT("post_graph_stage_4"));
 auto* Type=LoadClass<UTransformProviderData>(nullptr,TEXT("/Script/DynamicWind.DynamicWindData"));if(!Type)return Reject(TEXT("post_graph_stage_5"));Provider=NewObject<UTransformProviderData>(W,Type,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Provider||!Provider->IsEnabled()||!Provider->IsGpuOnly()||!Provider->UsesSkeletonBatching()||Provider->GetUniqueAnimationCount(SourceMesh)!=8)return Reject(TEXT("post_graph_stage_5"));
 auto* SpecimenActor=W->SpawnActor<AActor>();if(!SpecimenActor)return Reject(TEXT("post_graph_stage_6"));Specimen=NewObject<UInstancedSkinnedMeshComponent>(SpecimenActor);SpecimenActor->AddInstanceComponent(Specimen);SpecimenActor->SetRootComponent(Specimen);Specimen->SetMobility(EComponentMobility::Movable);Specimen->SetSkinnedAssetAndUpdate(SourceMesh);Specimen->SetTransformProvider(Provider);Specimen->SetCollisionEnabled(ECollisionEnabled::NoCollision);Specimen->SetCanEverAffectNavigation(false);Specimen->SetCastShadow(true);Specimen->SetEvaluateWorldPositionOffset(true);Specimen->SetCullDistances(0,0);
 TArray<FTransform> Poses={NativePose};TArray<int32> Anim={0};const auto Ids=Specimen->AddInstances(Poses,Anim,true,false);Specimen->RegisterComponent();FTransform Read; if(Ids.Num()!=1||Specimen->GetInstanceCount()!=1||!Specimen->IsRegistered()||Specimen->GetTransformProvider()!=Provider||!Specimen->GetInstanceTransform(Ids[0],Read,false)||!Read.Equals(NativePose,.001))return Reject(TEXT("post_graph_stage_7"));
 W->SendAllEndOfFrameUpdates();FlushRenderingCommands();const auto* Proxy=Specimen->GetSceneProxy();if(!Proxy)return Reject(TEXT("post_graph_stage_8"));bool Nanite=false;ENQUEUE_RENDER_COMMAND(PveActualProxy)([Proxy,&Nanite](FRHICommandListImmediate&){Nanite=Proxy->IsNaniteMesh();});FlushRenderingCommands();if(!Nanite)return Reject(TEXT("post_graph_stage_8"));
 UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_PROXY native_nanite=1 voxel=1 assemblies=1 actual_gpu_provider=1 provider_id=%u instance_count=1 mode=0 poses=8 root_seated=1"),Provider->GetUniqueID());
 auto* Sun=W->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-24,132,0));auto* Sky=W->SpawnActor<ASkyLight>();auto* Air=W->SpawnActor<ASkyAtmosphere>();auto* Ground=W->SpawnActor<AStaticMeshActor>(FVector(0,0,-.5),FRotator::ZeroRotator);auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));auto* Neutral=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));if(!Sun||!Sky||!Air||!Ground||!Plane||!Neutral)return Reject(TEXT("post_graph_stage_10"));auto* Key=Cast<UDirectionalLightComponent>(Sun->GetLightComponent());if(!Key)return Reject(TEXT("post_graph_stage_10"));Key->SetMobility(EComponentMobility::Movable);Key->SetIntensity(8.f);Key->SetUseTemperature(true);Key->SetTemperature(4900.f);Key->SetAtmosphereSunLight(true);auto* Fill=Sky->GetLightComponent();Fill->SetMobility(EComponentMobility::Movable);Fill->SetIntensity(1.f);Fill->SetRealTimeCaptureEnabled(true);auto* Floor=Ground->GetStaticMeshComponent();Floor->SetMobility(EComponentMobility::Movable);Floor->SetStaticMesh(Plane);Floor->SetMaterial(0,Neutral);Ground->SetActorScale3D(FVector(100,100,1));
 Camera=W->SpawnActor<ACameraActor>();if(!Camera)return Reject(TEXT("post_graph_stage_11"));auto* Lens=Camera->GetCameraComponent();Lens->SetAspectRatio(1.6f);Lens->SetConstraintAspectRatio(false);Lens->PostProcessSettings.bOverride_AutoExposureMinBrightness=true;Lens->PostProcessSettings.AutoExposureMinBrightness=0.f;Lens->PostProcessSettings.bOverride_AutoExposureMaxBrightness=true;Lens->PostProcessSettings.AutoExposureMaxBrightness=0.f;Lens->PostProcessSettings.bOverride_AutoExposureBias=true;Lens->PostProcessSettings.AutoExposureBias=.5f;Lens->PostProcessSettings.bOverride_MotionBlurAmount=true;Lens->PostProcessSettings.MotionBlurAmount=0.f;PC.SetViewTarget(Camera);PC.SetIgnoreMoveInput(true);PC.SetIgnoreLookInput(true);PC.bShowMouseCursor=false;
 return SetView(PC);
}
bool APveOpticalGameMode::SetView(APlayerController& PC){const FVector Target=View==0?FVector(0,0,570.):View==1?(AParent+ATip)*.5:(BParent+BTip)*.5;const double Span=View==0?1500.:View==1?FVector::Dist(AParent,ATip)*2.+120.:FVector::Dist(BParent,BTip)*2.+120.;const double FOV=View==0?50.:32.;const double D=FMath::Max(View==0?2200.:600.,Span/(2.*FMath::Tan(FMath::DegreesToRadians(FOV*.5))));Eye=Target+ViewDirection*D;Aim=(Target-Eye).Rotation();Camera->SetActorLocationAndRotation(Eye,Aim);Camera->GetCameraComponent()->SetFieldOfView(float(FOV));PC.SetViewTarget(Camera);return SetWind();}
bool APveOpticalGameMode::SetWind(){auto* W=ActualWind(GetWorld());if(!W)return false;const bool Breeze=Arm%2==1;const FVector V=Breeze?FVector(3,1,0):FVector::ZeroVector;FDynamicWindParameters P;P.WindDirection=Breeze?V.GetSafeNormal():FVector::ForwardVector;P.WindSpeed=float(V.Size());P.WindAmplitude=Breeze?1.f:0.f;W->UpdateWindParameters(P);UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_WIND view=%d arm=%d requested_world_mps=%.6f,%.6f actual_submitted_speed=%.6f amplitude=%.1f"),View,Arm,V.X,V.Y,P.WindSpeed,P.WindAmplitude);NextAt=GetWorld()->GetTimeSeconds()+3.;Stable=0;LastFrame=0;return true;}
bool APveOpticalGameMode::PollReady(){if(LastFrame==GFrameCounter)return false;const bool Consecutive=LastFrame&&LastFrame+1==GFrameCounter;LastFrame=GFrameCounter;const auto* Data=SourceMesh->GetResourceForRendering();const auto* R=Data?Data->NaniteResourcesPtr.Get():nullptr;if(!R||!GShaderCompilingManager||GShaderCompilingManager->GetNumRemainingJobs()||GShaderCompilingManager->IsCompiling()||FAssetCompilingManager::Get().GetNumRemainingAssets()){Stable=0;return false;}for(const auto& Item:Textures){auto* T=Item.Get();if(!T||T->IsCompiling()||T->IsDefaultTexture()||!T->IsFullyStreamedIn()||T->GetNumResidentMips()<=0){Stable=0;return false;}}
 bool Ready=false;uint32 Clusters=0,Total=0,RootPages=0;ENQUEUE_RENDER_COMMAND(PveActualResidency)([R,&Ready,&Clusters,&Total,&RootPages](FRHICommandListImmediate&){if(!Nanite::GStreamingManager.IsInitialized()||Nanite::GStreamingManager.IsAsyncUpdateInProgress())return;Clusters=R->NumResidentClusters;Total=R->NumClusters;RootPages=R->NumRootPages;Ready=Total>0&&Clusters>=FMath::Min(Total,FMath::Max(32u,RootPages*16u));});FlushRenderingCommands();auto* W=ActualWind(GetWorld());const float Blend=W?W->GetBlendedWindAmplitude():-1.f;if(!Ready||Blend<0||FMath::Abs(Blend-((Arm%2)?1.f:0.f))>.05f){Stable=0;return false;}Stable=Consecutive?Stable+1:1;if(Stable<8)return false;UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_READY view=%d arm=%d sample=%d shaders=0 assets=0 textures=%d resident_clusters=%u total_clusters=%u root_pages=%u blended_amplitude=%.6f settled=1"),View,Arm,Sample,Textures.Num(),Clusters,Total,RootPages,Blend);return true;}
bool APveOpticalGameMode::Capture(APlayerController& PC){FVector ActualEye;FRotator ActualAim;PC.GetPlayerViewPoint(ActualEye,ActualAim);if(PC.GetViewTarget()!=Camera||!ActualEye.Equals(Eye,.1)||!ActualAim.Equals(Aim,.01))return false;FVector2D Size;GetWorld()->GetGameViewport()->GetViewportSize(Size);if(Size.X!=Width||Size.Y!=Height)return false;
 const FVector Points[]={Root,Trunk,AParent,ATip,BParent,BTip};for(int32 I=0;I<6;++I){if((View==1&&(I<2||I>3))||(View==2&&I<4))continue;FVector2D P;if(!PC.ProjectWorldLocationToScreen(Points[I],P)||P.X<40||P.X>Width-40||P.Y<40||P.Y>Height-40)return false;UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_MARK view=%d arm=%d sample=%d marker=%d x_px=%.4f y_px=%.4f reference_bone_projection=1 actual_deformed_coordinate=0"),View,Arm,Sample,I,P.X,P.Y);}
 Pending=Folder/FString::Printf(TEXT("view%d-arm%d-frame%d.png"),View,Arm,Sample);if(IFileManager::Get().FileExists(*Pending)||FScreenshotRequest::IsScreenshotRequested())return false;CaptureFrame=GFrameCounter;UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_FRAME view=%d arm=%d sample=%d frame=%llu size=%d,%d eye=%.6f,%.6f,%.6f aim=%.6f,%.6f,%.6f fov=%.3f normal_shadows=1"),View,Arm,Sample,CaptureFrame,Width,Height,ActualEye.X,ActualEye.Y,ActualEye.Z,ActualAim.Pitch,ActualAim.Yaw,ActualAim.Roll,Camera->GetCameraComponent()->FieldOfView);FScreenshotRequest::RequestScreenshot(Pending,false,false,false,FIntRect(),true);bPending=true;return true;}
bool APveOpticalGameMode::Validate(){FImage Img;if(!FImageUtils::LoadImage(*Pending,Img)||Img.SizeX!=Width||Img.SizeY!=Height)return false;Img.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);uint8 Low=255,High=0;uint64 Visible=0;for(const FColor& P:Img.AsBGRA8()){const uint8 V=FMath::Max3(P.R,P.G,P.B);Low=FMath::Min(Low,V);High=FMath::Max(High,V);Visible+=V>10?1:0;}UE_LOG(LogTemp,Display,TEXT("PVE_OPTICAL_IMAGE view=%d arm=%d sample=%d completion_frame=%llu min=%u max=%u visible=%llu"),View,Arm,Sample,GFrameCounter,uint32(Low),uint32(High),Visible);return High-Low>20&&Visible>uint64(Width*Height/100);}
void APveOpticalGameMode::Tick(float Dt){Super::Tick(Dt);if(bStopped)return;if(FPlatformTime::Seconds()-Started>660.){End(4,TEXT("bounded native proof timeout"));return;}auto* PC=GetWorld()->GetFirstPlayerController();if(!PC||!GetWorld()->GetGameViewport())return;if(!bReady){if(FPlatformTime::Seconds()-Started<3.)return;const int32 SourceReady=PrepareSource();if(SourceReady<0){End(10,TEXT("actual DynamicWind derived bake unavailable"));return;}if(SourceReady==0)return;if(FParse::Param(FCommandLine::Get(),TEXT("PveWoodCrossSectionAudit"))){FString Error;if(!WritePveWoodCrossSectionAudit(*SourceMesh,Folder,Error)){End(11,*Error);return;}End(0,TEXT("actual source wood triangles pending cross-section audit"));return;}if(!Setup(*PC)){End(5,TEXT("exact installed sample/proxy/branch admission"));return;}bReady=true;return;}if(bPending){if(FScreenshotRequest::IsScreenshotRequested()||GFrameCounter<=CaptureFrame||!IFileManager::Get().FileExists(*Pending))return;if(!Validate()){End(6,TEXT("actual raster unavailable"));return;}bPending=false;if(++Sample>=3){Sample=0;if(++Arm>=4){Arm=0;if(++View>=3){End(0,TEXT("actual raster pending manual wood qualification"));return;}if(!SetView(*PC)){End(7,TEXT("branch view admission"));return;}}else if(!SetWind()){End(8,TEXT("world wind admission"));return;}}else{NextAt=GetWorld()->GetTimeSeconds()+.65;Stable=0;}return;}if(GetWorld()->GetTimeSeconds()>=NextAt&&PollReady()&&!Capture(*PC))End(9,TEXT("fixed native camera/source projection unavailable"));}
