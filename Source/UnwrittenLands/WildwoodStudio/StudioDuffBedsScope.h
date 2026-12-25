#pragma once
#include "StudioRoute.h"
#include "Misc/App.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
namespace WildwoodStudio {
inline bool DuffBedsScope(const TCHAR* Line){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Dir;
    if(LocalPreviewRequested()||!FApp::IsUnattended()||!FParse::Value(Line,TEXT("UserDir="),Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);
    if(!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-DuffBeds-")))return false;
    for(const TCHAR* Flag:{TEXT("WildwoodStudioGroundTrial"),TEXT("WildwoodStudioProject"),TEXT("SaveToUserDir"),TEXT("WaymarkTest"),TEXT("RenderOffscreen"),TEXT("WildwoodStudioCoverage"),TEXT("StudioSeatWitness"),TEXT("StudioGroundLifeWitness"),TEXT("StudioCC0Production"),TEXT("StudioReferenceVolume")})if(!FParse::Param(Line,Flag))return false;
    for(const TCHAR* Flag:{TEXT("StudioLitterDrifts"),TEXT("StudioWaveActionPreview"),TEXT("StudioWaveActionLinearSeed"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioSteepSlopeMaterial"),TEXT("StudioSteepSlopeMaterialV2"),TEXT("StudioSteepSlopeMaterialV3"),TEXT("StudioTileableRockTrial"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioRockShelfReliefTrial"),TEXT("StudioSlopePockets"),TEXT("StudioGroundArtTrial"),TEXT("StudioBermudaNearTrial"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioMossColonies")})if(FParse::Param(Line,Flag))return false;
    FString Buffer;if(FParse::Value(Line,TEXT("StudioMaterialBuffer="),Buffer)&&Buffer!=TEXT("Lit"))return false;
    return true;
#else
    return false;
#endif
}
}
