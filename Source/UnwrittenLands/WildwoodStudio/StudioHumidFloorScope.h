#pragma once
#include "StudioRoute.h"
#include "Misc/App.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
namespace WildwoodStudio {
inline constexpr TCHAR HumidFloorMaster[]=TEXT("/Game/Foundry/StudioTerrain/HumidForestFloor/M_WildwoodStudioHumidForestFloor.M_WildwoodStudioHumidForestFloor");
inline bool HumidFloorScope(const TCHAR* Args){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Dir,Transport,EVText,Value;float EV=0.f;
    if(LocalPreviewRequested()||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("StudioHumidForestFloorTrial"))||
       FParse::Value(Args,TEXT("StudioHumidForestFloorTrial="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir)||
       !FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
       !FParse::Value(Args,TEXT("StudioFixedEV="),EVText)||!LexTryParseString(EV,*EVText)||!FMath::IsNearlyEqual(EV,-4.614979f,.0001f))return false;
    FPaths::NormalizeDirectoryName(Dir);
    if(FPaths::IsRelative(Dir)||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
       !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-HumidFloor-")))return false;
    for(const TCHAR* F:{TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioGroundTrial"),TEXT("WildwoodStudioCoverage"),TEXT("StudioCC0Production"),TEXT("StudioReferenceVolume"),TEXT("StudioLightingReadback"),TEXT("StudioSeatWitness"),TEXT("StudioGroundFootprintWitness"),TEXT("StudioGroundLifeWitness"),TEXT("StudioHydraulicWitness"),TEXT("StudioHydraulicCloseWitness"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("RenderOffscreen"),TEXT("SaveToUserDir")})if(!FParse::Param(Args,F))return false;
    for(const TCHAR* F:{TEXT("StudioShadeCoverageTrial"),TEXT("StudioShadeUnderstoryTrial"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioGroundWeightsA"),TEXT("StudioGroundWeightsB"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioDuffBedsMaterial"),TEXT("StudioDuffBedsGeometry"),TEXT("StudioDuffTileableRockTrial"),TEXT("StudioDuffHabitatOpticsWitness"),TEXT("StudioDuffHabitatOpticsTrial"),TEXT("StudioPhotographicReliefTrial"),TEXT("StudioTileableRockTrial"),TEXT("StudioTileableRockWitness"),TEXT("StudioSteepSlopeMaterial"),TEXT("StudioSteepSlopeMaterialV2"),TEXT("StudioSteepSlopeMaterialV3"),TEXT("StudioSlopeFaceWitness"),TEXT("StudioRockShelfReliefTrial"),TEXT("StudioShelfTileableRockPair"),TEXT("StudioSlopeShelves"),TEXT("StudioGroundArtTrial"),TEXT("StudioLitterDrifts"),TEXT("StudioMossColonies"),TEXT("StudioCanopyGroundResponse"),TEXT("StudioCanopyTransect"),TEXT("StudioVendorGrassTrial"),TEXT("StudioVendorGrassDenseTrial"),TEXT("StudioVendorGrassMeadowTrial"),TEXT("StudioHanamiYoshinoTrial"),TEXT("StudioHanamiWalk"),TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioGrassSwardPilot"),TEXT("StudioGrassSwardLush"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioHanamiSourceStudy"),TEXT("StudioMixedForestWalk"),TEXT("StudioOakCohort"),TEXT("StudioPveGapSurvey"),TEXT("StudioMaterialMatched"),TEXT("StudioSurfaceReadback"),TEXT("StudioReferenceGrade"),TEXT("StudioReferenceKey"),TEXT("StudioHighlightContrastTrial"),TEXT("StudioDirectKeyTrial"),TEXT("StudioWaveActionPreview"),TEXT("StudioWaterWeatherWitness"),TEXT("StudioWaterGustSeries")})if(FParse::Param(Args,F))return false;
    return !FParse::Value(Args,TEXT("StudioMaterialBuffer="),Value)&&!FParse::Value(Args,TEXT("StudioSlopeDiagnosticMode="),Value)&&!FParse::Value(Args,TEXT("StudioSlopeDiagnosticSequence="),Value);
#else
    return false;
#endif
}
}
