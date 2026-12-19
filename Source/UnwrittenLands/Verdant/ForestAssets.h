#pragma once
#include "Arbor/Broadleaf.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

namespace Verdant::Wildwood
{
inline FString ForestPath(const FString& Name)
{
    return FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Arbor/%s.%s"),*Name,*Name);
}
inline FString TreeMesh(unsigned Code,const Arbor::Stand::CrownMesh* Crown)
{
    if (Crown) return FString::Printf(TEXT("SM_Broadleaf_%s"),UTF8_TO_TCHAR(Crown->Name));
    if (Code==202) return TEXT("SM_SugarMapleCove_Vault");
    const auto* Row=Arbor::Stand::MeshFor(Code);
    return FString::Printf(TEXT("SM_%s_%s"),UTF8_TO_TCHAR(Row->MeshStem),UTF8_TO_TCHAR(Row->Variant));
}

// Keep one handle through the build. There is no callback that can outlive
// the island. The synchronous resolver still checks every required asset.
inline TSharedPtr<FStreamableHandle> PrefetchTrees()
{
    TArray<FSoftObjectPath> Paths;
    Paths.Emplace(ForestPath(TEXT("M_RedSpruceCove")));
    for (unsigned Code:{101u,102u,103u,201u,202u,203u,301u,302u})
        Paths.Emplace(ForestPath(TreeMesh(Code,nullptr)));
    for (const auto& Crown:Arbor::Stand::Broadleaf)
        Paths.Emplace(ForestPath(TreeMesh(Crown.Code,&Crown)));
    return UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
}
}
