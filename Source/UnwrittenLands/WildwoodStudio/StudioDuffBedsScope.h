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
    for(const TCHAR* Flag:{TEXT("StudioLitterDrifts"),TEXT("StudioPveGapSurvey"),TEXT("StudioWaveActionPreview"),TEXT("StudioWaveActionLinearSeed"),TEXT("StudioWaveActionCPUStudy"),TEXT("StudioWaveActionSteadyControl"),TEXT("StudioBermudaConformingSward"),TEXT("StudioVendorGrassTrial"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioSteepSlopeMaterial"),TEXT("StudioSteepSlopeMaterialV2"),TEXT("StudioSteepSlopeMaterialV3"),TEXT("StudioTileableRockTrial"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioRockShelfReliefTrial"),TEXT("StudioSlopePockets"),TEXT("StudioGroundArtTrial"),TEXT("StudioBermudaNearTrial"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioMossColonies")})if(FParse::Param(Line,Flag))return false;
    FString Buffer;if(FParse::Value(Line,TEXT("StudioMaterialBuffer="),Buffer)&&Buffer!=TEXT("Lit")&&!FParse::Param(Line,TEXT("StudioDuffHabitatOpticsWitness")))return false;
    return true;
#else
    return false;
#endif
}

inline bool DuffHabitatOpticsScope(const TCHAR* Line){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Dir,Transport,Buffer,EVText;float EV=0.f;
    if(!DuffBedsScope(Line)||!FParse::Param(Line,TEXT("StudioDuffHabitatOpticsWitness"))||
        !FParse::Param(Line,TEXT("StudioDuffBedsMaterial"))||!FParse::Param(Line,TEXT("StudioDuffTileableRockTrial"))||
        !FParse::Value(Line,TEXT("UserDir="),Dir)||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-DuffBeds-HabitatOptics-"))||
        !FParse::Value(Line,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
        !FParse::Value(Line,TEXT("StudioFixedEV="),EVText)||!LexTryParseString(EV,*EVText)||!FMath::IsNearlyEqual(EV,-4.614979f,.0001f)||
        !FParse::Value(Line,TEXT("StudioMaterialBuffer="),Buffer)||(Buffer!=TEXT("Lit")&&Buffer!=TEXT("BaseColor")&&Buffer!=TEXT("WorldNormal")&&Buffer!=TEXT("Roughness")))return false;
    for(const TCHAR* Flag:{TEXT("StudioMaterialMatched"),TEXT("StudioSurfaceReadback"),TEXT("StudioLightingReadback")})
        if(!FParse::Param(Line,Flag))return false;
    for(const TCHAR* Flag:{TEXT("StudioDuffBedsGeometry"),TEXT("StudioPhotographicReliefWitness"),TEXT("StudioPhotographicReliefTrial"),TEXT("StudioPhotographicReliefUVRebase"),TEXT("StudioHydraulicWitness"),TEXT("StudioHydraulicCloseWitness"),TEXT("StudioTileableRockWitness"),TEXT("StudioSlopeFaceWitness"),TEXT("StudioGroundWeatherWitness"),TEXT("StudioWaterWeatherWitness"),TEXT("StudioWaterGustSeries"),TEXT("StudioGroundWetFilmWitness"),TEXT("StudioDirectKeyWitness"),TEXT("StudioHighlightContrastWitness"),TEXT("StudioTransportSequence")})
        if(FParse::Param(Line,Flag))return false;
    return true;
#else
    return false;
#endif
}
inline constexpr TCHAR DuffHabitatMaster[]=TEXT("/Game/Foundry/StudioTerrain/DuffHabitatOptics/M_WildwoodStudioDuffHabitatOptics.M_WildwoodStudioDuffHabitatOptics");
// Separate full-eight-region material-only comparison, not the old matched
// slope-buffer route (which intentionally omits hydraulic geography).
inline bool DuffTileableRockComparisonScope(const TCHAR* Line){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(FParse::Param(Line,TEXT("StudioDuffHabitatOpticsWitness")))return DuffHabitatOpticsScope(Line);
    FString Dir,Transport,EVText;float EV=0.f;
    if(!DuffBedsScope(Line)||!FParse::Param(Line,TEXT("StudioDuffBedsMaterial"))||
       FParse::Param(Line,TEXT("StudioDuffBedsGeometry"))||
       !FParse::Value(Line,TEXT("UserDir="),Dir)||!FParse::Value(Line,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
       !FParse::Value(Line,TEXT("StudioFixedEV="),EVText)||!LexTryParseString(EV,*EVText)||!FMath::IsNearlyEqual(EV,-4.614979f,.0001f))return false;
    FPaths::NormalizeDirectoryName(Dir);
    const FString Name=FPaths::GetCleanFilename(Dir);
    const bool Photo=FParse::Param(Line,TEXT("StudioPhotographicReliefWitness"));
    if(Photo?!Name.StartsWith(TEXT("WayfinderTest-Studio-Coverage-DuffBeds-PhotoRelief-TileableRock-")):
              !Name.StartsWith(TEXT("WayfinderTest-Studio-Coverage-DuffBeds-TileableRock-")))return false;
    const bool Trial=FParse::Param(Line,TEXT("StudioDuffTileableRockTrial"));
    if(!Name.EndsWith(Trial?TEXT("-DuffTileable"):TEXT("-DuffAtlas")))return false;
    for(const TCHAR* Flag:{TEXT("StudioHydraulicWitness"),TEXT("StudioHydraulicCloseWitness"),TEXT("StudioGroundFootprintWitness"),TEXT("StudioSlopeFaceWitness"),TEXT("StudioLightingReadback")})
        if(!FParse::Param(Line,Flag))return false;
    for(const TCHAR* Flag:{TEXT("StudioMaterialMatched"),TEXT("StudioSurfaceReadback"),TEXT("StudioTileableRockWitness"),TEXT("StudioShelfTileableRockPair"),TEXT("StudioSlopeShelves"),TEXT("StudioCanopyGroundResponse"),TEXT("StudioRockShelfSiteWitness")})
        if(FParse::Param(Line,Flag))return false;
    FString B;if(FParse::Value(Line,TEXT("StudioMaterialBuffer="),B)||FParse::Value(Line,TEXT("StudioSlopeDiagnosticMode="),B)||FParse::Value(Line,TEXT("StudioSlopeDiagnosticSequence="),B))return false;
    return true;
#else
    return false;
#endif
}
inline bool DuffTileableRockScope(const TCHAR* Line){
    return FParse::Param(Line,TEXT("StudioDuffTileableRockTrial"))&&DuffTileableRockComparisonScope(Line);
}
inline constexpr TCHAR DuffTileableMaster[]=TEXT("/Game/Foundry/StudioTerrain/DuffTileableRock/M_WildwoodStudioGroundDuffTileableRock.M_WildwoodStudioGroundDuffTileableRock");
inline constexpr TCHAR DuffTileablePhotoMaster[]=TEXT("/Game/Foundry/StudioTerrain/DuffTileableRock/M_WildwoodStudioGroundPhotoReliefUVTileableRock.M_WildwoodStudioGroundPhotoReliefUVTileableRock");
}
