#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h"
#if WITH_EDITOR
#include "DistanceFieldAtlas.h"
#include "StaticMeshResources.h"
#include "PrimitiveSceneProxy.h"
#endif

namespace WildwoodStudio
{
inline bool WoodOcclusionRequested()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    return FParse::Param(FCommandLine::Get(),TEXT("StudioWoodOcclusionTrial"));
#else
    return false;
#endif
}
// Distinct from rejected full opaque foliage assembly: this derivative is
// exact original root source-model bark triangles only, no leaf/decoration
// or assembly-part geometry. It is not a replacement visible tree or a
// claim to recreate leaf scattering. Private, fail-closed, measured A/B only.
inline UHierarchicalInstancedStaticMeshComponent* MakeStudioWoodCarrier(AActor& Owner,const USkeletalMesh& Skin)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    const auto* HW=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.HardwareRayTracing"));
    const auto* GI=IConsoleManager::Get().FindConsoleVariable(TEXT("r.DynamicGlobalIlluminationMethod"));
    if(!WoodOcclusionRequested()||!FApp::IsUnattended()||!Owner.GetWorld()||Owner.GetNetMode()!=NM_Standalone||!HW||HW->GetInt()!=0||!GI||GI->GetInt()!=1||
        !FParse::Param(Args,TEXT("StudioLightingReadback"))||!FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
        !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||
        !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-")))return nullptr;
    const FString Name=Skin.GetName(),Species=Name.StartsWith(TEXT("Tree_Norway_Spruce_"))?TEXT("Norway_Spruce"):Name.StartsWith(TEXT("Tree_European_Aspen_"))?TEXT("European_Aspen"):TEXT("");
    if(Species.IsEmpty()||!(Name.EndsWith(TEXT("_A"))||Name.EndsWith(TEXT("_B"))||Name.EndsWith(TEXT("_C"))))return nullptr;
    const FString Path=TEXT("/Game/Foundry/StudioWoodOcclusion/SM_Wood_")+Name;
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
    const auto* Render=Mesh?Mesh->GetRenderData():nullptr;
    const auto* DF=Render&&Render->LODResources.Num()>0?Render->LODResources[0].DistanceFieldData:nullptr;
    if(!Mesh||Mesh->IsCompiling()||Mesh->IsNaniteAssembly()||Mesh->GetNaniteSettings().bEnabled||!DF||DF->bAsyncBuilding||!DF->IsValid()||Mesh->GetStaticMaterials().Num()!=1)return nullptr;
    const UMaterialInterface* Mat=Mesh->GetMaterial(0);
    const FString Bark=FString::Printf(TEXT("/Game/Megaplant_Library/Tree_%s/Materials/MI_%s_Bark_01.MI_%s_Bark_01"),*Species,*Species,*Species);
    const FString Derived=FString::Printf(TEXT("/Game/Foundry/StudioWoodOcclusion/MI_Wood_MI_%s_Bark_01.MI_Wood_MI_%s_Bark_01"),*Species,*Species);
    if(!Mat||Mat->GetBlendMode()!=BLEND_Opaque||(Mat->GetPathName()!=Bark&&Mat->GetPathName()!=Derived))return nullptr;
    const FBox Bounds=Mesh->GetBoundingBox(),Original=Skin.GetBounds().GetBox(),Envelope=Original.ExpandBy(10.);
    if(!Bounds.IsValid||!Original.IsValid||!Envelope.IsInsideOrOn(Bounds.Min)||!Envelope.IsInsideOrOn(Bounds.Max)||Mesh->GetNumTriangles(0)<=1000)return nullptr;
    auto* C=NewObject<UHierarchicalInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    C->ComponentTags.Add(TEXT("StudioWoodIndirectCarrier"));C->SetStaticMesh(Mesh);
    C->SetRenderInMainPass(true);C->SetRenderInDepthPass(false);C->SetHiddenInGame(true);C->bCastHiddenShadow=false;
    C->SetVisibleInRayTracing(false);C->SetAffectDynamicIndirectLighting(true);C->SetAffectIndirectLightingWhileHidden(true);C->SetAffectDistanceFieldLighting(true);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);C->SetGenerateOverlapEvents(false);
    C->SetCastShadow(true);C->SetEvaluateWorldPositionOffset(false);C->SetCullDistances(17000,23000);
    return C;
#else
    return nullptr;
#endif
}
inline void ReadStudioWoodRepresentation(AActor& Site,const FString& Stage)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(!WoodOcclusionRequested())return;
    int32 Count=0,DF=0,Lumen=0,Hidden=0,NoDepth=0,NoRT=0,Indirect=0,NoShadow=0,NoCollision=0,Missing=0;
    TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Components(&Site);
    for(const auto* C:Components)if(C&&C->ComponentHasTag(TEXT("StudioWoodIndirectCarrier"))){
        const int32 N=C->GetInstanceCount();Count+=N;
        const auto* P=C->GetSceneProxy();if(!P){Missing+=N;continue;}
        if(P->SupportsDistanceFieldRepresentation()&&P->HasDistanceFieldRepresentation())DF+=N;
        if(P->IsVisibleInLumenScene())Lumen+=N;
        if(!P->IsDrawnInGame())Hidden+=N;if(!P->ShouldRenderInDepthPass())NoDepth+=N;if(!P->IsVisibleInRayTracing())NoRT+=N;
        if(P->AffectsDynamicIndirectLighting()&&P->AffectsIndirectLightingWhileHidden())Indirect+=N;
        if(!P->CastsHiddenShadow())NoShadow+=N;if(C->GetCollisionEnabled()==ECollisionEnabled::NoCollision)NoCollision+=N;
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WOOD_REPRESENTATION stage=%s count=%d actual_df=%d lumen=%d hidden=%d no_depth=%d no_rt=%d indirect=%d no_hidden_shadow=%d no_collision=%d missing=%d"),*Stage,Count,DF,Lumen,Hidden,NoDepth,NoRT,Indirect,NoShadow,NoCollision,Missing);
#endif
}
}
