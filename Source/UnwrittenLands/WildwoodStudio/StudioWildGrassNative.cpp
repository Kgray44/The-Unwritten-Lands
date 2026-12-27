#include "StudioWildGrassNative.h"
#include "StudioHanamiPreview02Native.h"
#include "HanamiWildGrassPlan.h"
#include "HanamiArtFarGrassStock.h"
#include "VendorGrassTallSources.h"
#include "VendorGrassDenseSources.h"
#include "VendorGrassWideLowSources.h"
#include "StudioLowSwardSourceReadback.h"
#include "PNConnectedBladeSources.h"
#include "PNBroadRosetteSources.h"
#include "StudioHanamiPreview02Native.h"
#include "StudioPNConnectedBladeWind.h"
#include "StudioClovirenInteractionLease.h"
#include "Async/Async.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include "Misc/SecureHash.h"
#include "HAL/PlatformTime.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif
namespace WildwoodStudio{
namespace W=HanamiWildGrass;namespace HG=HanamiArtFarGrass;namespace PN=PNMeadowConnectedBlade;namespace BR=HanamiPNBroadRosette;namespace A=ForestArt;namespace G=Ecology::AuthoredGrassFamily;
namespace{
bool Exact(const FString& Path,const TCHAR* Expected){TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;return FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num()).ToString().Equals(Expected,ESearchCase::IgnoreCase);}
FTransform Pose(const G::Seat& S){const FVector N(S.NX,S.NY,S.NZ),D(std::cos(S.Yaw),std::sin(S.Yaw),0.);return FTransform(FRotationMatrix::MakeFromXZ((D-FVector::DotProduct(D,N)*N).GetSafeNormal(),N).ToQuat(),FVector(S.X*100.,S.Y*100.,S.Z*100.),FVector::OneVector);}
struct FResident{TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Groups;W::Plan Plan;unsigned PrimaryUnits=0;bool Near=false,Far=false;};
struct FPlanned{FIntPoint Key=FIntPoint::ZeroValue;W::Plan Plan;bool Near=false;uint64 Revision=0;bool Valid=true,Far=false;unsigned MissingNearHalo=0,FineAnchors=0,FineUnits=0;BR::Result PatchPolicy;bool PatchEcotone=false;};
void Destroy(AActor& Owner,FResident& Row){for(auto& Weak:Row.Groups)if(auto* G0=Weak.Get()){G0->ClearInstances();G0->UnregisterComponent();Owner.RemoveInstanceComponent(G0);G0->DestroyComponent();}Row.Groups.Reset();}
unsigned Distance(FIntPoint L,FIntPoint R){return unsigned(FMath::Max(FMath::Abs(L.X-R.X),FMath::Abs(L.Y-R.Y)));}
}
struct FStudioWildGrass::FState{
 std::vector<W::Source> Sources,TallSources;std::vector<PN::Source> PNSources;TArray<TStrongObjectPtr<UStaticMesh>> Meshes;TArray<TStrongObjectPtr<UMaterialInterface>> PNMaterials;FStudioPNConnectedBladeWind PNWind;
 unsigned PrimaryCount()const{return unsigned(TallSources.size());}
 unsigned BroadStart()const{return PrimaryCount()+unsigned(PNSources.size());}
 bool IsBroad(unsigned V)const{return BroadRosettes&&V>=BroadStart();}
 UMaterialInterface* MaterialFor(unsigned V)const{return V<PrimaryCount()?Material.Get():PNMaterials.IsValidIndex(int32(V-PrimaryCount()))?PNMaterials[int32(V-PrimaryCount())].Get():nullptr;}
 TStrongObjectPtr<UMaterialInstanceDynamic> Material;FStudioClovirenInteractionLease Interaction;
 TMap<FIntPoint,std::vector<A::Placement>> Near,Canopy;TMap<FIntPoint,FResident> Tiles;TSet<FIntPoint> Dirty,FarRejected;
 TFuture<FPlanned> Job;TOptional<FPlanned> Pending;
 FIntPoint JobKey=FIntPoint::ZeroValue,FarFocus=FIntPoint(999,999);bool JobNear=false,JobFar=false,Invalid=false,Failed=false,SettledPrefix=false,ConnectedInfill=false,HighOpenArea=false,FarGrass=false,LowSward=false,TallOpenStock=false,FineEcotone=false,BroadRosettes=false,WideLow=false,PatchEcotone=false;
 unsigned SeatIndex=0,RootIndex=0;uint64 Revision=1;
 double MaxBuried=0.,MinAbove=100.,NextReport=0.,NextStep=0.,NextFarSchedule=0.,NextPrimaryBudgetRetire=0.;uint64 ActualRays=0;
 void Drain(){if(Job.IsValid()){Job.Wait();Job.Reset();}}
 ~FState(){Drain();}
 void Invalidate(FIntPoint K){if((Job.IsValid()&&Distance(JobKey,K)<=1)||(Pending.IsSet()&&Distance(Pending->Key,K)<=1))Invalid=true;++Revision;}
};
FStudioWildGrass::FStudioWildGrass()=default;FStudioWildGrass::~FStudioWildGrass()=default;
bool FStudioWildGrass::Begin(AActor& Owner,bool ExplicitArt){
 if(!ExplicitArt)return true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!Owner.HasAuthority()||!FParse::Param(FCommandLine::Get(),TEXT("unattended"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))return false;
 FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||(!HanamiPreview02ArtSurfaceRiparianScope()&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-ArtOverhaul-"))))return false;
 using namespace VendorGrassTallApproved;
 if(SealCount!=20||!Exact(Dir/TEXT("StudioVendorGrassTallTrialReceipt.json"),ReceiptSHA1))return false;
 for(unsigned I=0;I<SealCount;++I)if(!Seals[I].File||!FString(Seals[I].File).StartsWith(TEXT("Content/NaniteFoliageGrass/"))||!Exact(FPaths::ProjectDir()/Seals[I].File,Seals[I].SHA1))return false;
 auto Data=Sources();if(Data.size()!=6)return false;auto Next=MakeUnique<FState>();Next->SettledPrefix=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassSettledPrefix"));UMaterialInterface* Original=nullptr;
 for(const auto& S:Data){auto* Art=LoadObject<UStaticMesh>(nullptr,S.Native.Mesh);W::Source Src{S.Native.Data,S.Emergence,S.Native.FallbackTriangles};
  if(Art&&Art->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Art);TArray<UStaticMesh*> Work={Art};FStaticMeshCompilingManager::Get().FinishCompilation(Work);}
  if(!W::Valid(Src)||!Art||Art->GetPathName()!=S.Native.Mesh||Art->IsCompiling()||!Art->HasValidRenderData(true)||Art->bAllowCPUAccess||!Art->IsNaniteEnabled()||unsigned(Art->GetNumTriangles(0))!=Src.Fallback||Art->GetStaticMaterials().Num()!=1||!Art->GetMaterial(0)||Art->GetMaterial(0)->GetPathName()!=S.Native.Material||!Art->GetBoundingBox().GetSize().Equals(FVector(Src.Data.NativeWidthM*100.,Src.Data.NativeDepthM*100.,Src.Data.NativeHeightM*100.),.1))return false;
  if(Original&&Original!=Art->GetMaterial(0))return false;Original=Art->GetMaterial(0);Next->Meshes.Emplace(Art);Next->Sources.push_back(MoveTemp(Src));
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_SOURCE mesh=%s height_m=%.6f roots=%u source_tri=%u actual_fallback_tri=%u original_material=%s native_scale=1 source_readback=1"),S.Native.Mesh,S.Native.Data.NativeHeightM,unsigned(S.Native.Data.Roots.size()),S.Native.Data.NativeTriangles,S.Native.FallbackTriangles,*Original->GetPathName());
 }
 Next->LowSward=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassLowSward"));
 Next->TallOpenStock=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassTallOpenStock"));
 if(Next->TallOpenStock&&(!Next->LowSward||!(HanamiPreview02ArtSurfaceRiparianScope()||FPaths::GetCleanFilename(Dir).EndsWith(TEXT("-Outer-HAT-r01"),ESearchCase::CaseSensitive)||(FPaths::GetCleanFilename(Dir).EndsWith(TEXT("-Outer-HST-r01"),ESearchCase::CaseSensitive)||(FPaths::GetCleanFilename(Dir).EndsWith(TEXT("-Outer-HST-Soil-r01"),ESearchCase::CaseSensitive)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ForestSoilMicrorelief")))))))return false;

 if(Next->LowSward){
  FString Value;if(FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiWildGrassLowSward="),Value)||(!HanamiPreview02ArtSurfaceRiparianScope()&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-LowSward-")))||!Next->SettledPrefix||!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassHighArea"))||!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPNConnectedInfill")))return false;
  if(VendorGrassDenseApproved::SealCount!=20||!Exact(Dir/TEXT("StudioVendorGrassDenseTrialReceipt.json"),VendorGrassDenseApproved::ReceiptSHA1))return false;
  for(unsigned J=0;J<VendorGrassDenseApproved::SealCount;++J){const auto& Seal=VendorGrassDenseApproved::Seals[J];if(!Seal.File||!Exact(FPaths::ProjectDir()/Seal.File,Seal.SHA1))return false;}
  const auto Lower=VendorGrassDenseApproved::Sources();if(Lower.size()!=6)return false;
  const TCHAR* Names[]={TEXT("SM_OptimizedShortGrass.SM_OptimizedShortGrass"),TEXT("SM_OptimizedShortGrass1.SM_OptimizedShortGrass1"),TEXT("SM_OptimizedShortMidGrass.SM_OptimizedShortMidGrass"),TEXT("SM_OptimizedMidGrass.SM_OptimizedMidGrass")};
  for(const auto* Name:Names){const auto It=std::find_if(Lower.begin(),Lower.end(),[&](const auto& S){return S.Mesh&&FString(S.Mesh).EndsWith(Name,ESearchCase::CaseSensitive);});if(It==Lower.end())return false;const auto& S=*It;
   auto* Art=LoadObject<UStaticMesh>(nullptr,S.Mesh);if(Art&&Art->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Art);TArray<UStaticMesh*> Work={Art};FStaticMeshCompilingManager::Get().FinishCompilation(Work);}
   if(!Art||Art->GetPathName()!=S.Mesh||Art->IsCompiling()||!Art->HasValidRenderData(true)||Art->bAllowCPUAccess||!Art->IsNaniteEnabled()||unsigned(Art->GetNumTriangles(0))!=S.FallbackTriangles||Art->GetStaticMaterials().Num()!=1||!Original||Art->GetMaterial(0)!=Original||Art->GetMaterial(0)->GetPathName()!=S.Material||!Art->GetBoundingBox().GetSize().Equals(FVector(S.Data.NativeWidthM*100.,S.Data.NativeDepthM*100.,S.Data.NativeHeightM*100.),.1))return false;
   W::Source Src{S.Data,{},S.FallbackTriangles,true};if(!W::ReadConnectedLowEmergence(*Art,Src))return false;
   Next->Meshes.Emplace(Art);Next->Sources.push_back(MoveTemp(Src));
   UE_LOG(LogTemp,Display,TEXT("STUDIO_LOW_SWARD_SOURCE mesh=%s height_m=%.6f roots=%u projection_m2=%.6f source_tri=%u fallback_tri=%u exact_connected_emergence=1 native_scale=1 optical=0"),S.Mesh,S.Data.NativeHeightM,unsigned(S.Data.Roots.size()),S.Data.ProjectedUnionM2,S.Data.NativeTriangles,S.FallbackTriangles);
  }
 }
 Next->WideLow=HanamiPreview02WideLowGrass();
 if(Next->WideLow){
  namespace WideApproval=VendorGrassWideLowApproved;
  if(!Next->LowSward||!Next->TallOpenStock||!WideApproval::Enabled||!WideApproval::NativeWindOpticalQualified||WideApproval::SealCount!=18||Next->Sources.size()!=10||!Exact(Dir/TEXT("StudioVendorGrassWideLowTrialReceipt.json"),WideApproval::ReceiptSHA1))return false;
  for(unsigned J=0;J<WideApproval::SealCount;++J){const auto& Z=WideApproval::Seals[J];if(!Z.File||!Exact(FPaths::ProjectDir()/Z.File,Z.SHA1))return false;}
  const auto Wide=WideApproval::Sources();if(Wide.size()!=2)return false;
  const TCHAR* Names[]={TEXT("SM_OptimizedShortGrass2.SM_OptimizedShortGrass2"),TEXT("SM_OptimizedShortMidGrass2.SM_OptimizedShortMidGrass2")};
  const unsigned References[]={6,8};
  for(unsigned J=0;J<2;++J){
   const auto& V=Wide[J];if(!V.Mesh||!FString(V.Mesh).EndsWith(Names[J],ESearchCase::CaseSensitive))return false;
   auto* Art=LoadObject<UStaticMesh>(nullptr,V.Mesh);
   if(Art&&Art->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Art);TArray<UStaticMesh*> Work={Art};FStaticMeshCompilingManager::Get().FinishCompilation(Work);}
   if(!Art||Art->GetPathName()!=V.Mesh||Art->IsCompiling()||!Art->HasValidRenderData(true)||Art->bAllowCPUAccess||!Art->IsNaniteEnabled()||unsigned(Art->GetNumTriangles(0))!=V.FallbackTriangles||Art->GetStaticMaterials().Num()!=1||!Original||Art->GetMaterial(0)!=Original||Art->GetMaterial(0)->GetPathName()!=V.Material||!Art->GetBoundingBox().GetSize().Equals(FVector(V.Data.NativeWidthM*100.,V.Data.NativeDepthM*100.,V.Data.NativeHeightM*100.),.1))return false;
   W::Source Src{V.Data,{},V.FallbackTriangles,true};const auto& Ref=Next->Sources[References[J]];
   Src.Data.Habitat=Ref.Data.Habitat;Src.Data.Use=Ref.Data.Use;
   if(!W::ReadConnectedLowEmergence(*Art,Src)||!W::WideLowSourceGain(Src,Ref))return false;
   UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WIDE_LOW_SOURCE mesh=%s height_m=%.6f width_m=%.6f roots=%u projection_m2=%.6f source_tri=%u fallback_tri=%u actual_native_root=1 same_habitat=1 same_material=1 native_scale=1 optical=0"),V.Mesh,Src.Data.NativeHeightM,Src.Data.NativeWidthM,unsigned(Src.Data.Roots.size()),Src.Data.ProjectedUnionM2,Src.Data.NativeTriangles,Src.Fallback);
   Next->Meshes.Emplace(Art);Next->Sources.push_back(MoveTemp(Src));
  }
 }
 Next->TallSources=Next->Sources;Next->HighOpenArea=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassHighArea"));Next->FarGrass=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassFar"));Next->ConnectedInfill=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPNConnectedInfill"));
 Next->FineEcotone=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPNFineEcotone"));
 if(Next->FineEcotone&&(!Next->ConnectedInfill||!Next->SettledPrefix||!Next->LowSward||!Next->HighOpenArea||(!HanamiPreview02ArtSurfaceRiparianScope()&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-FineEcotone-"),ESearchCase::CaseSensitive))))return false;
 if(Next->FarGrass&&(!Next->HighOpenArea||(!HanamiPreview02ArtSurfaceRiparianScope()&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-FarGrass-")))))return false;
 if(Next->HighOpenArea&&(!Next->ConnectedInfill||!Next->SettledPrefix||(!HanamiPreview02ArtSurfaceRiparianScope()&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-OpenArea-")))))return false;
 if(Next->ConnectedInfill){
  if(!Next->SettledPrefix||(!HanamiPreview02ArtSurfaceRiparianScope()&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-PNInfill-"))))return false;
  using namespace PNConnectedBladeApproved;
  if(PNConnectedBladeApproved::SealCount!=36||!Exact(Dir/TEXT("StudioPNConnectedBladeTrialReceipt.json"),PNConnectedBladeApproved::ReceiptSHA1))return false;
  for(unsigned J=0;J<PNConnectedBladeApproved::SealCount;++J){const auto& Z=PNConnectedBladeApproved::Seals[J];if(!Z.File||!Exact(FPaths::ProjectDir()/Z.File,Z.SHA1))return false;}
  const auto Native=PNConnectedBladeApproved::Sources();if(Native.size()!=14)return false;
  for(const auto& V:Native){auto* Art=LoadObject<UStaticMesh>(nullptr,V.Mesh);
   if(Art&&Art->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Art);TArray<UStaticMesh*> Work={Art};FStaticMeshCompilingManager::Get().FinishCompilation(Work);}
   if(!PN::Valid(V.Seat)||!Art||Art->GetPathName()!=V.Mesh||Art->IsCompiling()||!Art->HasValidRenderData(true)||Art->IsNaniteEnabled()||Art->GetNumLODs()!=1||unsigned(Art->GetNumTriangles(0))!=V.Seat.Triangles||Art->GetStaticMaterials().Num()!=1||!Art->GetMaterial(0)||Art->GetMaterial(0)->GetPathName()!=V.Material)return false;
   W::Source S0;S0.Data.Id=V.Seat.Id;S0.Data.NativeTriangles=V.Seat.Triangles;S0.Data.Roots.assign(V.Seat.Bottom.begin(),V.Seat.Bottom.end());S0.Emergence.assign(V.Seat.Emergence.begin(),V.Seat.Emergence.end());S0.Fallback=V.Seat.Triangles;
   Next->Meshes.Emplace(Art);Next->PNMaterials.Emplace(Art->GetMaterial(0));Next->PNSources.push_back(V.Seat);Next->Sources.push_back(MoveTemp(S0));
   UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_CONNECTED_SOURCE mesh=%s actual_tri=%u native_scale=1 exact_root_endpoints=2 native_source_receipt=1 gpu_root_wind_pending=1"),V.Mesh,V.Seat.Triangles);
  }
  if(!Owner.GetWorld()||!Next->PNWind.Begin(*Owner.GetWorld()))return false;
 }
 Next->BroadRosettes=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPNBroadRosettes"));
 // Future independently admitted manifest/profile only. Existing central exact
 // allowlist intentionally rejects this raw feature until separately reviewed.
 Next->PatchEcotone=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPNPatchEcotone"));
 if(Next->PatchEcotone&&(!Next->BroadRosettes||!HanamiPreview02ArtSurfaceRiparianScope()||!FPaths::GetCleanFilename(Dir).EndsWith(TEXT("-PatchEcotone-r01"),ESearchCase::CaseSensitive)))return false;
 if(Next->BroadRosettes){
  FString Value;if(FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPNBroadRosettes="),Value)||!HanamiPreview02ArtOverhaul()||!Next->ConnectedInfill||!Next->SettledPrefix||(!HanamiPreview02ArtSurfaceRiparianScope()&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-BroadRosettes-"),ESearchCase::CaseSensitive)))return false;
  namespace RB=PNBroadRosetteApproved;
  const unsigned ApprovedMask=RB::QualifiedVariantMask;if(ApprovedMask!=1&&ApprovedMask!=3)return false;
  const unsigned ExactSourceCount=ApprovedMask==1?1u:2u;const unsigned ExactClosureCount=ApprovedMask==1?14u:18u;
  // Legacy seal name represents the actual original source direct GPU WPO
  // and independent physical patch raster proof, not production-world optics.
  if(!RB::NativeRootOpticalPassed||!RB::ExactSharedWindGraph||RB::SealCount!=ExactClosureCount||!Exact(Dir/TEXT("StudioPNBroadRosetteTrialReceipt.json"),RB::ReceiptSHA1))return false;
  for(unsigned I=0;I<RB::SealCount;++I){const auto& Z=RB::Seals[I];if(!Z.File||!FString(Z.File).StartsWith(TEXT("Content/PN_FoliageCollection/"))||!Exact(FPaths::ProjectDir()/Z.File,Z.SHA1))return false;}
  const auto Rows=RB::Sources();if(Rows.size()!=ExactSourceCount)return false;
  const TCHAR* Names[]={TEXT("/Game/PN_FoliageCollection/Meshes/groundPlantMesh/ground_06_05.ground_06_05"),TEXT("/Game/PN_FoliageCollection/Meshes/groundPlantMesh/ground_06_04.ground_06_04")};
  const TCHAR* Mats[]={TEXT("/Game/PN_FoliageCollection/Materials/groundPlantMaterials/GroundFoilageMaterials/ground_06_05_Mat.ground_06_05_Mat"),TEXT("/Game/PN_FoliageCollection/Materials/groundPlantMaterials/GroundFoilageMaterials/ground_06_04_Mat.ground_06_04_Mat")};
  if(Rows.size()==2&&Rows[0].Source.Data.Id==Rows[1].Source.Data.Id)return false;
  for(unsigned I=0;I<Rows.size();++I){const auto& R=Rows[I];const auto& Src=R.Source;if(!R.Mesh||!R.Material||FString(R.Mesh)!=Names[I]||FString(R.Material)!=Mats[I]||!BR::Valid(Src,I)||std::any_of(Next->Sources.begin(),Next->Sources.end(),[&](const auto& Prior){return Prior.Data.Id==Src.Data.Id;}))return false;
   auto* Art=LoadObject<UStaticMesh>(nullptr,R.Mesh);
   if(Art&&Art->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Art);TArray<UStaticMesh*> Work={Art};FStaticMeshCompilingManager::Get().FinishCompilation(Work);}
   if(!Art||Art->GetPathName()!=R.Mesh||Art->IsCompiling()||!Art->HasValidRenderData(true)||Art->IsNaniteEnabled()||Art->bAllowCPUAccess||Art->GetNumLODs()!=4||unsigned(Art->GetNumTriangles(0))!=Src.Fallback||Art->GetStaticMaterials().Num()!=1||!Art->GetMaterial(0)||Art->GetMaterial(0)->GetPathName()!=R.Material||!Art->GetBoundingBox().GetSize().Equals(FVector(Src.Data.NativeWidthM*100.,Src.Data.NativeDepthM*100.,Src.Data.NativeHeightM*100.),.1))return false;
   Next->Meshes.Emplace(Art);Next->PNMaterials.Emplace(Art->GetMaterial(0));Next->Sources.push_back(Src);
   UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_BROAD_ROSETTE_SOURCE mesh=%s actual_tri=%u root_endpoints=%u source_alpha_m2=%.6f source_native_scale=1 existing_pn_wind_owner=1 material_original=1 optical=0"),R.Mesh,Src.Fallback,unsigned(Src.Data.Roots.size()),Src.Data.ProjectedUnionM2);
  }
 }
 if(!Original)return false;Next->Material.Reset(UMaterialInstanceDynamic::Create(Original,&Owner));if(!Next->Material.Get()||!Next->Interaction.Begin(Owner,*Original))return false;
 State=MoveTemp(Next);UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_BEGIN grass_owner=1 original_tall_sources=6 atlas=0 old_tufts=0 native_scale=1 no_tint=1 prewarm_near=9 medium_ring=16 release=0"));
 if(State->SettledPrefix)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_SETTLED_PREFIX full_visible_ring_before_curtain=1 stable_source_prefix=1 local_infill=1 stock_cap_unchanged=1 optical=0"));return true;
#else
 (void)Owner;return false;
#endif
}
void FStudioWildGrass::Remember(FIntPoint Key,bool Canopy0,const A::TilePlan& Plan){if(!State)return;auto& S=*State;auto& Rows=Canopy0?S.Canopy:S.Near;
 if(Rows.Contains(Key)||S.FarGrass){S.Invalidate(Key);for(const auto& E:S.Tiles)if(Distance(E.Key,Key)<=1&&(Rows.Contains(Key)||E.Value.Far))S.Dirty.Add(E.Key);}
 if(S.FarGrass)for(auto It=S.FarRejected.CreateIterator();It;++It)if(Distance(*It,Key)<=1)It.RemoveCurrent();
 Rows.Add(Key,Plan.Items);}
void FStudioWildGrass::Forget(AActor& Owner,FIntPoint Key,bool Canopy0){if(!State)return;auto& S=*State;(Canopy0?S.Canopy:S.Near).Remove(Key);S.Invalidate(Key);
 if(S.FarGrass)for(auto It=S.FarRejected.CreateIterator();It;++It)if(Distance(*It,Key)<=1)It.RemoveCurrent();
 for(auto It=S.Tiles.CreateIterator();It;++It)if(Distance(It.Key(),Key)<=1){Destroy(Owner,It.Value());It.RemoveCurrent();}}
bool FStudioWildGrass::NeedsCurrentWindSample()const{return State&&State->ConnectedInfill;}
bool FStudioWildGrass::ReadyAt(FIntPoint Focus,bool Medium)const{if(!State)return true;const auto& S=*State;if(S.Failed)return false;const int Radius=(Medium||S.SettledPrefix)?2:1;for(int Y=-Radius;Y<=Radius;++Y)for(int X=-Radius;X<=Radius;++X){const auto K=Focus+FIntPoint(X,Y);if(K.X< -16||K.X>=16||K.Y< -16||K.Y>=16)continue;const auto* T=S.Tiles.Find(K);if(!T||T->Far||(Distance(K,Focus)<=1&&!T->Near)||(S.SettledPrefix&&(S.Dirty.Contains(K)||T->Near!=(Distance(K,Focus)<=1))))return false;}return true;}
bool FStudioWildGrass::Witness(FVector2D LocalM,int32 Station,bool Field,unsigned& Roots)const{
 Roots=0;if(!State)return true;const auto& S=*State;unsigned BroadUnits=0,BroadRoots=0,BroadTriangles=0;double BroadProjection=0.,AstraNearest[4]={1.e20,1.e20,1.e20,1.e20},AstraProjected[4]={};unsigned AstraUnits[4]={},AstraRoots[4]={};const bool Astra=HanamiPreview02ArtSurfaceRiparianScope();unsigned Units=0,WideUnits[2]={},WideRoots[2]={};double WideProjection[2]={};uint64 Digest=0;double Projection=0.,Nearest=1.e20,OpenGoal=0.,OpenProjection=0.;unsigned OpenUnits=0,OpenCells=0,LowOpenUnits=0,LowNearUnits=0;double LowOpenProjection=0.,LowNearProjection=0.;
 if(S.HighOpenArea)for(const auto& Tile:S.Tiles)for(unsigned C=0;C<256;++C){
  const double X=Tile.Key.X*16.+double(C%16)+.5,Y=Tile.Key.Y*16.+double(C/16)+.5;
  if(std::hypot(X-LocalM.X,Y-LocalM.Y)<=10.&&Tile.Value.Plan.OpenAreaCellGoals[C]>0.){++OpenCells;OpenGoal+=Tile.Value.Plan.OpenAreaCellGoals[C];}
 }
 for(const auto& Tile:S.Tiles)for(unsigned V=0;V<S.Sources.size();++V){const auto& Src=S.Sources[V];const UInstancedStaticMeshComponent* G0=nullptr;for(const auto& Weak:Tile.Value.Groups)if(const auto* G1=Weak.Get();G1&&G1->GetStaticMesh()==S.Meshes[V].Get()){if(G0)return false;G0=G1;}
  int32 I=0;for(const auto& Seat:Tile.Value.Plan.Seats)if(Seat.SourceIndex==V){FTransform Actual;if(!G0||!G0->IsRegistered()||!G0->GetInstanceTransform(I++,Actual,false)||!Actual.Equals(Pose(Seat.Pose),.001)||G0->GetMaterial(0)!=S.MaterialFor(V))return false;
   if(S.HighOpenArea&&V<S.PrimaryCount()){const FVector Center=Actual.GetLocation()*.01;const int CX=FMath::FloorToInt(Center.X-Tile.Key.X*16.),CY=FMath::FloorToInt(Center.Y-Tile.Key.Y*16.);
    if(CX>=0&&CX<16&&CY>=0&&CY<16&&Tile.Value.Plan.OpenAreaCellGoals[unsigned(CY*16+CX)]>0.&&std::hypot(Center.X-LocalM.X,Center.Y-LocalM.Y)<=10.){if(Src.Low){++LowOpenUnits;LowOpenProjection+=Src.Data.ProjectedUnionM2;}else{++OpenUnits;OpenProjection+=Src.Data.ProjectedUnionM2;}}}
   bool Included=false;unsigned Ordinal=0;for(const auto& R:Src.Data.Roots){const auto Q=Actual.TransformPosition(FVector(R.X*100.,R.Y*100.,R.Z*100.));const double D=std::hypot(Q.X-LocalM.X*100.,Q.Y-LocalM.Y*100.);const unsigned Guild=S.IsBroad(V)?3u:V>=S.PrimaryCount()?2u:Src.Low?0u:1u;if(Astra){AstraNearest[Guild]=std::min(AstraNearest[Guild],D);if(D<=600.)++AstraRoots[Guild];}if(D<=600.){++Roots;if(S.WideLow&&V>=10&&V<12)++WideRoots[V-10];Digest^=A::Mix(Seat.Pose.Id^A::Mix(Ordinal));Nearest=std::min(Nearest,D);Included=true;}++Ordinal;}if(Included){if(S.WideLow&&V>=10&&V<12){++WideUnits[V-10];WideProjection[V-10]+=Src.Data.ProjectedUnionM2;}if(Astra){const unsigned Guild=S.IsBroad(V)?3u:V>=S.PrimaryCount()?2u:Src.Low?0u:1u;++AstraUnits[Guild];AstraProjected[Guild]+=Src.Data.ProjectedUnionM2;}if(S.IsBroad(V)){++BroadUnits;BroadRoots+=unsigned(Src.Data.Roots.size());BroadTriangles+=Src.Data.NativeTriangles;BroadProjection+=Src.Data.ProjectedUnionM2;}++Units;Projection+=Src.Data.ProjectedUnionM2;if(Src.Low){++LowNearUnits;LowNearProjection+=Src.Data.ProjectedUnionM2;}}}
  if((G0&&I!=G0->GetInstanceCount())||(!G0&&I))return false;
 }
 if(Astra)for(unsigned Guild=0;Guild<4;++Guild)UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_S03_GRASS_REACH station=%d field=%d local_m=%.6f,%.6f guild=%u actual_units_within6m=%u actual_root_endpoints_within6m=%u nearest_resident_root_cm=%.6f source_projected_sum_m2=%.6f disk_m2=113.097336 source_sum_not_union=1 shadows_excluded_from_source=1 optical=0 stock_unchanged=1"),Station,int32(Field),LocalM.X,LocalM.Y,Guild,AstraUnits[Guild],AstraRoots[Guild],AstraNearest[Guild]<1.e19?AstraNearest[Guild]:-1.,AstraProjected[Guild]);
 if(S.HighOpenArea)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_OPEN_AREA_STATION station=%d field=%d local_m=%.6f,%.6f radius_m=10 actual_open_cells=%u source_goal_sum_m2=%.6f actual_tall_units=%u source_projected_sum_m2=%.6f source_projection_not_union=1 optical=0"),Station,int32(Field),LocalM.X,LocalM.Y,OpenCells,OpenGoal,OpenUnits,OpenProjection);
 if(S.BroadRosettes)UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_BROAD_ROSETTE_STATION station=%d field=%d actual_units_within6m=%u actual_root_endpoints_in_units=%u actual_source_triangles=%u source_alpha_sum_m2=%.6f source_projection_not_union=1 actual_registered=1 optical=0"),Station,int32(Field),BroadUnits,BroadRoots,BroadTriangles,BroadProjection);
 if(S.WideLow)for(unsigned V=0;V<2;++V)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WIDE_LOW_STATION station=%d field=%d variant=%u actual_units_within6m=%u actual_roots_within6m=%u source_projection_sum_m2=%.6f source_sum_not_union=1 actual_registered=1 optical=0"),Station,int32(Field),V,WideUnits[V],WideRoots[V],WideProjection[V]);
 if(S.LowSward)UE_LOG(LogTemp,Display,TEXT("STUDIO_LOW_SWARD_STATION station=%d low_units_within6m=%u low_projection_sum_m2=%.6f low_units_open10m=%u low_open_projection_sum_m2=%.6f actual_registered=1 optical=0"),Station,LowNearUnits,LowNearProjection,LowOpenUnits,LowOpenProjection);
 UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_STATION station=%d field=%d local_m=%.6f,%.6f actual_units_within6m=%u actual_roots_within6m=%u root_ids=%016llx nearest_cm=%.6f source_projection_sum_m2=%.6f actual_registered=1 optical=0"),Station,int32(Field),LocalM.X,LocalM.Y,Units,Roots,Digest,Roots?Nearest:-1.,Projection);return true;
}
void FStudioWildGrass::End(AActor& Owner){if(!State)return;State->Drain();for(auto& E:State->Tiles)Destroy(Owner,E.Value);State->Interaction.End();State->PNWind.End();State.Reset();}
bool FStudioWildGrass::Tick(AActor& Owner,UPrimitiveComponent& Surface,FVector2D Walker,FVector2D Velocity,FVector2D Wind,double Now,uint64 Seed,const A::CrownMetrics& Metrics,FVector2D Spawn,double SpawnYaw,const TFunction<A::Site(double,double)>& Sample){
 if(!State)return true;auto& S=*State;if(S.Failed||!Surface.IsRegistered()||Surface.GetOwner()!=&Owner)return false;
 for(const auto K:S.Dirty)if(auto* Tile=S.Tiles.Find(K)){Destroy(Owner,*Tile);S.Tiles.Remove(K);}S.Dirty.Reset();
 if(S.ConnectedInfill&&!S.PNWind.Advance(Wind,Now>=S.NextReport))return false;
 const auto Control=G::ClovirenControl(Wind.X,Wind.Y);if(!Control.Valid||!S.Interaction.Advance())return false;
 S.Material->SetScalarParameterValue(TEXT("02 - Wind Direction"),float(Control.DirectionDegrees));S.Material->SetScalarParameterValue(TEXT("03 - Wind Intensity"),float(Control.ArtistAmplitude));
 float ActualD=0.f,ActualI=0.f;if(!S.Material->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("02 - Wind Direction")),ActualD)||!S.Material->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("03 - Wind Intensity")),ActualI)||!FMath::IsNearlyEqual(ActualD,float(Control.DirectionDegrees),.001f)||!FMath::IsNearlyEqual(ActualI,float(Control.ArtistAmplitude),.001f))return false;
 const FIntPoint Focus(FMath::FloorToInt(Walker.X/16.),FMath::FloorToInt(Walker.Y/16.));
 const double Speed=Velocity.Size();const FVector2D Ahead=Walker+(Speed>8.?Velocity*(8./Speed):Velocity)*2.;
 const FIntPoint NextFocus(FMath::FloorToInt(Ahead.X/16.),FMath::FloorToInt(Ahead.Y/16.));
 const bool ReportNow=Now>=S.NextReport;
 if(ReportNow){S.NextReport=Now+2.;unsigned Units=0,Roots=0,NearUnits=0,Fallback=0,Source=0,NearDone=0;for(const auto& E:S.Tiles){const auto& C=E.Value.Plan.Cost;Units+=C.Units;Roots+=C.Roots;Fallback+=C.Fallback;Source+=C.Source;if(Distance(E.Key,Focus)<=1&&E.Value.Near){++NearDone;NearUnits+=C.Units;}}
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_RESIDENCY focus=%d,%d near_complete_tiles=%u near_units=%u total_units=%u actual_roots=%u source_tri=%u fallback_tri=%u actual_wind_mid=1 owner_wind_mps=%.6f,%.6f pending=%d optical=0"),Focus.X,Focus.Y,NearDone,NearUnits,Units,Roots,Source,Fallback,Wind.X,Wind.Y,int32(S.Pending.IsSet()||S.Job.IsValid()));
  if(S.FarGrass){unsigned Chunks=0,FUnits=0,FRoots=0,FFallback=0,FSource=0;double FArea=0.;for(const auto& E:S.Tiles)if(E.Value.Far){++Chunks;const auto& C=E.Value.Plan.Cost;FUnits+=C.Units;FRoots+=C.Roots;FFallback+=C.Fallback;FSource+=C.Source;FArea+=E.Value.Plan.SourceProjection;}
   UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_FAR_RESIDENCY focus=%d,%d actual_chunks=%u actual_units=%u actual_roots=%u actual_source_tri=%u actual_fallback_tri=%u source_projection_sum_m2=%.6f actual_zero_tiles=%d primary_ready=%d optical=0"),Focus.X,Focus.Y,Chunks,FUnits,FRoots,FSource,FFallback,FArea,S.FarRejected.Num(),int32(ReadyAt(Focus,true)));}
  if(S.SettledPrefix)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_RING focus=%d,%d settled_registered=%d gpu_visible_verified=0 optical=0"),Focus.X,Focus.Y,int32(ReadyAt(Focus,true)));}
 const auto WantedPrimary=[&](FIntPoint Key){return Distance(Key,Focus)<=2||Distance(Key,NextFocus)<=1;};
 const auto WantedFar=[&](FIntPoint Key){return S.FarGrass&&HG::Far({Key.X,Key.Y},{Focus.X,Focus.Y},{NextFocus.X,NextFocus.Y},Walker.X,Walker.Y);};
 const auto Wanted=[&](FIntPoint Key){return WantedPrimary(Key)||WantedFar(Key);};
 if(S.FarFocus!=Focus){S.FarFocus=Focus;S.FarRejected.Reset();}
 for(auto It=S.Tiles.CreateIterator();It;++It)if(!Wanted(It.Key())||(!It.Value().Far&&It.Value().Near&&!WantedPrimary(It.Key()))){Destroy(Owner,It.Value());It.RemoveCurrent();return true;}
 if((S.Job.IsValid()&&!(S.JobFar?WantedFar(S.JobKey):WantedPrimary(S.JobKey)))||(S.Pending.IsSet()&&!(S.Pending->Far?WantedFar(S.Pending->Key):WantedPrimary(S.Pending->Key))))S.Invalid=true;
 if(S.Job.IsValid()&&S.Job.IsReady()){auto P=S.Job.Consume();const bool Current=P.Far?WantedFar(P.Key):WantedPrimary(P.Key);if(!P.Valid&&!S.Invalid&&Current)return false;if(!S.Invalid&&Current){S.Pending=MoveTemp(P);S.SeatIndex=S.RootIndex=0;S.MaxBuried=0.;S.MinAbove=100.;S.ActualRays=0;}S.Invalid=false;}
 if(S.Pending.IsSet()&&S.Invalid){S.Pending.Reset();S.Invalid=false;}
 const auto Used=[&](FIntPoint Except,bool FarOnly=false){W::Budget B;for(const auto& E:S.Tiles)if(E.Key!=Except&&(!FarOnly||E.Value.Far)){const auto& C=E.Value.Plan.Cost;B.Units+=C.Units;B.Roots+=C.Roots;B.Fallback+=C.Fallback;B.Source+=C.Source;}return B;};
 if(Now>=S.NextStep&&S.Pending.IsSet()){
  S.NextStep=Now+.015;auto& P=S.Pending.GetValue();const FTransform Frame=Surface.GetComponentTransform();unsigned Work=0;
  // At most 128 actual pairs per game-thread slice. Nothing becomes visible
  // until every pair intersects the real physical triangle surface correctly.
  while(S.SeatIndex<P.Plan.Seats.size()&&Work<128){const auto& Seat=P.Plan.Seats[S.SeatIndex];const auto& Src=S.Sources[Seat.SourceIndex];const auto NativePose=Pose(Seat.Pose);
   const auto& B=Src.Data.Roots[S.RootIndex];const auto& E=Src.Emergence[S.RootIndex];
   const auto Ray=[&](const G::Root& R,double& Gap){const auto Point=Frame.TransformPosition(NativePose.TransformPosition(FVector(R.X*100.,R.Y*100.,R.Z*100.)));FHitResult Hit;const FCollisionQueryParams ExactTerrain(SCENE_QUERY_STAT(HanamiWildGrassRoot),true);if(!Surface.LineTraceComponent(Hit,Point+FVector(0,0,25.),Point-FVector(0,0,25.),ExactTerrain)||Hit.GetComponent()!=&Surface)return false;Gap=Hit.ImpactPoint.Z-Point.Z;return FMath::IsFinite(Gap);};
   const bool Broad=S.IsBroad(Seat.SourceIndex);double Below=0.,Above=0.;if(!Ray(B,Below)||!Ray(E,Above)||Below<.1||Below>(Broad?1.5:3.5)||Above>-.4){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_WILD_GRASS_HOLD actual_connected_root seat=%016llx root=%u burial_cm=%.6f emergence_cm=%.6f"),Seat.Pose.Id,S.RootIndex,Below,-Above);return false;}
   S.MaxBuried=FMath::Max(S.MaxBuried,Below);S.MinAbove=FMath::Min(S.MinAbove,-Above);S.ActualRays+=2;++Work;
   if(++S.RootIndex==Src.Data.Roots.size()){S.RootIndex=0;++S.SeatIndex;}
  }
  if(S.SeatIndex<P.Plan.Seats.size())return true;
  const auto Existing=Used(P.Key);const auto Cost=P.Plan.Cost;
  if(Existing.Units+Cost.Units>(S.ConnectedInfill?PN::MaxCombinedUnits:W::MaxUnits)||Existing.Roots+Cost.Roots>W::MaxRoots||Existing.Source+Cost.Source>W::MaxSource||Existing.Fallback+Cost.Fallback>W::MaxFallback)return false;
  if(P.Far&&P.Plan.Seats.empty()){if(auto* Prior=S.Tiles.Find(P.Key)){Destroy(Owner,*Prior);S.Tiles.Remove(P.Key);}S.FarRejected.Add(P.Key);UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_FAR_EMPTY tile=%d,%d habitat_reject=%u fit_reject=%u actual_canonical_near_missing_halo=%u optical=0"),P.Key.X,P.Key.Y,P.Plan.HabitatRejected,P.Plan.FitRejected,P.MissingNearHalo);S.Pending.Reset();return true;}
  const double PublishStarted=FPlatformTime::Seconds();
  FResident Row;Row.Near=P.Near;Row.Far=P.Far;Row.Plan=MoveTemp(P.Plan);
  // Immutable commissioned plan: count once after move, before publication.
  for(const auto& X:Row.Plan.Seats)if(X.SourceIndex<S.PrimaryCount())++Row.PrimaryUnits;
  for(unsigned V=0;V<S.Sources.size();++V){TArray<FTransform> Poses;for(const auto& Seat:Row.Plan.Seats)if(Seat.SourceIndex==V)Poses.Add(Pose(Seat.Pose));if(Poses.IsEmpty())continue;
   auto* Group=NewObject<UInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Group){Destroy(Owner,Row);return false;}
   Group->SetupAttachment(&Surface);Owner.AddInstanceComponent(Group);Row.Groups.Add(Group);Group->SetMobility(EComponentMobility::Movable);Group->SetStaticMesh(S.Meshes[V].Get());Group->SetMaterial(0,S.MaterialFor(V));
   Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);Group->SetCollisionResponseToAllChannels(ECR_Ignore);Group->SetCanEverAffectNavigation(false);Group->SetGenerateOverlapEvents(false);Group->SetEvaluateWorldPositionOffset(true);Group->SetCullDistances(P.Far?int32(HG::CullStartM*100.):5400,P.Far?int32(HG::CullEndM*100.):8000);
   Group->ComponentTags.Add(TEXT("StudioHanamiWildGrass"));if(S.IsBroad(V))Group->ComponentTags.Add(TEXT("StudioPNBroadRosette"));if(P.Far)Group->ComponentTags.Add(TEXT("StudioHanamiWildGrassFar"));Group->AddInstances(Poses,false,false,false);Group->RegisterComponent();
   if(!Group->IsRegistered()||Group->GetInstanceCount()!=Poses.Num()||Group->GetMaterial(0)!=S.MaterialFor(V)||Group->GetStaticMesh()!=S.Meshes[V].Get()){Destroy(Owner,Row);return false;}
   for(int32 I=0;I<Poses.Num();++I){FTransform Actual;if(!Group->GetInstanceTransform(I,Actual,false)||!Actual.Equals(Poses[I],.001)){Destroy(Owner,Row);return false;}}
  }
  if(auto* Old=S.Tiles.Find(P.Key))Destroy(Owner,*Old);S.Tiles.Add(P.Key,MoveTemp(Row));const auto& Actual=S.Tiles.FindChecked(P.Key).Plan;
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_PUBLISH frame=%llu tile=%d,%d far=%d native_publish_ms=%.3f"),GFrameCounter,P.Key.X,P.Key.Y,int32(P.Far),1000.*(FPlatformTime::Seconds()-PublishStarted));
  if(S.WideLow){unsigned N[2]={},RootCount[2]={};double Area[2]={};for(const auto& X:Actual.Seats)if(X.SourceIndex>=10&&X.SourceIndex<12){const unsigned V=X.SourceIndex-10;++N[V];RootCount[V]+=X.Pose.Roots;Area[V]+=X.Pose.UnionM2;}
   for(unsigned V=0;V<2;++V)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WIDE_LOW_TILE tile=%d,%d far=%d near=%d variant=%u actual_units=%u actual_roots=%u source_projection_sum_m2=%.6f source_sum_not_union=1 actual_registered=1 same_budget=1 optical=0"),P.Key.X,P.Key.Y,int32(P.Far),int32(P.Near),V,N[V],RootCount[V],Area[V]);}
  if(P.Far){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_FAR_TILE tile=%d,%d actual_units=%u actual_roots=%u actual_source_tri=%u actual_fallback_tri=%u actual_rays=%llu max_burial_cm=%.6f min_emergence_cm=%.6f source_projection_sum_m2=%.6f actual_canonical_near_missing_halo=%u same_material=1 shared_owner=1 optical=0"),P.Key.X,P.Key.Y,Cost.Units,Cost.Roots,Cost.Source,Cost.Fallback,S.ActualRays,S.MaxBuried,S.MinAbove,Actual.SourceProjection,P.MissingNearHalo);S.Pending.Reset();return true;}
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_TILE tile=%d,%d near=%d units=%u roots=%u original_source_tri=%u fallback_tri=%u actual_rays=%llu max_burial_cm=%.6f min_emergence_cm=%.6f source_projection_m2=%.6f eligible_cells=%u eligible_weighted_m2=%.6f habitat_reject=%u fit_reject=%u actual_registered=1 optical=0"),P.Key.X,P.Key.Y,int32(P.Near),Cost.Units,Cost.Roots,Cost.Source,Cost.Fallback,S.ActualRays,S.MaxBuried,Cost.Roots?S.MinAbove:0.,Actual.SourceProjection,Actual.EligibleCells,Actual.EligibleM2,Actual.HabitatRejected,Actual.FitRejected);
  if(S.SettledPrefix)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_DENSE tile=%d,%d near=%d anchors=%u units=%u source_projection_sum_m2=%.6f examined_candidates=%u eligible_samples_are_prefix=1 registered_not_gpu_visible=1 optical=0"),P.Key.X,P.Key.Y,int32(P.Near),Actual.DenseAnchors,Actual.DenseUnits,Actual.DenseProjection,Actual.Considered);
  if(S.LowSward&&P.Near){UE_LOG(LogTemp,Display,TEXT("STUDIO_LOW_SWARD_TILE tile=%d,%d low=%u tall_accents=%u low_source_projection_m2=%.6f tall_source_projection_m2=%.6f actual_roots=%u actual_source_tri=%u actual_fallback_tri=%u optical=0"),P.Key.X,P.Key.Y,Actual.LowUnits,Actual.TallAccentUnits,Actual.LowProjection,Actual.TallAccentProjection,Cost.Roots,Cost.Source,Cost.Fallback);}
  if(S.TallOpenStock&&P.Near)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TALL_OPEN_STOCK tile=%d,%d tall_requests=%u actual_tall=%u actual_low_fallback=%u source_projection_sum_m2=%.6f actual_roots=%u actual_source_tri=%u actual_fallback_tri=%u same_approved_material=1 native_scale=1 root_budget_unchanged=1 optical=0"),P.Key.X,P.Key.Y,Actual.TallOpenRequests,Actual.TallOpenAccepted,Actual.TallOpenLowFallback,Actual.TallOpenProjection,Cost.Roots,Cost.Source,Cost.Fallback);
  if(S.HighOpenArea)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_OPEN_AREA tile=%d,%d near=%d actual_complete_open_cells=%u source_goal_sum_m2=%.6f actual_open_extra_units=%u actual_open_extra_projection_m2=%.6f source_projection_not_union=1 optical=0"),P.Key.X,P.Key.Y,int32(P.Near),Actual.OpenAreaEligibleCells,Actual.OpenAreaGoalM2,Actual.OpenAreaAddedUnits,Actual.OpenAreaAddedProjection);
  if(S.ConnectedInfill){unsigned N=0,T=0;for(const auto& X:Actual.Seats)if(X.SourceIndex>=S.PrimaryCount()&&!S.IsBroad(X.SourceIndex)){++N;T+=X.Pose.Triangles;}UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_CONNECTED_TILE tile=%d,%d near=%d actual_units=%u actual_root_endpoints=%u actual_triangles=%u shared_owner=1 native_scale=1 projected_alpha_unmeasured=1 optical=0"),P.Key.X,P.Key.Y,int32(P.Near),N,N*2,T);}
  if(S.BroadRosettes&&P.Near){unsigned N=0,R=0,T=0;double Projection=0.;for(const auto& X:Actual.Seats)if(S.IsBroad(X.SourceIndex)){++N;R+=X.Pose.Roots;T+=X.Pose.Triangles;Projection+=S.Sources[X.SourceIndex].Data.ProjectedUnionM2;}
   if(N>BR::MaxUnits||R>BR::MaxRootPairs||T>BR::MaxTriangles)return false;
   UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_BROAD_ROSETTE_TILE tile=%d,%d actual_units=%u actual_root_endpoints=%u actual_triangles=%u source_alpha_sum_m2=%.6f source_projection_not_union=1 shade_priority=1 same_pn_owner=1 primary_tall_unchanged=1 actual_registered=1 optical=0"),P.Key.X,P.Key.Y,N,R,T,Projection);
   if(P.PatchEcotone){const auto& H=P.PatchPolicy;UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_PATCH_ECOTONE_TILE tile=%d,%d mixed_open_cells=%u shade_pockets=%u considered=%u habitat_rejected=%u open_cell_rejected=%u support_rejected=%u clearance_rejected=%u spacing_rejected=%u budget_rejected=%u actual_broad=%u broad_roots=%u actual_fine=%u primary_unchanged=1 shared_budget=1 original_habitat=1 camera_spawn=0 optical=0"),P.Key.X,P.Key.Y,Actual.OpenAreaEligibleCells,H.Pockets,H.Considered,H.HabitatRejected,H.OpenCellRejected,H.SupportRejected,H.ClearanceRejected,H.SpacingRejected,H.BudgetRejected,N,R,P.FineUnits);}
  }
  if(S.FineEcotone&&P.Near)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PN_FINE_ECOTONE tile=%d,%d anchors=%u actual_additional_fine_units=%u actual_additional_endpoints=%u actual_registered=1 unchanged_source=1 shared_root_budget=1 optical=0"),P.Key.X,P.Key.Y,P.FineAnchors,P.FineUnits,P.FineUnits*2);
  S.Pending.Reset();return true;
 }
 if(S.Job.IsValid()||S.Pending.IsSet())return true;
 // Full 3x3 player ring is required before curtain release. Forward 3x3
 // requests precede ordinary medium ring, no repeated standing-at-center job.
 TArray<FIntPoint> Work;for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X)Work.AddUnique(Focus+FIntPoint(X,Y));
 for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X)Work.AddUnique(NextFocus+FIntPoint(X,Y));
 Work.Sort([&](const FIntPoint& L,const FIntPoint& R){const auto Rank=[&](FIntPoint K){const auto* Prior=S.Tiles.Find(K);const bool NeedNear=Distance(K,Focus)<=1||Distance(K,NextFocus)<=1;if(Prior&&Prior->Near&&!NeedNear)return -1;return Distance(K,Focus)<=1?0:Distance(K,NextFocus)<=1?1:2;};const int L0=Rank(L),R0=Rank(R);if(L0!=R0)return L0<R0;const double DL=FVector2D::DistSquared(Walker,FVector2D((L.X+.5)*16.,(L.Y+.5)*16.)),DR=FVector2D::DistSquared(Walker,FVector2D((R.X+.5)*16.,(R.Y+.5)*16.));return DL!=DR?DL<DR:L.X!=R.X?L.X<R.X:L.Y<R.Y;});

 // Engine-confirmed Raised hold: the global primary-unit ceiling may be
 // full while roots/triangles remain and every mandatory medium tile is
 // still absent. Reserve the exact root-budget upper bound of medium
 // source units and baseline near demand. Do not relax ReadyAt or create
 // empty ready tiles on unit exhaustion.
 unsigned MinTallRoots=MAX_uint32;
 for(const auto& Src:S.TallSources)if(!Src.Low)MinTallRoots=std::min(MinTallRoots,unsigned(Src.Data.Roots.size()));
 if(MinTallRoots==MAX_uint32||!MinTallRoots)return false;
 const unsigned MediumReserve=W::PrimaryMediumReserve(S.ConnectedInfill?200u:850u,MinTallRoots);
 const auto MandatoryReserve=[&](FIntPoint Except){
  unsigned Reserve=0;
  for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X){
   const auto K=Focus+FIntPoint(X,Y);if(K==Except||K.X< -16||K.X>=16||K.Y< -16||K.Y>=16)continue;
   const bool Near=Distance(K,Focus)<=1;const auto* T=S.Tiles.Find(K);
   if(!T||T->Far||T->Near!=Near)Reserve+=Near?W::StableNear.Units:MediumReserve;
  }
  return Reserve;
 };
 unsigned PrimaryUsed=0;for(const auto& E:S.Tiles)PrimaryUsed+=E.Value.PrimaryUnits;
 const unsigned MissingReserve=MandatoryReserve(FIntPoint(MAX_int32,MAX_int32));
 const unsigned Deficit=W::RequiredPrimaryRebalance(PrimaryUsed,MissingReserve);

 if(S.HighOpenArea&&Deficit&&Focus==NextFocus){
  TOptional<FIntPoint> Retire;double Farther=-1.;
  for(const auto& E:S.Tiles)if((E.Value.Far||Distance(E.Key,Focus)>2)&&E.Value.PrimaryUnits>0){
   const double D=FVector2D::DistSquared(Walker,FVector2D((E.Key.X+.5)*16.,(E.Key.Y+.5)*16.));
   if(!Retire.IsSet()||D>Farther||(D==Farther&&(E.Key.X<Retire->X||(E.Key.X==Retire->X&&E.Key.Y<Retire->Y)))){Retire=E.Key;Farther=D;}
  }
  if(Retire.IsSet()){auto& R=S.Tiles.FindChecked(Retire.GetValue());Destroy(Owner,R);S.Tiles.Remove(Retire.GetValue());UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_PRIMARY_RESERVE_RETIRE tile=%d,%d actual_deficit=%u mandatory_first=1 optical=0"),Retire->X,Retire->Y,Deficit);return true;}
 }
 TOptional<FIntPoint> RebalanceNear;unsigned RebalanceLimit=0,RebalanceExisting=0;
 // When moving into a new focus, an already registered near tile may
 // contain extras allocated before this new mandatory ring existed.
 // Replace only one over-baseline eligible near tile, with a real new
 // root-contact plan; retain old visible instances until commit.
 if(S.HighOpenArea&&Deficit&&Focus==NextFocus){
  double Farther=-1.;
  for(const auto& E:S.Tiles){
   if(E.Value.Far||!E.Value.Near||Distance(E.Key,Focus)>1)continue;
   const unsigned Existing=E.Value.PrimaryUnits;if(Existing<=W::StableNear.Units)continue;
   const double D=FVector2D::DistSquared(Walker,FVector2D((E.Key.X+.5)*16.,(E.Key.Y+.5)*16.));
   if(!RebalanceNear.IsSet()||D>Farther||(D==Farther&&(E.Key.X<RebalanceNear->X||(E.Key.X==RebalanceNear->X&&E.Key.Y<RebalanceNear->Y)))){
    RebalanceNear=E.Key;Farther=D;RebalanceExisting=Existing;RebalanceLimit=W::RebalancedNearLimit(Existing,Deficit);
   }
  }
  if(RebalanceNear.IsSet()){
   Work.Remove(RebalanceNear.GetValue());Work.Insert(RebalanceNear.GetValue(),0);

  }
 }
 if(ReportNow&&MissingReserve)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_PRIMARY_RESERVE focus=%d,%d actual_primary=%u mandatory_missing_reserve=%u medium_per_tile=%u minimum_tall_roots=%u deficit=%u cap=%u no_fake_ready=1 optical=0"),Focus.X,Focus.Y,PrimaryUsed,MissingReserve,MediumReserve,MinTallRoots,Deficit,W::MaxUnits);
 TSet<FIntPoint> FarWork;
 if(S.FarGrass&&Now>=S.NextFarSchedule&&Focus==NextFocus&&ReadyAt(Focus,true)){
  S.NextFarSchedule=Now+.25;unsigned ResidentFar=0;for(const auto& E:S.Tiles)if(E.Value.Far)++ResidentFar;
  if(ResidentFar<HG::MaxChunks)for(const auto K:HG::Order({Focus.X,Focus.Y},{NextFocus.X,NextFocus.Y},Walker.X,Walker.Y,Seed)){
   const FIntPoint K0(K.X,K.Y);const auto* Prior=S.Tiles.Find(K0);if((!Prior||!Prior->Far)&&!S.FarRejected.Contains(K0)){FarWork.Add(K0);Work.Add(K0);}
  }
 }
 for(const auto Key:Work){if(Key.X< -16||Key.X>=16||Key.Y< -16||Key.Y>=16)continue;const bool FarJob=FarWork.Contains(Key);const bool Near=!FarJob&&(Distance(Key,Focus)<=1||Distance(Key,NextFocus)<=1);const auto* Old=S.Tiles.Find(Key);const bool Rebalance=RebalanceNear.IsSet()&&Key==RebalanceNear.GetValue();if(Old&&Old->Near==Near&&Old->Far==FarJob&&!Rebalance)continue;
  std::vector<A::Placement> Plants,Crowns,Mid;bool Complete=true;unsigned MissingNearHalo=0;
  for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){const auto K=Key+FIntPoint(X,Y);if(K.X< -16||K.X>=16||K.Y< -16||K.Y>=16)continue;const auto* N=S.Near.Find(K);const auto* C=S.Canopy.Find(K);if(!C||(!FarJob&&!N)){Complete=false;continue;}if(N)Plants.insert(Plants.end(),N->begin(),N->end());else ++MissingNearHalo;for(const auto& Item:*C){Plants.push_back(Item);if(A::Mature(Item.Kind))Crowns.push_back(Item);else if(Item.Group==A::Assembly::Midstory)Mid.push_back(Item);}}
  if(!Complete)continue;
  const auto B=Used(Key);const unsigned UnitMax=S.ConnectedInfill?PN::MaxCombinedUnits:W::MaxUnits;
  if(B.Units>UnitMax||B.Roots>W::MaxRoots||B.Fallback>W::MaxFallback||B.Source>W::MaxSource)return false;
  const auto FarB=Used(Key,true);
  W::Budget Retirable;unsigned RetirableTall=0;
  if(S.FarGrass)for(const auto& E:S.Tiles)if(E.Key!=Key&&(E.Value.Far||!WantedPrimary(E.Key))){
   const auto C=E.Value.Plan.Cost;Retirable.Units+=C.Units;Retirable.Roots+=C.Roots;Retirable.Fallback+=C.Fallback;Retirable.Source+=C.Source;RetirableTall+=E.Value.PrimaryUnits;
  }
  if(!FarJob&&S.FarGrass&&Retirable.Units){
   const bool HighDemand=S.HighOpenArea&&Near;
   const W::Budget Demand{HighDemand?W::HighNearSelection.Units+(S.LowSward?(S.FineEcotone?PN::FineNearUnits:48u):PN::NearBladeUnits):Near?96u+PN::NearBladeUnits:24u+PN::MediumBladeUnits,HighDemand?W::HighNearSelection.Roots:Near?2100u:720u,HighDemand?W::HighNearSelection.Fallback:W::PerTileFallback,HighDemand?W::HighNearSelection.Source:W::PerTileSource};
   unsigned TallUsed=0;for(const auto& R:S.Tiles)if(R.Key!=Key)TallUsed+=R.Value.PrimaryUnits;
   const unsigned TallDemand=HighDemand?W::HighNearSelection.Units:Near?96u:24u;
   if(HG::BlocksPrimary(B,Retirable,Demand,UnitMax)||(TallUsed+TallDemand>W::MaxUnits&&RetirableTall)){
    TOptional<FIntPoint> Retire;double Farthest=-1.;for(const auto& E:S.Tiles)if(E.Key!=Key&&(E.Value.Far||!WantedPrimary(E.Key))){const double D=FVector2D::DistSquared(Walker,FVector2D((E.Key.X+.5)*16.,(E.Key.Y+.5)*16.));if(D>Farthest||(D==Farthest&&Retire.IsSet()&&(E.Key.X<Retire->X||(E.Key.X==Retire->X&&E.Key.Y<Retire->Y)))){Retire=E.Key;Farthest=D;}}
    if(Retire.IsSet()){
     // Keep the registered current primary ring safe, but spread speculative
     // forward reserve retirements across existing 25ms slices. A missing
     // current ring always bypasses the cooldown to restore actual contact.
     if(ReadyAt(Focus,false)&&Now<S.NextPrimaryBudgetRetire)return true;
     S.NextPrimaryBudgetRetire=Now+.025;
     // Do not immediately refill optional far stock that is being surrendered
     // to the forward primary ring. The normal far schedule resumes after this
     // bounded lease expires and its existing readiness gates pass.
     S.NextFarSchedule=FMath::Max(S.NextFarSchedule,Now+.25);
     const double RetireStarted=FPlatformTime::Seconds();auto& R=S.Tiles.FindChecked(Retire.GetValue());const int32 Groups=R.Groups.Num();Destroy(Owner,R);S.Tiles.Remove(Retire.GetValue());UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_FAR_RETIRE tile=%d,%d primary_stock_first=1 frame=%llu groups=%d destroy_ms=%.3f"),Retire->X,Retire->Y,GFrameCounter,Groups,1000.*(FPlatformTime::Seconds()-RetireStarted));return true;}
   }
  }
  W::Budget Limit{std::min(Near?96u:24u,UnitMax-B.Units),std::min(S.ConnectedInfill?(Near?1300u:200u):(Near?2000u:850u),W::MaxRoots-B.Roots),std::min(Near?95000u:19000u,W::MaxFallback-B.Fallback),std::min(Near?850000u:240000u,W::MaxSource-B.Source)};
  W::Budget SharedLimit{UnitMax,std::min(W::MaxRoots,B.Roots+(Near?2100u:720u)),std::min(W::MaxFallback,B.Fallback+W::PerTileFallback),std::min(W::MaxSource,B.Source+W::PerTileSource)};
  // Reserve the rest of the near ring a real baseline budget and retain
  // separate residual for the entire medium ring. Never preempt occupied
  // roots or exceed the existing shared global physical/triangle caps.
  const bool HighArea=S.HighOpenArea&&Near&&!FarJob;
  if(S.HighOpenArea){
   unsigned TallUsed=0;W::Budget NearUsed;for(const auto& R:S.Tiles)if(R.Key!=Key){TallUsed+=R.Value.PrimaryUnits;if(R.Value.Near){const auto C=R.Value.Plan.Cost;NearUsed.Units+=C.Units;NearUsed.Roots+=C.Roots;NearUsed.Fallback+=C.Fallback;NearUsed.Source+=C.Source;}}
   if(TallUsed>W::MaxUnits)return false;
   Limit.Units=std::min(Limit.Units,W::MaxUnits-TallUsed);
   if(HighArea){
    unsigned Missing=0;for(const auto K:Work)if(K!=Key&&K.X>=-16&&K.X<16&&K.Y>=-16&&K.Y<16&&(Distance(K,Focus)<=1||Distance(K,NextFocus)<=1)){
     const auto* Existing=S.Tiles.Find(K);if(!Existing||!Existing->Near)++Missing;}
    const auto Residual=[](unsigned Cap,unsigned Used,unsigned Reserve){return Used>=Cap||Reserve>=Cap-Used?0u:Cap-Used-Reserve;};
    const unsigned Roots=std::min({W::HighNearSelection.Roots,W::MaxRoots-B.Roots,Residual(W::NearHighRootReserve,NearUsed.Roots,Missing*W::NearBaselineRoots)});
    const unsigned Fallback=std::min({W::HighNearSelection.Fallback,W::MaxFallback-B.Fallback,Residual(W::NearHighFallbackReserve,NearUsed.Fallback,Missing*W::NearBaselineFallback)});
    const unsigned Source=std::min({W::HighNearSelection.Source,W::MaxSource-B.Source,Residual(W::NearHighSourceReserve,NearUsed.Source,Missing*W::NearBaselineSource)});
    // Keep real PN blades as a thin understory-compatible texture of geometry;
    // in high-open cells prioritize the broader measured tall stock. All PN
    // endpoints and triangles still debit the same final ledger.
    const unsigned PNReserve=PN::FineRootReserve(S.LowSward,S.FineEcotone,Roots);
    Limit={std::min({W::HighNearSelection.Units,W::MaxUnits-TallUsed,UnitMax-B.Units}),Roots-PNReserve,Fallback,Source};
    SharedLimit={UnitMax,B.Roots+Roots,B.Fallback+Fallback,B.Source+Source};
   }
  }
  if(FarJob){Limit=HG::Residual(B,FarB,UnitMax);unsigned TallUsed=0;for(const auto& R:S.Tiles)if(R.Key!=Key)TallUsed+=R.Value.PrimaryUnits;
   if(TallUsed>=W::MaxUnits)continue;Limit.Units=std::min(Limit.Units,W::MaxUnits-TallUsed);if(!Limit.Units||!Limit.Roots||!Limit.Source||!Limit.Fallback)continue;S.NextFarSchedule=Now+.25;}

  // Actual live units are debited before scheduling. Reserve the other
  // mandatory current ring tiles even for speculative forward/far work.
  // A one-tile real rebalance may make partial progress if larger than
  // one tile's extras; never discard an admitted baseline to do so.
  if(S.HighOpenArea){
   unsigned LiveOther=0;for(const auto& E:S.Tiles)if(E.Key!=Key)LiveOther+=E.Value.PrimaryUnits;
   const unsigned Available=Rebalance?W::PrimaryAvailable(LiveOther,0):W::PrimaryAvailable(LiveOther,MandatoryReserve(Key));
   Limit.Units=std::min(Limit.Units,Available);
   if(Rebalance)Limit.Units=std::min(Limit.Units,RebalanceLimit);
  }
  // When capacity is exhausted, preserve registered prior grass (not a fake
  // zero-ready near tile). Retry only after actual residency changes.
  if(!Limit.Units||!Limit.Roots||!Limit.Source||!Limit.Fallback)continue;
  if(Rebalance){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WILD_GRASS_PRIMARY_REBALANCE focus=%d,%d tile=%d,%d actual_primary=%u missing_reserve=%u deficit=%u old_units=%u new_limit=%u medium_per_tile=%u no_cap_change=1 real_reseat_required=1 optical=0"),Focus.X,Focus.Y,RebalanceNear->X,RebalanceNear->Y,PrimaryUsed,MissingReserve,Deficit,RebalanceExisting,RebalanceLimit,MediumReserve);}
  S.JobKey=Key;S.JobNear=Near;S.JobFar=FarJob;S.Invalid=false;const auto* Data=&S.TallSources;const auto* PND=&S.PNSources;const bool Infill=S.ConnectedInfill&&!FarJob;const uint64 Rev=S.Revision;const bool SettledPrefix=S.SettledPrefix;const bool LowSward=S.LowSward&&HighArea;const bool TallOpenStock=S.TallOpenStock&&LowSward;const bool WideLow=S.WideLow;const bool FineEcotone=S.FineEcotone&&LowSward&&Near&&!FarJob;const bool Broad=S.BroadRosettes&&Near&&!FarJob;const bool PatchEcotone=S.PatchEcotone&&Broad;const auto* All=&S.Sources;const unsigned BroadStart=S.BroadStart();
  S.Job=Async(EAsyncExecution::ThreadPool,[Key,Near,Seed,Metrics,Spawn,SpawnYaw,Sample,Plants=MoveTemp(Plants),Crowns=MoveTemp(Crowns),Mid=MoveTemp(Mid),Data,PND,Limit,Rev,SettledPrefix,Infill,B,SharedLimit,HighArea,FarJob,MissingNearHalo,LowSward,TallOpenStock,FineEcotone,Broad,All,BroadStart,WideLow,PatchEcotone](){
   const FVector2D Forward(std::cos(FMath::DegreesToRadians(SpawnYaw)),std::sin(FMath::DegreesToRadians(SpawnYaw)));
   const auto Lane=[&](double X,double Y,double Radius){const FVector2D D=FVector2D(X,Y)-Spawn;const double Along=FVector2D::DotProduct(D,Forward),Cross=std::abs(Forward.X*D.Y-Forward.Y*D.X);return D.SizeSquared()>FMath::Square(1.2+Radius)&&!(Along>-Radius&&Along<12.+Radius&&Cross<.65+Radius);};
   const Ecology::BermudaOrganicBeds::CanonicalClearanceIndex Index(Plants,Metrics,1.0,true,1.0);
   const auto Light=[&](double X,double Y,const A::Site& H){return A::GroundLightAt(X,Y,H,Metrics,Crowns,Mid);};
   const auto Clear=[&](double X,double Y,double Radius){if(!Lane(X,Y,Radius))return false;for(auto I:Index.Query(X,Y,Radius)){const auto& P=Plants[I];if(A::Mature(P.Kind)||A::Young(P.Kind)||P.Interaction==A::Contact::Obstacle||P.Interaction==A::Contact::Trunk){if(std::hypot(X-P.X,Y-P.Y)<Radius+P.HeelRadiusM+.12)return false;}else if(!G::MeadowRootInterleave(P.Kind,P.Interaction)&&std::hypot(X-P.X,Y-P.Y)<Radius+P.HeelRadiusM+.025)return false;}return true;};
   const auto Heel=[&](double X,double Y,double R){for(auto I:Index.Query(X,Y,R)){const auto& P=Plants[I];if(A::Rooted(P.Kind)&&!G::DenseHeelClear(X,Y,R,P))return false;}return Lane(X,Y,R);};
   auto Plan=W::Build(Key.X,Key.Y,Seed,*Data,Limit,Sample,Light,Clear,Heel,SettledPrefix,HighArea,FarJob,LowSward,TallOpenStock,WideLow);
   // Shade-specific source priority, not a residual append after tiny PN saturation.
   // Leave the exact primary grass plan untouched, and preserve the normal PN
   // infill for genuinely open or mixed tiles. New broad leaves consume the
   // existing combined root/triangle/unit budget BEFORE tiny PN infill.
   const bool ShadePriority=Broad&&Plan.OpenAreaEligibleCells<=12;
   BR::Result PatchPolicy;const bool MixedPatch=PatchEcotone&&!ShadePriority;
   if(ShadePriority||MixedPatch){
    const W::Budget Already{B.Units+Plan.Cost.Units,B.Roots+Plan.Cost.Roots,B.Fallback+Plan.Cost.Fallback,B.Source+Plan.Cost.Source};
    const auto BroadLimit=MixedPatch?BR::MixedBroadLimit(Already,SharedLimit,FineEcotone):SharedLimit;
    PatchPolicy=BR::Append(Key.X,Key.Y,Seed,*All,BroadStart,Plan,B,BroadLimit,Metrics,Crowns,Sample,Light,Clear,Heel,MixedPatch);
    if(!PatchPolicy.Valid)return FPlanned{Key,{},Near,Rev,false};
   }
   unsigned FineAnchors=0,FineUnits=0;
   if(Infill){
    W::Budget Used0{B.Units+Plan.Cost.Units,B.Roots+Plan.Cost.Roots,B.Fallback+Plan.Cost.Fallback,B.Source+Plan.Cost.Source};
    const auto Extra=PN::BuildInfill(Key.X,Key.Y,Seed,Near,*PND,Plan,(ShadePriority||MixedPatch)?*All:*Data,Used0,SharedLimit,Sample,Light,Clear,Heel,LowSward,FineEcotone&&!ShadePriority);
    if(!Extra.Valid)return FPlanned{Key,{},Near,Rev,false};FineAnchors=Extra.FineAnchors;FineUnits=Extra.FineUnits;
    {for(const auto& X:Extra.Seats){auto It=std::find_if(PND->begin(),PND->end(),[&](const auto& V){return V.Id==X.SourceId;});if(It==PND->end())return FPlanned{Key,{},Near,Rev,false};
      Plan.Seats.push_back({{X.Id,X.SourceId,X.Origin.X,X.Origin.Y,X.Origin.Z,X.Yaw,0.,0.,X.Triangles,2u,X.Basis.NX,X.Basis.NY,X.Basis.NZ},unsigned(Data->size())+unsigned(It-PND->begin())});}
     Plan.Cost={Extra.Total.Units-B.Units,Extra.Total.Roots-B.Roots,Extra.Total.Fallback-B.Fallback,Extra.Total.Source-B.Source};}
   }
   return FPlanned{Key,MoveTemp(Plan),Near,Rev,true,FarJob,MissingNearHalo,FineAnchors,FineUnits,PatchPolicy,MixedPatch};
  });break;
 }
 return true;
}
}
