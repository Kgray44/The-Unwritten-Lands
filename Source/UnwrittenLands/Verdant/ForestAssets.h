#pragma once
#include "Arbor/Broadleaf.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Arbor/Leader.h"
#include "Arbor/Folia.h"
#endif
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
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// Qualification only, with the same parent, transform, carrier and weather.
inline const uint32* StudyMesh(unsigned Code,const Arbor::Stand::CrownMesh* Crown,FString& Name)
{
    const auto* Line=FCommandLine::Get();
    if (!FApp::IsUnattended() || !FParse::Param(Line,TEXT("RenderOffscreen")) ||
        !FParse::Param(Line,TEXT("WaymarkTest")) || !FParse::Param(Line,TEXT("SaveToUserDir"))) return nullptr;
    if (Code<200 && FParse::Param(Line,TEXT("WildwoodLeader")))
    {
        if (const auto* Tree=Arbor::Stand::LeaderFor(Code))
        {
            Name=UTF8_TO_TCHAR(Tree->Mesh);
            return Tree->Triangles;
        }
    }
    if (Code>=200 && FParse::Param(Line,TEXT("WildwoodFolia")))
    {
        if (const auto* Tree=Arbor::Stand::FoliaFor(Code,Crown ? Crown->Slot : 0u))
        {
            Name=FString::Printf(TEXT("SM_Folia_%s"),UTF8_TO_TCHAR(Tree->Name));
            return Tree->Triangles;
        }
    }
    return nullptr;
}
#endif

inline TSharedPtr<FStreamableHandle> PrefetchTrees()
{
    TArray<FSoftObjectPath> Paths;
    Paths.Emplace(ForestPath(TEXT("M_RedSpruceCove")));
    auto Add=[&](unsigned Code,const Arbor::Stand::CrownMesh* Crown)
    {
        Paths.Emplace(ForestPath(TreeMesh(Code,Crown)));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        FString Candidate;
        if (StudyMesh(Code,Crown,Candidate)) Paths.Emplace(ForestPath(Candidate));
#endif
    };
    for (unsigned Code:{101u,102u,103u,201u,202u,203u,301u,302u}) Add(Code,nullptr);
    for (const auto& Crown:Arbor::Stand::Broadleaf) Add(Crown.Code,&Crown);
    return UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
}
}
