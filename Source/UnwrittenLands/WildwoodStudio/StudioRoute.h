#pragma once
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace WildwoodStudio {
inline constexpr TCHAR Level[]=TEXT("/Game/UnwrittenLands/Worlds/Maps/L_Windward");
inline constexpr TCHAR Option[]=TEXT("WildwoodStudio01");
// This route is admitted only inside the dedicated D: project profile.
// Never admit an ordinary player profile, network session or arbitrary UserDir.
inline bool ProjectEnabled(const UWorld* World)
{
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    if(!World||World->GetNetMode()!=NM_Standalone||!World->IsGameWorld()||
       !World->GetMapName().EndsWith(TEXT("L_Windward"))||
       !FParse::Param(Args,TEXT("WildwoodStudioProject"))||
       !FParse::Param(Args,TEXT("SaveToUserDir"))||
       !FParse::Value(Args,TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);
    const FString Root=TEXT("D:/UnwrittenLands");
    const FString Name=FPaths::GetCleanFilename(Dir);
    const bool Dedicated=FPaths::IsSamePath(Dir,Root/TEXT("StudioPlayerProfile"))||
       (Name.StartsWith(TEXT("WayfinderTest-Studio-"))&&FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests")));
    return Dedicated&&FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir);
}
inline bool Visiting(const UWorld* World){return ProjectEnabled(World)&&World->URL.HasOption(Option);}
}
