#include "StudioWoodReadback.h"
#include "Engine/StaticMesh.h"
#include "Engine/NaniteAssemblyData.h"
#include "StaticMeshResources.h"
#include "DistanceFieldAtlas.h"

bool UStudioWoodReadback::VerifyWoodSourceBuildSettings(UStaticMesh* Mesh)
{
#if WITH_EDITOR
    if(!Mesh||!Mesh->GetPathName().StartsWith(TEXT("/Game/Foundry/StudioWoodOcclusion/SM_Wood_"))||Mesh->GetNumSourceModels()!=1)return false;
    const auto& Settings=Mesh->GetSourceModel(0).BuildSettings;
    const bool Valid=FMath::IsNearlyEqual(Settings.DistanceFieldResolutionScale,1.f,1.e-6f)&&!Settings.bGenerateDistanceFieldAsIfTwoSided;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WOOD_SOURCE_BUILD asset=%s scale=%.6f two_sided=%d valid=%d"),*Mesh->GetPathName(),Settings.DistanceFieldResolutionScale,int32(Settings.bGenerateDistanceFieldAsIfTwoSided),int32(Valid));
    return Valid;
#else
    return false;
#endif
}
bool UStudioWoodReadback::VerifyWoodDistanceField(UStaticMesh* Mesh)
{
    if(!VerifyWoodSourceBuildSettings(Mesh)||Mesh->IsNaniteAssembly()||Mesh->GetNaniteSettings().NaniteAssemblyData.Nodes.Num()!=0)return false;
    const auto* Render=Mesh->GetRenderData();
    const auto* DF=Render&&Render->LODResources.Num()>0?Render->LODResources[0].DistanceFieldData:nullptr;
    const bool Valid=DF&&!DF->bAsyncBuilding&&DF->IsValid()&&!Mesh->IsCompiling()&&!DF->bMostlyTwoSided&&DF->AlwaysLoadedMip.Num()>0;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WOOD_NATIVE_DF asset=%s valid=%d actual_bytes=%d triangles=%d"),*Mesh->GetPathName(),int(Valid),DF?DF->AlwaysLoadedMip.Num():0,int(Mesh->GetNumTriangles(0)));
    return Valid;
}
