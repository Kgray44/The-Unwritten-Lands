#pragma once
#include "Terra/CoveArrival.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace Verdant::CoveSelection
{
using FEntry=Terra::Valley::Arrival::Trial;
inline constexpr auto& Published=Terra::Valley::Arrival::Candidates[0];
static_assert(Published.Seed==1166 && Published.Digest==0x13780f7cu);

// Never reinterpret an existing journey. Admit one extra geography only
// through the guarded, offscreen book on its own disposable save root.
inline const FEntry& Menu()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Cmd=FCommandLine::Get();
    const bool A=FParse::Param(Cmd,TEXT("CoveMenu31"));
    const bool B=FParse::Param(Cmd,TEXT("CoveMenu109"));
    if (A==B || !FApp::IsUnattended() || FParse::Param(Cmd,TEXT("VerdantGenesis")) ||
        FParse::Param(Cmd,TEXT("CoveWest")) || FParse::Param(Cmd,TEXT("CoveSupports")) ||
        FParse::Param(Cmd,TEXT("HomesteadTrial")) || FParse::Param(Cmd,TEXT("IngenuityField")))
        return Published;
    for (const TCHAR* Option:{TEXT("CoveMenuReview"),TEXT("BookRoute"),TEXT("WaymarkTest"),
         TEXT("RenderOffscreen"),TEXT("SaveToUserDir"),TEXT("CovePassage")})
        if (!FParse::Param(Cmd,Option)) return Published;
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
    FString Dir;
    if (Root.IsEmpty() || FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty() ||
        !FParse::Value(Cmd,TEXT("UserDir="),Dir) ||
        !FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests")) ||
        !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("BookRoute-")) ||
        !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir))
        return Published;
    const auto* Choice=Terra::Valley::Arrival::Find({A ? 31u : 109u,512.,84.},Terra::Valley::Recipe);
    if (Choice) return *Choice;
#endif
    return Published;
}

inline const FEntry* ForSeed(int32 Seed)
{
    if (uint32(Seed)==Published.Seed) return &Published;
    const auto& Extra=Menu();
    return uint32(Seed)==Extra.Seed ? &Extra : nullptr;
}

inline bool Matches(int32 Seed,uint32 Digest)
{
    const auto* Entry=ForSeed(Seed);
    return Entry && Entry->Digest==Digest;
}
}
