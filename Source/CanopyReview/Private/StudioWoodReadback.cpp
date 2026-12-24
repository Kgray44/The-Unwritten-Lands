#include "StudioWoodReadback.h"
#include "Engine/StaticMesh.h"
#include "Engine/NaniteAssemblyData.h"
#include "StaticMeshResources.h"
#include "DistanceFieldAtlas.h"

bool UStudioWoodReadback::VerifyWoodDistanceField(UStaticMesh* Mesh)
{
    if(!Mesh||!Mesh->GetPathName().StartsWith(TEXT("/Game/Foundry/StudioWoodOcclusion/SM_Wood_"))||Mesh->IsNaniteAssembly()||Mesh->GetNaniteSettings().NaniteAssemblyData.Nodes.Num()!=0)return false;
    const auto* Render=Mesh->GetRenderData();
    const auto* DF=Render&&Render->LODResources.Num()>0?Render->LODResources[0].DistanceFieldData:nullptr;
    const bool Valid=DF&&!DF->bAsyncBuilding&&DF->IsValid()&&!Mesh->IsCompiling()&&!DF->bMostlyTwoSided&&DF->AlwaysLoadedMip.Num()>0;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WOOD_NATIVE_DF asset=%s valid=%d actual_bytes=%d triangles=%d"),*Mesh->GetPathName(),int(Valid),DF?DF->AlwaysLoadedMip.Num():0,int(Mesh->GetNumTriangles(0)));
    return Valid;
}
