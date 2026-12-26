#pragma once
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "StudioReviewedPreviewNative.h"
#include "StudioHanamiAttendedPreview.h"
#include "StudioHanamiPreview02Native.h"

namespace WildwoodStudio {
inline constexpr TCHAR Level[]=TEXT("/Game/UnwrittenLands/Worlds/Maps/L_Windward");
inline constexpr TCHAR Option[]=TEXT("WildwoodStudio01");
inline constexpr TCHAR HanamiOption[]=TEXT("HanamiStudio01");
// This route is admitted only inside the dedicated D: project profile.
// Never admit an ordinary player profile, network session or arbitrary UserDir.
inline bool PveGapSurveyRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioPveGapSurvey"));}
inline bool PveGapSurveyCommandScope()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Dir,Value;
    if(!PveGapSurveyRequested()||!FApp::IsUnattended()||ReviewedV2Requested()||FParse::Param(Args,TEXT("StudioLocalPreviewV1"))||
       FParse::Value(Args,TEXT("StudioPveGapSurvey="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    for(const TCHAR* F:{TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioCoverage"),TEXT("StudioSeatWitness"),TEXT("StudioCC0Production"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("RenderOffscreen"),TEXT("SaveToUserDir")})if(!FParse::Param(Args,F))return false;
    for(const TCHAR* F:{TEXT("StudioPveMidstoryPilot"),TEXT("StudioShrub03OpticalWitness"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioGroundArtTrial"),TEXT("StudioBermudaNearTrial"),TEXT("StudioGroundAccentMacro"),TEXT("StudioRockShelfReliefTrial"),TEXT("StudioRockShelfSiteWitness"),TEXT("StudioCanopyTransect"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioTransportSequence"),TEXT("StudioWaterGustSeries"),TEXT("StudioHydraulicWitness"),TEXT("StudioGroundArtVariations"),TEXT("StudioBermudaOrganicBeds"),TEXT("StudioBermudaFeatheredBeds"),TEXT("StudioOpenBladeGap"),TEXT("StudioBermudaMeasuredPacking"),TEXT("StudioBermudaOpticalWitness"),TEXT("StudioSlopePockets"),TEXT("StudioMossColonies"),TEXT("StudioGrassSwardLush"),TEXT("StudioGrassSwardPilot"),TEXT("StudioCanopyGroundResponse"),TEXT("StudioFernNaturalScale"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioGroundWeightsA"),TEXT("StudioGroundWeightsB"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioTileableRockTrial"),TEXT("StudioShelfTileableRockPair"),TEXT("StudioMaterialMatched"),TEXT("StudioGroundAccentMotion"),TEXT("StudioLeafTintWitness"),TEXT("StudioWaterWeatherWitness"),TEXT("StudioDuffHabitatOpticsWitness"),TEXT("StudioDuffHabitatOpticsTrial"),TEXT("StudioWaveActionPreview"),TEXT("StudioWaveActionGpuTrial"),TEXT("StudioWaveActionGpuSteady"),TEXT("StudioWaveActionLinearSeed"),TEXT("StudioWaveActionCPUStudy"),TEXT("StudioWaveActionSteadyControl"),TEXT("StudioBermudaMediumSward"),TEXT("StudioBermudaConformingSward"),TEXT("StudioVendorGrassTrial"),TEXT("StudioPhotographicReliefTrial"),TEXT("StudioPhotographicReliefWitness"),TEXT("StudioDuffTileableRockTrial")})if(FParse::Param(Args,F))return false;
    FPaths::NormalizeDirectoryName(Dir);
    return !FPaths::IsRelative(Dir)&&FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-PveGapSurvey-"));
#else
    return false;
#endif
}
inline bool HanamiOakMarginRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02OakMargin"));}
inline bool OakCohortRequested(){return HanamiOakMarginRequested()||FParse::Param(FCommandLine::Get(),TEXT("StudioOakCohort"));}
inline bool OakCohortCommandScope()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Dir,Value;
    if(HanamiOakMarginRequested()){
        if(FParse::Param(Args,TEXT("StudioOakCohort"))||FParse::Value(Args,TEXT("StudioOakCohort="),Value)||
           FParse::Value(Args,TEXT("StudioHanamiPreview02OakMargin="),Value)||!FApp::IsUnattended()||
           !HanamiPreview02Scope()||!HanamiPreview02RichMapComposite()||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
        FPaths::NormalizeDirectoryName(Dir);
        return !FPaths::IsRelative(Dir)&&FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&
          FPaths::GetCleanFilename(Dir).Contains(TEXT("-OakMargin-"),ESearchCase::CaseSensitive);
    }
    if(!OakCohortRequested()||!FApp::IsUnattended()||ReviewedV2Requested()||FParse::Param(Args,TEXT("StudioLocalPreviewV1"))||
       FParse::Value(Args,TEXT("StudioOakCohort="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    for(const TCHAR* F:{TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioCoverage"),TEXT("StudioSeatWitness"),TEXT("StudioCC0Production"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("RenderOffscreen"),TEXT("SaveToUserDir")})if(!FParse::Param(Args,F))return false;
    for(const TCHAR* F:{TEXT("StudioPveGapSurvey"),TEXT("StudioWoodOcclusionTrial"),TEXT("StudioLeafTintWitness"),TEXT("StudioHanamiSourceStudy"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioVendorGrassTrial"),TEXT("StudioVendorGrassDenseTrial"),TEXT("StudioVendorGrassMeadowTrial"),TEXT("StudioHumidForestFloorTrial"),TEXT("StudioGroundArtTrial"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioShrub03OpticalWitness"),TEXT("StudioControlledGustStrong"),TEXT("StudioWaveActionPreview")})if(FParse::Param(Args,F))return false;
    FPaths::NormalizeDirectoryName(Dir);
    return !FPaths::IsRelative(Dir)&&FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-OakCohort-"));
#else
    return false;
#endif
}
inline bool HanamiMappedV7Requested(){return HanamiPreview02Scope()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiMappedV7"));}
inline bool HanamiMappedV6Requested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiMappedV6"));}
inline bool HanamiMappedV5Requested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiMappedV5"));}
inline bool HanamiMappedV4Requested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiMappedV4"));}
inline bool HanamiMappedV3Requested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiMappedV3"));}
inline bool HanamiMappedV2Requested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiMappedV2"));}
inline bool HanamiYoshinoRequested(){return HanamiPreview02Scope()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiYoshinoTrial"));}
inline bool HanamiBCRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiYoshinoBCTrial"));}
inline bool HanamiIndyAdultRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiIndyAdultTrial"));}
inline bool HanamiYoshinoCommandScope()
{
    if(HanamiPreview02Requested())return HanamiPreview02Scope();
    if(HanamiAttendedPreviewRequested())return HanamiAttendedPreviewCommandScope();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Dir,Value;
    if(!HanamiYoshinoRequested()||(HanamiMappedV7Requested()&&(HanamiMappedV2Requested()||HanamiMappedV3Requested()||HanamiMappedV4Requested()||HanamiMappedV5Requested()||HanamiMappedV6Requested()))||(HanamiMappedV6Requested()&&(HanamiMappedV2Requested()||HanamiMappedV3Requested()||HanamiMappedV4Requested()||HanamiMappedV5Requested()))||((HanamiMappedV2Requested()&&HanamiMappedV3Requested())||(HanamiMappedV4Requested()&&(HanamiMappedV2Requested()||HanamiMappedV3Requested()))||(HanamiMappedV5Requested()&&(HanamiMappedV2Requested()||HanamiMappedV3Requested()||HanamiMappedV4Requested())))||!FApp::IsUnattended()||ReviewedV2Requested()||FParse::Param(Args,TEXT("StudioLocalPreviewV1"))||
       FParse::Value(Args,TEXT("StudioHanamiYoshinoTrial="),Value)||FParse::Value(Args,TEXT("StudioHanamiMappedV2="),Value)||FParse::Value(Args,TEXT("StudioHanamiMappedV3="),Value)||FParse::Value(Args,TEXT("StudioHanamiMappedV4="),Value)||FParse::Value(Args,TEXT("StudioHanamiMappedV5="),Value)||FParse::Value(Args,TEXT("StudioHanamiMappedV6="),Value)||FParse::Value(Args,TEXT("StudioHanamiMappedV7="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    for(const TCHAR* F:{TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioCoverage"),TEXT("StudioSeatWitness"),TEXT("StudioCC0Production"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("RenderOffscreen"),TEXT("SaveToUserDir"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioHanamiWalk"),TEXT("StudioHydraulicWitness")})if(!FParse::Param(Args,F))return false;
    for(const TCHAR* F:{TEXT("StudioHanamiSourceStudy"),TEXT("StudioMixedForestWalk"),TEXT("StudioOakCohort"),TEXT("StudioPveGapSurvey"),TEXT("StudioWoodOcclusionTrial"),TEXT("StudioLeafTintWitness"),TEXT("StudioVendorGrassTrial"),TEXT("StudioVendorGrassDenseTrial"),TEXT("StudioVendorGrassMeadowTrial"),TEXT("StudioHumidForestFloorTrial"),TEXT("StudioGroundArtTrial"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioControlledGustStrong"),TEXT("StudioWaveActionPreview")})if(FParse::Param(Args,F))return false;
    FPaths::NormalizeDirectoryName(Dir);
    return !FPaths::IsRelative(Dir)&&FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-"));
#else
    return false;
#endif
}
// A separate explicit same-world V7 BC age/cohort comparison, never attended.
inline bool HanamiCGapRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiYoshinoCGapTrial"));}
inline bool HanamiBCScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 const TCHAR* Args=FCommandLine::Get();FString Dir,Value;
 if(!HanamiBCRequested()||!HanamiYoshinoCommandScope()||!HanamiMappedV7Requested()||HanamiPreview02Requested()||HanamiAttendedPreviewRequested()||
    !FParse::Param(Args,TEXT("StudioHanamiNaturalPassageTrial"))||FParse::Value(Args,TEXT("StudioHanamiYoshinoBCTrial="),Value)||FParse::Value(Args,TEXT("StudioHanamiWholeFloorGeometry="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
 FPaths::NormalizeDirectoryName(Dir);
 if(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-BCGrowth-"),ESearchCase::CaseSensitive))return false;
 for(const TCHAR* Flag:{TEXT("StudioHanamiIndyAdultTrial"),TEXT("StudioHanamiSpringHabitatV8"),TEXT("StudioHanamiMeadowV9"),TEXT("StudioHanamiUnderstoryGuildTrial"),TEXT("StudioHanamiBeachRoseTrial"),TEXT("StudioHanamiThe8CResearch"),TEXT("StudioHanamiWholeFloorGeometry"),TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioHanamiGeographySurvey"),TEXT("StudioHanamiAsyncLongWalk"),TEXT("StudioWoodOcclusionTrial"),TEXT("StudioLeafTintWitness"),
    TEXT("StudioHanamiDecorativeCloverPocketTrial"),TEXT("StudioHanamiCloverSiteSurvey"),TEXT("StudioHanamiCloverKnownSite"),TEXT("StudioHanamiPhysicalGroundRelief"),TEXT("StudioHanamiPhysicalMesoRelief"),TEXT("StudioHanamiOpenMeadowWalk"),TEXT("StudioOpenFieldOnly"),TEXT("StudioHanamiBroadField"),TEXT("StudioHanamiMeadowEcotone"),TEXT("StudioHanamiMappedPigment"),TEXT("StudioHanamiHabitatMosaic"),TEXT("StudioHanamiHabitatDuff"),TEXT("StudioHanamiMeadowSurface"),TEXT("StudioHanamiDenseLitter")})
    if(FParse::Param(Args,Flag)||FParse::Value(Args,*(FString(Flag)+TEXT("=")),Value))return false;
 if(HanamiCGapRequested()&&(!FApp::IsUnattended()||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-CGap-"),ESearchCase::CaseSensitive)))return false;
 return true;
#else
 return false;
#endif
}
// V8 is only a ground presentation experiment within the unchanged V7
// named Rosewater recipe, never another destination or ordinary preview.
inline bool HanamiSpringHabitatV8Scope()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Invalid,Dir;
    if(!FParse::Param(Args,TEXT("StudioHanamiSpringHabitatV8"))||FParse::Value(Args,TEXT("StudioHanamiSpringHabitatV8="),Invalid)||
       !HanamiMappedV7Requested()||!HanamiYoshinoCommandScope()||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);
    if(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-V8Habitat-"),ESearchCase::CaseSensitive))return false;
    for(const TCHAR* Flag:{TEXT("StudioHanamiThe8FloorWitness"),TEXT("StudioHanamiGeographySurvey"),TEXT("StudioGrassSwardPilot"),TEXT("StudioGrassSwardLush"),TEXT("StudioShadeUnderstoryTrial"),TEXT("StudioShadeCoverageTrial"),TEXT("StudioFernNaturalScale"),TEXT("StudioCanopyGroundResponse"),TEXT("StudioGroundArtTrial")})
        if(FParse::Param(Args,Flag))return false;
    return true;
#else
    return false;
#endif
}
inline bool HanamiMeadowV9Scope()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Invalid,Dir;
    return FParse::Param(Args,TEXT("StudioHanamiMeadowV9"))&&!FParse::Value(Args,TEXT("StudioHanamiMeadowV9="),Invalid)&&HanamiSpringHabitatV8Scope()&&FParse::Value(Args,TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-V9Meadow-"),ESearchCase::CaseSensitive);
#else
    return false;
#endif
}
inline bool HanamiMeadowIrregularScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Invalid,Dir;
    return FParse::Param(Args,TEXT("StudioHanamiMeadowIrregular"))&&!FParse::Value(Args,TEXT("StudioHanamiMeadowIrregular="),Invalid)&&HanamiMeadowV9Scope()&&FParse::Value(Args,TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-IrregularMeadow-"),ESearchCase::CaseSensitive);
#else
    return false;
#endif
}
inline bool HanamiMeadowEcotoneScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Invalid,Dir;
    return !HanamiAttendedPreviewRequested()&&FApp::IsUnattended()&&!FParse::Param(Args,TEXT("StudioAtmosphereAerosol"))&&!FParse::Value(Args,TEXT("StudioAtmosphereAerosol="),Invalid)&&FParse::Param(Args,TEXT("StudioHanamiMeadowEcotone"))&&!FParse::Value(Args,TEXT("StudioHanamiMeadowEcotone="),Invalid)&&HanamiMeadowIrregularScope()&&FParse::Value(Args,TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-EcotoneMeadow-"),ESearchCase::CaseSensitive);
#else
    return false;
#endif
}
inline bool HanamiOpenMeadowWalkScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Invalid,Dir,MeadowArm,MappedArm;
    const bool MeadowSurface=FParse::Value(Args,TEXT("StudioHanamiMeadowSurface="),MeadowArm);
    const bool Mapped=FParse::Value(Args,TEXT("StudioHanamiMappedPigment="),MappedArm);
    const bool Mosaic=FParse::Param(Args,TEXT("StudioHanamiHabitatMosaic"));
    // The ordinary open-meadow route still rejects all mapped material arms.
    // Only the new explicit green source comparison uses the same existing
    // mosaic scalar=1 in both arms, without a physical overlay or population changes.
    const bool OrdinarySurface=!MeadowSurface&&!FParse::Param(Args,TEXT("StudioHanamiMeadowSurface"))&&!Mapped&&!FParse::Param(Args,TEXT("StudioHanamiMappedPigment"))&&!Mosaic;
    const bool GreenSurface=MeadowSurface&&(MeadowArm==TEXT("control")||MeadowArm==TEXT("candidate"))&&Mapped&&MappedArm==TEXT("candidate")&&Mosaic;
    return (OrdinarySurface||GreenSurface)&&!FParse::Param(Args,TEXT("StudioHanamiPhysicalGroundRelief"))&&
        !HanamiAttendedPreviewRequested()&&FApp::IsUnattended()&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
        FParse::Param(Args,TEXT("StudioHanamiOpenMeadowWalk"))&&!FParse::Value(Args,TEXT("StudioHanamiOpenMeadowWalk="),Invalid)&&
        HanamiMeadowIrregularScope()&&FParse::Param(Args,TEXT("StudioHanamiWalk"))&&FParse::Param(Args,TEXT("StudioHanamiPrimaryDepth"))&&
        FParse::Param(Args,TEXT("StudioHanamiCanonicalEye"))&&!FParse::Param(Args,TEXT("StudioHanamiAsyncLongWalk"))&&
        !FParse::Param(Args,TEXT("StudioHanamiThe8CResearch"))&&!FParse::Param(Args,TEXT("StudioHanamiGeographySurvey"))&&
        !FParse::Param(Args,TEXT("StudioHanamiDecorativeCloverPocketTrial"))&&!FParse::Param(Args,TEXT("StudioHanamiUnderstoryGuildTrial"))&&
        !FParse::Param(Args,TEXT("StudioHanamiBeachRoseTrial"))&&!FParse::Param(Args,TEXT("StudioHanamiHabitatDuff"))&&
        FParse::Value(Args,TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-OpenMeadowWalk-"),ESearchCase::CaseSensitive)&&
        (!GreenSurface||(FPaths::GetCleanFilename(Dir).Contains(TEXT("-MeadowSurface-"))&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-MappedPigment-"))&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-HabitatMosaic-"))));
#else
    return false;
#endif
}
inline bool StudioOpenFieldOnlyScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Value,Dir;
    return HanamiOpenMeadowWalkScope()&&FParse::Param(Args,TEXT("StudioOpenFieldOnly"))&&
        !FParse::Value(Args,TEXT("StudioOpenFieldOnly="),Value)&&FParse::Value(Args,TEXT("UserDir="),Dir)&&
        FPaths::GetCleanFilename(Dir).Contains(TEXT("-OpenFieldOnly-"),ESearchCase::CaseSensitive);
#else
    return false;
#endif
}
inline bool HanamiBroadFieldScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Invalid,Dir;
    return HanamiOpenMeadowWalkScope()&&HanamiMeadowEcotoneScope()&&!FParse::Param(Args,TEXT("StudioHanamiMeadowSurface"))&&!FParse::Value(Args,TEXT("StudioHanamiMeadowSurface="),Invalid)&&!FParse::Param(Args,TEXT("StudioHanamiHabitatMosaic"))&&!FParse::Value(Args,TEXT("StudioHanamiMappedPigment="),Invalid)&&!FParse::Param(Args,TEXT("StudioHanamiPhysicalGroundRelief"))&&FParse::Param(Args,TEXT("StudioHanamiBroadField"))&&
        !FParse::Value(Args,TEXT("StudioHanamiBroadField="),Invalid)&&FParse::Value(Args,TEXT("UserDir="),Dir)&&
        FPaths::GetCleanFilename(Dir).Contains(TEXT("-BroadField-"),ESearchCase::CaseSensitive);
#else
    return false;
#endif
}
inline bool HanamiBroadFieldEnabled(){return HanamiPreview02Has(HanamiPreview02::BroadField)||HanamiBroadFieldScope();}
inline bool HanamiThe8CResearchScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Invalid,Dir;
    return FParse::Param(Args,TEXT("StudioHanamiThe8CResearch"))&&!FParse::Value(Args,TEXT("StudioHanamiThe8CResearch="),Invalid)&&HanamiMeadowV9Scope()&&FParse::Value(Args,TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-CResearch-"),ESearchCase::CaseSensitive);
#else
    return false;
#endif
}
inline bool RiverRockDryRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioRiverRockDryTrial"));}
inline bool RiverRockDryCommandScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 const auto* Args=FCommandLine::Get();FString Dir,Value;
 if(!RiverRockDryRequested()||!FApp::IsUnattended()||HanamiAttendedPreviewRequested()||ReviewedV2Requested()||FParse::Param(Args,TEXT("StudioLocalPreviewV1"))||FParse::Value(Args,TEXT("StudioRiverRockDryTrial="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
 for(const TCHAR* Flag:{TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioCoverage"),TEXT("StudioSeatWitness"),TEXT("StudioCC0Production"),TEXT("WildwoodStudioGroundTrial"),TEXT("StudioReferenceVolume"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("RenderOffscreen"),TEXT("SaveToUserDir")})if(!FParse::Param(Args,Flag))return false;
 // Reject all other Studio experiment switches by default, including later additions.
 const TCHAR* Cursor=Args;FString Token;
 while(FParse::Token(Cursor,Token,false)){
  if(!Token.StartsWith(TEXT("-")))continue;Token.RightChopInline(1);
  if(Token.StartsWith(TEXT("Studio"))&&Token!=TEXT("StudioRiverRockDryTrial")&&Token!=TEXT("StudioSeatWitness")&&Token!=TEXT("StudioCC0Production")&&Token!=TEXT("StudioReferenceVolume")&&Token!=TEXT("StudioLightingReadback")&&Token!=TEXT("StudioGroundLifeWitness")&&Token!=TEXT("StudioGroundFootprintWitness"))return false;
  if(Token.StartsWith(TEXT("WildwoodStudio"))&&Token!=TEXT("WildwoodStudioProject")&&Token!=TEXT("WildwoodStudioCoverage")&&Token!=TEXT("WildwoodStudioGroundTrial"))return false;
 }
 FPaths::NormalizeDirectoryName(Dir);
 return !FPaths::IsRelative(Dir)&&FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-RiverRockDry-"));
#else
 return false;
#endif
}
inline bool YoungGrowthRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioYoungGrowthTrial"));}
inline bool YoungGrowthCommandScope()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Dir,Value;
    if(!YoungGrowthRequested()||!FApp::IsUnattended()||ReviewedV2Requested()||HanamiAttendedPreviewRequested()||FParse::Param(Args,TEXT("StudioLocalPreviewV1"))||
       FParse::Value(Args,TEXT("StudioYoungGrowthTrial="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    for(const TCHAR* F:{TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioCoverage"),TEXT("StudioSeatWitness"),TEXT("StudioCC0Production"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("RenderOffscreen"),TEXT("SaveToUserDir")})if(!FParse::Param(Args,F))return false;
    for(const TCHAR* F:{TEXT("StudioOakCohort"),TEXT("StudioHanamiYoshinoTrial"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioPveGapSurvey"),TEXT("StudioVendorGrassTrial"),TEXT("StudioGroundArtTrial"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioShrub03OpticalWitness"),TEXT("StudioLeafTintWitness"),TEXT("StudioWoodOcclusionTrial"),TEXT("StudioHanamiAsyncLongWalk"),TEXT("StudioHanamiStableStreamPacing"),TEXT("StudioGroundAccentMotion"),TEXT("StudioWaterGustSeries"),TEXT("StudioWaveActionPreview"),TEXT("StudioWaveActionGpuTrial"),TEXT("StudioWaveActionGpuSteady"),TEXT("StudioRiverRockDryTrial"),TEXT("StudioHanamiUnderstoryGuildTrial"),TEXT("StudioHanamiBeachRoseTrial"),TEXT("StudioHanamiMeadowEcotone"),TEXT("StudioHanamiOpenMeadowWalk"),TEXT("StudioAtmosphereAerosol"),TEXT("StudioHanamiFrameAttribution")})if(FParse::Param(Args,F))return false;
    FPaths::NormalizeDirectoryName(Dir);
    return !FPaths::IsRelative(Dir)&&FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-YoungGrowth-"));
#else
    return false;
#endif
}
inline bool BrackenNearRequested(){return HanamiPreview05BrackenD()||FParse::Param(FCommandLine::Get(),TEXT("StudioBrackenNearTrial"))||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02BrackenD"));}
inline bool BrackenNearScope()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Dir,Value;
    if(HanamiPreview05BrackenD())return !FParse::Param(Args,TEXT("StudioBrackenNearTrial"));
    if(FParse::Param(Args,TEXT("StudioHanamiPreview02BrackenD")))return HanamiPreview02RichMapComposite()&&!FParse::Param(Args,TEXT("StudioBrackenNearTrial"));
    if(!BrackenNearRequested()||!FApp::IsUnattended()||HanamiPreview02Requested()||ReviewedV2Requested()||HanamiAttendedPreviewRequested()||FParse::Param(Args,TEXT("StudioLocalPreviewV1"))||
       FParse::Value(Args,TEXT("StudioBrackenNearTrial="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    for(const TCHAR* F:{TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioCoverage"),TEXT("StudioSeatWitness"),TEXT("StudioCC0Production"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("RenderOffscreen"),TEXT("SaveToUserDir")})if(!FParse::Param(Args,F))return false;
    for(const TCHAR* F:{TEXT("StudioYoungGrowthTrial"),TEXT("StudioOakCohort"),TEXT("StudioHanamiYoshinoTrial"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioPveGapSurvey"),TEXT("StudioVendorGrassTrial"),TEXT("StudioGroundArtTrial"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioShrub03OpticalWitness"),TEXT("StudioLeafTintWitness"),TEXT("StudioWoodOcclusionTrial"),TEXT("StudioHanamiAsyncLongWalk"),TEXT("StudioHanamiStableStreamPacing"),TEXT("StudioGroundAccentMotion"),TEXT("StudioWaterGustSeries"),TEXT("StudioWaveActionPreview"),TEXT("StudioWaveActionGpuTrial"),TEXT("StudioWaveActionGpuSteady"),TEXT("StudioRiverRockDryTrial"),TEXT("StudioHanamiUnderstoryGuildTrial"),TEXT("StudioHanamiBeachRoseTrial"),TEXT("StudioHanamiMeadowEcotone"),TEXT("StudioHanamiOpenMeadowWalk"),TEXT("StudioAtmosphereAerosol"),TEXT("StudioHanamiFrameAttribution")})if(FParse::Param(Args,F))return false;
    FPaths::NormalizeDirectoryName(Dir);
    return !FPaths::IsRelative(Dir)&&FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-BrackenNear-"));
#else
    return false;
#endif
}
inline bool HanamiUnderstoryGuildsScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Invalid,Dir;
    return !HanamiAttendedPreviewRequested()&&FApp::IsUnattended()&&FParse::Param(Args,TEXT("StudioHanamiUnderstoryGuildTrial"))&&!FParse::Value(Args,TEXT("StudioHanamiUnderstoryGuildTrial="),Invalid)&&HanamiSpringHabitatV8Scope()&&FParse::Value(Args,TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-UnderstoryGuilds-"),ESearchCase::CaseSensitive);
#else
    return false;
#endif
}
inline bool HanamiBeachRoseScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Invalid,Dir;
    return !HanamiAttendedPreviewRequested()&&FApp::IsUnattended()&&FParse::Param(Args,TEXT("StudioHanamiBeachRoseTrial"))&&!FParse::Value(Args,TEXT("StudioHanamiBeachRoseTrial="),Invalid)&&HanamiSpringHabitatV8Scope()&&FParse::Value(Args,TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-BeachRose-"),ESearchCase::CaseSensitive);
#else
    return false;
#endif
}
inline bool HanamiCloverPocketRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiDecorativeCloverPocketTrial"));}
inline bool HanamiCloverPocketScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 const TCHAR* Args=FCommandLine::Get();FString Dir,Invalid;
 if(!HanamiCloverPocketRequested()||HanamiAttendedPreviewRequested()||!HanamiMappedV7Requested()||!HanamiYoshinoCommandScope()||
    !FParse::Param(Args,TEXT("StudioHanamiSpringFloorTrial"))||FParse::Value(Args,TEXT("StudioHanamiDecorativeCloverPocketTrial="),Invalid)||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
 // No alternative native planting, contact or diagnostic population in this pair.
 for(const TCHAR* Flag:{TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioHanamiThe8FloorWitness"),TEXT("StudioHanamiThe8CResearch"),TEXT("StudioHanamiSpringHabitatV8"),TEXT("StudioHanamiMeadowV9"),TEXT("StudioHanamiMeadowIrregular"),TEXT("StudioHanamiMeadowEcotone"),TEXT("StudioHanamiOpenMeadowWalk"),TEXT("StudioHanamiBeachRoseTrial"),TEXT("StudioHanamiUnderstoryGuildTrial"),TEXT("StudioYoungGrowthTrial"),TEXT("StudioHanamiIndyAdultTrial"),TEXT("StudioHanamiAsyncLongWalk"),TEXT("StudioHanamiAsyncStreamPacing"),TEXT("StudioHanamiStableStreamPacing"),TEXT("StudioHanamiGeographySurvey"),TEXT("StudioShadeCoverageTrial"),TEXT("StudioShadeUnderstoryTrial"),TEXT("StudioGrassSwardPilot"),TEXT("StudioGrassSwardLush")})if(FParse::Param(Args,Flag))return false;
 return FPaths::GetCleanFilename(Dir).Contains(TEXT("-SpringFloor-CloverPocket-"),ESearchCase::CaseSensitive);
#else
 return false;
#endif
}
inline bool HanamiCloverSiteSurveyRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiCloverSiteSurvey"));}
inline bool HanamiCloverSiteSurveyScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 const TCHAR* Args=FCommandLine::Get();FString Dir,Invalid;
 return HanamiCloverPocketScope()&&FApp::IsUnattended()&&HanamiCloverSiteSurveyRequested()&&
 !FParse::Value(Args,TEXT("StudioHanamiCloverSiteSurvey="),Invalid)&&
 FParse::Param(Args,TEXT("StudioHanamiWalk"))&&!FParse::Param(Args,TEXT("StudioHanamiCanonicalEye"))&&
 !FParse::Param(Args,TEXT("StudioMixedForestWalk"))&&FParse::Param(Args,TEXT("StudioSeatWitness"))&&
 FParse::Param(Args,TEXT("WildwoodStudioCoverage"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
 FParse::Value(Args,TEXT("UserDir="),Dir)&&FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-SpringFloor-CloverPocket-SiteSurvey-"),ESearchCase::CaseSensitive);
#else
 return false;
#endif
}
inline bool HanamiCloverKnownSiteRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiCloverKnownSite"));}
inline bool HanamiCloverKnownSiteScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 const TCHAR* Args=FCommandLine::Get();FString Dir,Invalid;
 return HanamiCloverSiteSurveyScope()&&HanamiCloverKnownSiteRequested()&&!FParse::Value(Args,TEXT("StudioHanamiCloverKnownSite="),Invalid)&&
 FParse::Value(Args,TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-KnownSite-"),ESearchCase::CaseSensitive);
#else
 return false;
#endif
}
// Dedicated measurement only; automatic engine eye history, not a change
// to the user's saved exposure policy or existing fixed qualification.
inline bool HanamiAutoEyeRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiAutoEye"));}
inline bool HanamiAutoEyeScope(const TCHAR* Args){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Dir,Invalid,Mode;
    if(!HanamiAutoEyeRequested()||FParse::Value(Args,TEXT("StudioHanamiAutoEye="),Invalid)||
       !HanamiYoshinoCommandScope()||!HanamiMappedV7Requested()||!FApp::IsUnattended()||HanamiAttendedPreviewRequested()||
       !FParse::Value(Args,TEXT("UserDir="),Dir)||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-AutoEye-"))||
       !FParse::Value(Args,TEXT("StudioLightTransport="),Mode)||Mode!=TEXT("baseline")||
       FParse::Value(Args,TEXT("StudioFixedEV="),Invalid)||FParse::Param(Args,TEXT("StudioFixedEV")))return false;
    for(const TCHAR* Flag:{TEXT("StudioHanamiCanonicalEye"),TEXT("StudioHanamiPrimaryDepth"),TEXT("StudioHanamiSpringFloorTrial"),TEXT("StudioReferenceVolume"),TEXT("StudioLightingReadback")})if(!FParse::Param(Args,Flag))return false;
    for(const TCHAR* Flag:{TEXT("StudioHanamiAsyncLongWalk"),TEXT("StudioTransportSequence"),TEXT("StudioGIScreenTraceSequence"),TEXT("StudioReferenceGrade"),TEXT("StudioReferenceKey"),TEXT("StudioDirectKeyTrial"),TEXT("StudioHighlightContrastTrial"),TEXT("StudioRayFogInjectionWitness"),TEXT("StudioMicroclimateFogTrial"),TEXT("StudioMaterialMatched"),TEXT("StudioSurfaceReadback"),TEXT("StudioHanamiDecorativeCloverPocketTrial"),TEXT("StudioHanamiCloverSiteSurvey"),TEXT("StudioHanamiGeographySurvey")})if(FParse::Param(Args,Flag))return false;
    return !FParse::Value(Args,TEXT("StudioAtmosphereAerosol="),Invalid)&&!FParse::Value(Args,TEXT("StudioShaftPhaseStudy="),Invalid);
#else
    return false;
#endif
}
inline bool ProjectEnabled(const UWorld* World)
{
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    if(BrackenNearRequested()&&!BrackenNearScope())return false;
    if(HanamiPreview02Requested()){
        return HanamiPreview02Scope()&&World&&World->GetNetMode()==NM_Standalone&&World->IsGameWorld()&&World->GetMapName().EndsWith(TEXT("L_Windward"));
    }
    FString OpticalValue,OpticalDir,MappedValue;
    if(FParse::Value(Args,TEXT("StudioHanamiAutoEye="),OpticalValue)||(HanamiAutoEyeRequested()&&!HanamiAutoEyeScope(Args)))return false;
    const bool CanonicalDiagnostic=FParse::Param(Args,TEXT("StudioHanamiCanonicalEye"));
    const bool MappedDiagnostic=FParse::Value(Args,TEXT("StudioHanamiMappedPigment="),MappedValue);
    const bool HabitatMosaic=FParse::Param(Args,TEXT("StudioHanamiHabitatMosaic")),HabitatDuff=FParse::Param(Args,TEXT("StudioHanamiHabitatDuff"));
    FString MeadowSurfaceValue;const bool MeadowSurface=FParse::Value(Args,TEXT("StudioHanamiMeadowSurface="),MeadowSurfaceValue);
    if((FParse::Param(Args,TEXT("StudioHanamiMeadowSurface"))&&!MeadowSurface)||(MeadowSurface&&(!HabitatMosaic||HabitatDuff||!MappedDiagnostic||(MeadowSurfaceValue!=TEXT("control")&&MeadowSurfaceValue!=TEXT("candidate")))))return false;
    if(FParse::Value(Args,TEXT("StudioHanamiHabitatMosaic="),OpticalValue)||FParse::Value(Args,TEXT("StudioHanamiHabitatDuff="),OpticalValue)||(HabitatMosaic&&!MappedDiagnostic)||(HabitatDuff&&!HabitatMosaic))return false;
    if(FParse::Value(Args,TEXT("StudioHanamiCanonicalEye="),OpticalValue)||
       (FParse::Param(Args,TEXT("StudioHanamiMappedPigment"))&&!MappedDiagnostic))return false;
    if(CanonicalDiagnostic||MappedDiagnostic){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if(!CanonicalDiagnostic||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("RenderOffscreen"))||
           !HanamiYoshinoCommandScope()||!HanamiMappedV7Requested()||HanamiAttendedPreviewRequested()||
           ReviewedV2Requested()||FParse::Param(Args,TEXT("StudioLocalPreviewV1"))||
           !FParse::Param(Args,TEXT("StudioHanamiWalk"))||!FParse::Param(Args,TEXT("StudioHanamiPrimaryDepth"))||
           FParse::Param(Args,TEXT("StudioHanamiAsyncLongWalk"))||
           !FParse::Value(Args,TEXT("UserDir="),OpticalDir)||!FPaths::GetCleanFilename(OpticalDir).Contains(TEXT("-CanonicalEye-")))return false;
        if(MappedDiagnostic&&(HanamiCloverPocketRequested()||(MappedValue!=TEXT("control")&&MappedValue!=TEXT("candidate"))||
           !FParse::Param(Args,TEXT("StudioHanamiSpringFloorTrial"))||
           !FPaths::GetCleanFilename(OpticalDir).Contains(TEXT("-MappedPigment-"))))return false;
#else
        return false;
#endif
    }
    FString DenseLitterArm;
    const bool DenseLitterScope=FParse::Value(Args,TEXT("StudioHanamiDenseLitter="),DenseLitterArm);
    if(FParse::Param(Args,TEXT("StudioHanamiDenseLitter"))&&!DenseLitterScope)return false;
    if(DenseLitterScope){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if((DenseLitterArm!=TEXT("control")&&DenseLitterArm!=TEXT("candidate")&&DenseLitterArm!=TEXT("oriented"))||!CanonicalDiagnostic||MappedDiagnostic||HabitatMosaic||HabitatDuff||
           !FParse::Param(Args,TEXT("StudioHanamiSpringFloorTrial"))||!FParse::Param(Args,TEXT("StudioGroundLifeWitness"))||
           !FParse::Param(Args,TEXT("StudioSeatWitness"))||!FParse::Param(Args,TEXT("StudioHanamiStableStreamPacing"))||!FParse::Param(Args,TEXT("StudioHanamiAsyncStreamPacing"))||
           !FPaths::GetCleanFilename(OpticalDir).Contains(TEXT("-DenseLitter-"),ESearchCase::CaseSensitive)||HanamiCloverPocketRequested())return false;
        if(DenseLitterArm==TEXT("oriented")&&!FPaths::GetCleanFilename(OpticalDir).Contains(TEXT("-OrientedLitter-"),ESearchCase::CaseSensitive))return false;
        for(const TCHAR* Flag:{TEXT("StudioHanamiPhysicalGroundRelief"),TEXT("StudioHanamiWholeFloorGeometry"),TEXT("StudioHanamiPhysicalMesoRelief"),TEXT("StudioHanamiThe8FloorWitness"),TEXT("StudioHanamiThe8CResearch"),TEXT("StudioHanamiSpringHabitatV8"),TEXT("StudioHanamiMeadowV9"),TEXT("StudioHanamiMeadowIrregular"),TEXT("StudioHanamiMeadowEcotone"),TEXT("StudioHanamiBroadField"),TEXT("StudioHanamiOpenMeadowWalk"),TEXT("StudioHanamiNaturalPassageTrial"),TEXT("StudioHanamiIndyAdultTrial"),TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioYoungGrowthTrial"),TEXT("StudioHanamiUnderstoryGuildTrial"),TEXT("StudioHanamiBeachRoseTrial"),TEXT("StudioLitterDrifts"),TEXT("StudioDuffBedsGeometry"),TEXT("StudioRiverRockDryTrial"),TEXT("StudioHanamiYoshinoBCTrial"),TEXT("StudioOpenFieldOnly")}){FString OtherDenseValue;if(FParse::Param(Args,Flag)||FParse::Value(Args,*(FString(Flag)+TEXT("=")),OtherDenseValue))return false;}
#else
        return false;
#endif
    }
    FString BloomPocketValue;
    const bool BloomPocketScope=FParse::Value(Args,TEXT("StudioHanamiBloomPockets="),BloomPocketValue);
    if(FParse::Param(Args,TEXT("StudioHanamiBloomPockets"))&&!BloomPocketScope)return false;
    if(BloomPocketScope){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if((BloomPocketValue!=TEXT("control")&&BloomPocketValue!=TEXT("candidate"))||!CanonicalDiagnostic||MappedDiagnostic||HabitatMosaic||HabitatDuff||DenseLitterScope||HanamiCloverPocketRequested()||
           !FParse::Param(Args,TEXT("StudioHanamiPetalGroundTrial"))||!FParse::Param(Args,TEXT("StudioHanamiSpringFloorTrial"))||
           !FParse::Param(Args,TEXT("StudioGroundLifeWitness"))||!FParse::Param(Args,TEXT("StudioSeatWitness"))||
           !FParse::Param(Args,TEXT("StudioHanamiStableStreamPacing"))||!FParse::Param(Args,TEXT("StudioHanamiAsyncStreamPacing"))||
           !FPaths::GetCleanFilename(OpticalDir).Contains(TEXT("-BloomPockets-"),ESearchCase::CaseSensitive))return false;
        for(const TCHAR* Flag:{TEXT("StudioHanamiPhysicalGroundRelief"),TEXT("StudioHanamiWholeFloorGeometry"),TEXT("StudioHanamiPhysicalMesoRelief"),TEXT("StudioHanamiThe8FloorWitness"),TEXT("StudioHanamiThe8CResearch"),TEXT("StudioHanamiSpringHabitatV8"),TEXT("StudioHanamiMeadowV9"),TEXT("StudioHanamiMeadowIrregular"),TEXT("StudioHanamiMeadowEcotone"),TEXT("StudioHanamiBroadField"),TEXT("StudioHanamiOpenMeadowWalk"),TEXT("StudioHanamiNaturalPassageTrial"),TEXT("StudioHanamiIndyAdultTrial"),TEXT("StudioYoungGrowthTrial"),TEXT("StudioHanamiUnderstoryGuildTrial"),TEXT("StudioHanamiBeachRoseTrial"),TEXT("StudioLitterDrifts"),TEXT("StudioDuffBedsGeometry"),TEXT("StudioRiverRockDryTrial"),TEXT("StudioHanamiYoshinoBCTrial"),TEXT("StudioOpenFieldOnly")}){FString OtherBloomValue;if(FParse::Param(Args,Flag)||FParse::Value(Args,*(FString(Flag)+TEXT("=")),OtherBloomValue))return false;}
#else
        return false;
#endif
    }
    FString WholeFloorValue;
    const bool WholeFloor=FParse::Value(Args,TEXT("StudioHanamiWholeFloorGeometry="),WholeFloorValue);
    if(FParse::Param(Args,TEXT("StudioHanamiWholeFloorGeometry"))&&!WholeFloor)return false;
    FString MesoValue;
    if(FParse::Value(Args,TEXT("StudioHanamiPhysicalMesoRelief="),MesoValue)||
       (FParse::Param(Args,TEXT("StudioHanamiPhysicalMesoRelief"))&&(!WholeFloor||WholeFloorValue!=TEXT("control"))))return false;
    FString WholeFloorAsyncValue;
    if(FParse::Value(Args,TEXT("StudioHanamiWholeFloorAsync="),WholeFloorAsyncValue)||
       (FParse::Param(Args,TEXT("StudioHanamiWholeFloorAsync"))&&!WholeFloor))return false;
    if(WholeFloor){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        FString WholeDir;
        if((WholeFloorValue!=TEXT("control")&&WholeFloorValue!=TEXT("candidate"))||
           !FParse::Param(Args,TEXT("StudioHanamiPhysicalGroundRelief"))||
           !FParse::Param(Args,TEXT("StudioHanamiSpringFloorTrial"))||
           !FParse::Value(Args,TEXT("UserDir="),WholeDir)||!FPaths::GetCleanFilename(WholeDir).Contains(TEXT("-WholeFloorGeometry-"),ESearchCase::CaseSensitive))return false;
#else
        return false;
#endif
    }
    FString ForestHummockArm;
    const bool ForestHummockScope=FParse::Value(Args,TEXT("StudioHanamiForestHummocks="),ForestHummockArm);
    if(FParse::Param(Args,TEXT("StudioHanamiForestHummocks"))&&!ForestHummockScope)return false;
    if(ForestHummockScope){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if((ForestHummockArm!=TEXT("control")&&ForestHummockArm!=TEXT("candidate"))||!CanonicalDiagnostic||MappedDiagnostic||HabitatMosaic||HabitatDuff||DenseLitterScope||WholeFloor||HanamiCloverPocketRequested()||
           !FParse::Param(Args,TEXT("StudioHanamiPhysicalGroundRelief"))||!FParse::Param(Args,TEXT("StudioHanamiSpringFloorTrial"))||
           !FParse::Param(Args,TEXT("StudioHanamiStableStreamPacing"))||!FParse::Param(Args,TEXT("StudioHanamiAsyncStreamPacing"))||
           !FPaths::GetCleanFilename(OpticalDir).Contains(TEXT("-ForestHummocks-"),ESearchCase::CaseSensitive))return false;
        for(const TCHAR* Flag:{TEXT("StudioHanamiYoshinoBCTrial"),TEXT("StudioHanamiBroadField"),TEXT("StudioOpenFieldOnly"),TEXT("StudioHanamiBloomPockets"),TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioHanamiAutoEye"),TEXT("StudioRiverRockDryTrial"),TEXT("StudioDuffBedsGeometry"),TEXT("StudioLitterDrifts")}){FString OtherHummockValue;if(FParse::Param(Args,Flag)||FParse::Value(Args,*(FString(Flag)+TEXT("=")),OtherHummockValue))return false;}
#else
        return false;
#endif
    }
    FString PhysicalGroundValue;
    if(FParse::Value(Args,TEXT("StudioHanamiPhysicalGroundRelief="),PhysicalGroundValue))return false;
    if(FParse::Param(Args,TEXT("StudioHanamiPhysicalGroundRelief"))){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        FString ReliefDir;
        if(!HanamiYoshinoCommandScope()||!HanamiMappedV7Requested()||HanamiAttendedPreviewRequested()||
           ReviewedV2Requested()||FParse::Param(Args,TEXT("StudioLocalPreviewV1"))||!FApp::IsUnattended()||
           !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("StudioHanamiWalk"))||
           !CanonicalDiagnostic||MappedDiagnostic||HabitatMosaic||HabitatDuff||HanamiCloverPocketRequested()||
           !FParse::Value(Args,TEXT("UserDir="),ReliefDir)||!FPaths::GetCleanFilename(ReliefDir).Contains(TEXT("-PhysicalGroundRelief-"),ESearchCase::CaseSensitive))return false;
        for(const TCHAR* Flag:{TEXT("StudioHanamiThe8FloorWitness"),TEXT("StudioHanamiThe8CResearch"),TEXT("StudioHanamiSpringHabitatV8"),TEXT("StudioHanamiMeadowV9"),TEXT("StudioHanamiMeadowIrregular"),TEXT("StudioHanamiMeadowEcotone"),TEXT("StudioHanamiOpenMeadowWalk"),TEXT("StudioHanamiNaturalPassageTrial"),TEXT("StudioHanamiIndyAdultTrial"),TEXT("StudioHanamiGeographySurvey"),TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioYoungGrowthTrial"),TEXT("StudioHanamiAsyncLongWalk")})if(FParse::Param(Args,Flag))return false;
#else
        return false;
#endif
    }
    FString CloverValue;if(FParse::Value(Args,TEXT("StudioHanamiDecorativeCloverPocketTrial="),CloverValue)||(HanamiCloverPocketRequested()&&!HanamiCloverPocketScope()))return false;
    FString CloverSurveyValue;if(FParse::Value(Args,TEXT("StudioHanamiCloverSiteSurvey="),CloverSurveyValue)||(HanamiCloverSiteSurveyRequested()&&!HanamiCloverSiteSurveyScope()))return false;
    FString CloverKnownSiteValue;if(FParse::Value(Args,TEXT("StudioHanamiCloverKnownSite="),CloverKnownSiteValue)||(HanamiCloverKnownSiteRequested()&&!HanamiCloverKnownSiteScope()))return false;
    FString GuildValue;if(FParse::Value(Args,TEXT("StudioHanamiUnderstoryGuildTrial="),GuildValue)||(FParse::Param(Args,TEXT("StudioHanamiUnderstoryGuildTrial"))&&!HanamiUnderstoryGuildsScope()))return false;
    FString BrackenValue;if(FParse::Value(Args,TEXT("StudioBrackenNearTrial="),BrackenValue)||(BrackenNearRequested()&&!BrackenNearScope()))return false;
    FString YoungValue;if(FParse::Value(Args,TEXT("StudioYoungGrowthTrial="),YoungValue)||(YoungGrowthRequested()&&!YoungGrowthCommandScope()))return false;
    FString RiverValue;if((RiverRockDryRequested()||FParse::Value(Args,TEXT("StudioRiverRockDryTrial="),RiverValue))&&!RiverRockDryCommandScope())return false;
    FString AttendedValue;if(FParse::Value(Args,TEXT("StudioHanamiAttendedPreview="),AttendedValue)||(HanamiAttendedPreviewRequested()&&!HanamiAttendedPreviewCommandScope()))return false;
    FString CGapValue;if(FParse::Value(Args,TEXT("StudioHanamiYoshinoCGapTrial="),CGapValue)||(HanamiCGapRequested()&&(!HanamiBCRequested()||!HanamiBCScope())))return false;
    FString BCValue;if(FParse::Value(Args,TEXT("StudioHanamiYoshinoBCTrial="),BCValue)||(HanamiBCRequested()&&!HanamiBCScope()))return false;
    FString IndyValue;if(FParse::Value(Args,TEXT("StudioHanamiIndyAdultTrial="),IndyValue)||(HanamiIndyAdultRequested()&&(!HanamiYoshinoCommandScope()||!HanamiMappedV7Requested()||!FParse::Param(Args,TEXT("StudioHanamiNaturalPassageTrial")))))return false;
    FString RoseValue;if(FParse::Value(Args,TEXT("StudioHanamiBeachRoseTrial="),RoseValue)||(FParse::Param(Args,TEXT("StudioHanamiBeachRoseTrial"))&&!HanamiBeachRoseScope()))return false;
    FString CResearchValue;if(FParse::Value(Args,TEXT("StudioHanamiThe8CResearch="),CResearchValue)||(FParse::Param(Args,TEXT("StudioHanamiThe8CResearch"))&&!HanamiThe8CResearchScope()))return false;
    FString OpenFieldOnlyValue;if(FParse::Value(Args,TEXT("StudioOpenFieldOnly="),OpenFieldOnlyValue)||(FParse::Param(Args,TEXT("StudioOpenFieldOnly"))&&!StudioOpenFieldOnlyScope()))return false;
    FString BroadFieldValue;if(FParse::Value(Args,TEXT("StudioHanamiBroadField="),BroadFieldValue)||(FParse::Param(Args,TEXT("StudioHanamiBroadField"))&&!HanamiBroadFieldScope()))return false;
    FString OpenMeadowValue;if(FParse::Value(Args,TEXT("StudioHanamiOpenMeadowWalk="),OpenMeadowValue)||(FParse::Param(Args,TEXT("StudioHanamiOpenMeadowWalk"))&&!HanamiOpenMeadowWalkScope()))return false;
    FString EcotoneValue;if(FParse::Value(Args,TEXT("StudioHanamiMeadowEcotone="),EcotoneValue)||(FParse::Param(Args,TEXT("StudioHanamiMeadowEcotone"))&&!HanamiMeadowEcotoneScope()))return false;
    FString IrregularValue;if(FParse::Value(Args,TEXT("StudioHanamiMeadowIrregular="),IrregularValue)||(FParse::Param(Args,TEXT("StudioHanamiMeadowIrregular"))&&!HanamiMeadowIrregularScope()))return false;
    FString MeadowValue;if(FParse::Value(Args,TEXT("StudioHanamiMeadowV9="),MeadowValue)||(FParse::Param(Args,TEXT("StudioHanamiMeadowV9"))&&!HanamiMeadowV9Scope()))return false;
    FString HabitatValue;if(FParse::Value(Args,TEXT("StudioHanamiSpringHabitatV8="),HabitatValue)||(FParse::Param(Args,TEXT("StudioHanamiSpringHabitatV8"))&&!HanamiSpringHabitatV8Scope()))return false;
    FString StableStreamValue;if(FParse::Value(Args,TEXT("StudioHanamiStableStreamPacing="),StableStreamValue)||(FParse::Param(Args,TEXT("StudioHanamiStableStreamPacing"))&&!HanamiYoshinoCommandScope()))return false;
    FString AsyncStreamValue;if(FParse::Value(Args,TEXT("StudioHanamiAsyncStreamPacing="),AsyncStreamValue)||(FParse::Param(Args,TEXT("StudioHanamiAsyncStreamPacing"))&&(!FParse::Param(Args,TEXT("StudioHanamiStableStreamPacing"))||!HanamiYoshinoCommandScope())))return false;
    FString LongWalkValue;if(FParse::Value(Args,TEXT("StudioHanamiAsyncLongWalk="),LongWalkValue)||(FParse::Param(Args,TEXT("StudioHanamiAsyncLongWalk"))&&(!FParse::Param(Args,TEXT("StudioHanamiStableStreamPacing"))||!FParse::Param(Args,TEXT("StudioHanamiWalk"))||!HanamiYoshinoCommandScope())))return false;
    FString OwnerTrajectory;if(FParse::Value(Args,TEXT("StudioHanamiOwnerTrajectory="),OwnerTrajectory)){
        if(!FParse::Param(Args,TEXT("StudioHanamiAsyncLongWalk"))||!HanamiYoshinoCommandScope()||(!OwnerTrajectory.Equals(TEXT("1b39ca7af06ef629a6fea4a16c3fb0dd0fdce54e"),ESearchCase::IgnoreCase)&&!OwnerTrajectory.Equals(TEXT("14417e02bec5f71502fde671b90fcb261f19e45a"),ESearchCase::IgnoreCase)))return false;
    }else if(FParse::Param(Args,TEXT("StudioHanamiOwnerTrajectory")))return false;
    FString FrameAttributionValue;if(FParse::Value(Args,TEXT("StudioHanamiFrameAttribution="),FrameAttributionValue)||(FParse::Param(Args,TEXT("StudioHanamiFrameAttribution"))&&(!FApp::IsUnattended()||!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("StudioHanamiAsyncLongWalk"))||!OwnerTrajectory.Equals(TEXT("14417e02bec5f71502fde671b90fcb261f19e45a"),ESearchCase::IgnoreCase)||!HanamiYoshinoCommandScope())))return false;
    FString GeographyValue;if(FParse::Value(Args,TEXT("StudioHanamiGeographySurvey="),GeographyValue)||(FParse::Param(Args,TEXT("StudioHanamiGeographySurvey"))&&!HanamiYoshinoCommandScope()))return false;
    FString NativeHanamiValue,NativePetalValue,NativeMappedValue,NativeMappedV3Value,NativeMappedV4Value,NativeMappedV5Value,NativeMappedV6Value,NativeMappedV7Value;if((HanamiMappedV7Requested()||FParse::Value(Args,TEXT("StudioHanamiMappedV7="),NativeMappedV7Value)||HanamiMappedV6Requested()||FParse::Value(Args,TEXT("StudioHanamiMappedV6="),NativeMappedV6Value)||HanamiMappedV5Requested()||FParse::Value(Args,TEXT("StudioHanamiMappedV5="),NativeMappedV5Value)||HanamiMappedV4Requested()||FParse::Value(Args,TEXT("StudioHanamiMappedV4="),NativeMappedV4Value)||HanamiMappedV3Requested()||FParse::Value(Args,TEXT("StudioHanamiMappedV3="),NativeMappedV3Value)||HanamiMappedV2Requested()||FParse::Value(Args,TEXT("StudioHanamiMappedV2="),NativeMappedValue)||HanamiYoshinoRequested()||FParse::Value(Args,TEXT("StudioHanamiYoshinoTrial="),NativeHanamiValue)||FParse::Param(Args,TEXT("StudioHanamiWalk"))||FParse::Param(Args,TEXT("StudioHanamiPetalGroundTrial"))||FParse::Value(Args,TEXT("StudioHanamiPetalGroundTrial="),NativePetalValue))&&!HanamiYoshinoCommandScope())return false;
    FString HanamiValue;if(FParse::Value(Args,TEXT("StudioHanamiSourceStudy="),HanamiValue))return false;
    if(FParse::Param(Args,TEXT("StudioHanamiSourceStudy"))){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        FString HD;if(!FApp::IsUnattended()||ReviewedV2Requested()||FParse::Param(Args,TEXT("StudioLocalPreviewV1"))||!FParse::Param(Args,TEXT("StudioBiomePopulationTrial"))||!FParse::Value(Args,TEXT("UserDir="),HD))return false;
        FPaths::NormalizeDirectoryName(HD);
        if(!FPaths::IsSamePath(FPaths::GetPath(HD),TEXT("D:/UnwrittenLands/Tests"))||!FPaths::GetCleanFilename(HD).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiSource-")))return false;
#else
        return false;
#endif
    }
    if(FParse::Param(Args,TEXT("StudioMixedForestWalk"))&&!OakCohortCommandScope())return false;
    FString OakValue,OakMarginValue;if((OakCohortRequested()||FParse::Value(Args,TEXT("StudioOakCohort="),OakValue)||FParse::Value(Args,TEXT("StudioHanamiPreview02OakMargin="),OakMarginValue))&&!OakCohortCommandScope())return false;
    FString SurveyValue;if((PveGapSurveyRequested()||FParse::Value(Args,TEXT("StudioPveGapSurvey="),SurveyValue))&&!PveGapSurveyCommandScope())return false;
    if(!World||World->GetNetMode()!=NM_Standalone||!World->IsGameWorld()||
       !World->GetMapName().EndsWith(TEXT("L_Windward"))||
       !FParse::Param(Args,TEXT("WildwoodStudioProject"))||
       !FParse::Param(Args,TEXT("SaveToUserDir"))||
       !FParse::Value(Args,TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);
    const FString Root=TEXT("D:/UnwrittenLands");
    const FString Name=FPaths::GetCleanFilename(Dir);
    if(Name.StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-Preview02-"))||Name.StartsWith(TEXT("WayfinderTest-Studio-Review-Preview02-"))||FPaths::IsSamePath(Dir,Root/TEXT("StudioHanamiResearchProfiles/Hanami-PrivatePreview02-Owner")))return false;
    if(ReviewedV2Requested())return ReviewedV2CommandMask()!=ReviewedPreview::PublicDefault;
    if(Name.StartsWith(TEXT("WayfinderTest-Studio-V2-"))||FPaths::IsSamePath(Dir,Root/TEXT("StudioPlayerProfileV2")))return false;
    if(HanamiAttendedPreviewRequested())return HanamiAttendedPreviewCommandScope()&&FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir);
    const bool Dedicated=FPaths::IsSamePath(Dir,Root/TEXT("StudioPlayerProfile"))||
       (Name.StartsWith(TEXT("WayfinderTest-Studio-"))&&FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests")));
    return Dedicated&&FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir);
}
inline bool Visiting(const UWorld* World){
    if(!ProjectEnabled(World))return false;
    if(HanamiPreview05Requested())return HanamiPreview05Owner()&&World->URL.HasOption(HanamiPreview05Option)&&!World->URL.HasOption(HanamiPreview04Option)&&!World->URL.HasOption(HanamiPreview02Option)&&!World->URL.HasOption(HanamiAttendedOption)&&!World->URL.HasOption(HanamiOption)&&!World->URL.HasOption(Option);
    if(World->URL.HasOption(HanamiPreview05Option))return false;
    if(HanamiPreview04Requested())return HanamiPreview04Owner()&&World->URL.HasOption(HanamiPreview04Option)&&!World->URL.HasOption(HanamiPreview02Option)&&!World->URL.HasOption(HanamiAttendedOption)&&!World->URL.HasOption(HanamiOption)&&!World->URL.HasOption(Option);
    if(World->URL.HasOption(HanamiPreview04Option))return false;
    if(HanamiPreview02Requested())return HanamiPreview02Scope()&&World->URL.HasOption(HanamiPreview02Option)&&!World->URL.HasOption(HanamiAttendedOption)&&!World->URL.HasOption(HanamiOption)&&!World->URL.HasOption(Option);
    if(World->URL.HasOption(HanamiPreview02Option))return false;
    if(HanamiAttendedPreviewRequested())return HanamiAttendedPreviewCommandScope()&&World->URL.HasOption(HanamiAttendedOption)&&!World->URL.HasOption(HanamiOption)&&!World->URL.HasOption(Option);
    if(World->URL.HasOption(HanamiAttendedOption))return false;
    return HanamiYoshinoCommandScope()?World->URL.HasOption(HanamiOption)&&!World->URL.HasOption(Option):World->URL.HasOption(Option)&&!World->URL.HasOption(HanamiOption);
}
// The exact native climate owner uses one predetermined existing model time
// during private matched optical survey only. Gameplay and normal clocks stay live.
inline constexpr double Preview02SurveyClimateSeconds=90.;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// Read-only synchronous batch scope. Never cache time, weather, or a grant
// across grid calls. The original visitor predicate is evaluated at entry;
// changing phase or reentering another world cannot borrow that decision.
struct FPreview02ClimateAdmissionScope;
inline thread_local FPreview02ClimateAdmissionScope* ActivePreview02ClimateAdmission=nullptr;
struct FPreview02ClimateAdmissionScope {
    FPreview02ClimateAdmissionScope* Prior;
    const UWorld* World;bool Authority;HanamiPreview02::GroupPhase Phase;
    bool Frozen=false,Changed=false;unsigned Uses=0;double AdmissionMs=0.;
    FPreview02ClimateAdmissionScope(const UWorld* InWorld,bool InAuthority):
        Prior(ActivePreview02ClimateAdmission),World(InWorld),Authority(InAuthority),Phase(HanamiPreview02GroupPhase()){
        const double Began=FPlatformTime::Seconds();
        Frozen=Authority&&HanamiPreview02SurveyScope()&&Visiting(World);
        AdmissionMs=1000.*(FPlatformTime::Seconds()-Began);
        ActivePreview02ClimateAdmission=this;
    }
    ~FPreview02ClimateAdmissionScope(){ActivePreview02ClimateAdmission=Prior;}
    FPreview02ClimateAdmissionScope(const FPreview02ClimateAdmissionScope&)=delete;
    FPreview02ClimateAdmissionScope& operator=(const FPreview02ClimateAdmissionScope&)=delete;
    bool Matches(const UWorld* InWorld,bool InAuthority){
        if(World!=InWorld||Authority!=InAuthority)return false;
        if(Phase!=HanamiPreview02GroupPhase()){Changed=true;return false;}
        ++Uses;return true;
    }
    bool Stable()const{return !Changed&&Phase==HanamiPreview02GroupPhase();}
};
#endif
inline double Preview02ClimateTime(const UWorld* World,bool Authority,double Live){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(auto* Scope=ActivePreview02ClimateAdmission;Scope&&Scope->Matches(World,Authority))
        return Scope->Frozen?Preview02SurveyClimateSeconds:Live;
#endif
    return Authority&&HanamiPreview02SurveyScope()&&Visiting(World)?Preview02SurveyClimateSeconds:Live;
}
inline bool HanamiLocalAttendedCommandScope(){return HanamiPreview02Scope()||HanamiAttendedPreviewCommandScope();}
inline const TCHAR* HanamiLocalVisitOption(){return HanamiPreview05Owner()?HanamiPreview05Option:HanamiPreview04Owner()?HanamiPreview04Option:HanamiPreview02Scope()?HanamiPreview02Option:HanamiAttendedPreviewCommandScope()?HanamiAttendedOption:HanamiOption;}
inline bool HanamiAttendedPreviewEnabled(const UWorld* World){return HanamiLocalAttendedCommandScope()&&Visiting(World);}
inline bool LocalPreviewRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioLocalPreviewV1"))||ReviewedV2Requested();}
// Separate actual local playable policy. It never grants experimental flags,
// normal-release profile authority, or qualification merely by selecting it.
inline bool LocalPreviewCommandScope()
{
#if UE_BUILD_DEVELOPMENT
    if(HanamiPreview02Requested()||PveGapSurveyRequested()||OakCohortRequested()||HanamiYoshinoRequested())return false;
    const TCHAR* NewArgs=FCommandLine::Get();FString NewValue;
    for(const TCHAR* Flag:{TEXT("StudioHanamiDecorativeCloverPocketTrial"),TEXT("StudioYoungGrowthTrial"),TEXT("StudioHanamiCloverSiteSurvey"),TEXT("StudioHanamiCloverKnownSite"),TEXT("StudioHanamiUnderstoryGuildTrial"),TEXT("StudioHanamiBeachRoseTrial"),TEXT("StudioHanamiFrameAttribution"),TEXT("StudioHanamiMappedPigment"),TEXT("StudioHanamiCanonicalEye"),TEXT("StudioHanamiHabitatMosaic"),TEXT("StudioHanamiHabitatDuff"),TEXT("StudioHanamiPhysicalGroundRelief"),TEXT("StudioHanamiMeadowSurface"),TEXT("StudioHanamiBroadField"),TEXT("StudioOpenFieldOnly"),TEXT("StudioHanamiYoshinoBCTrial"),TEXT("StudioHanamiDenseLitter"),TEXT("StudioHanamiAutoEye")})
        if(FParse::Param(NewArgs,Flag)||FParse::Value(NewArgs,*(FString(Flag)+TEXT("=")),NewValue))return false;
    if(HanamiAttendedPreviewRequested()||RiverRockDryRequested()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiMeadowEcotone")))return false;
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiSourceStudy")))return false;
    if(ReviewedV2Requested())return ReviewedV2CommandMask()!=ReviewedPreview::PublicDefault;
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    if(!LocalPreviewRequested()||!FParse::Param(Args,TEXT("WildwoodStudioProject"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||
       !FParse::Value(Args,TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir))return false;
    // Private diagnostics remain distinct. Explicitly reject contradictory
    // art, renderer perturbations, physics or material experiment switches.
    for(const TCHAR* Flag:{TEXT("StudioMicroclimateFogTrial"),TEXT("StudioHanamiGeographySurvey"),TEXT("StudioShadeCoverageTrial"),TEXT("StudioShadeUnderstoryTrial"),TEXT("StudioHanamiWalk"),TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioMixedForestWalk"),TEXT("StudioVendorGrassDenseTrial"),TEXT("StudioVendorGrassMeadowTrial"),TEXT("StudioHumidForestFloorTrial"),TEXT("StudioBiomePopulationTrial"),TEXT("WildwoodStudioGroundTrial"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioGroundWeightsA"),TEXT("StudioGroundWeightsB"),
        TEXT("StudioGroundTransmissionWitness"),TEXT("StudioGroundMaterialPhysicsWitness"),TEXT("StudioGroundSSSControl"),TEXT("StudioFernTransmissionTrial"),TEXT("StudioFernTransmissionMotion"),TEXT("StudioLeafTintWitness"),TEXT("StudioSurfaceReadback"),TEXT("StudioGroundWetFilmWitness"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioGroundArtTrial"),TEXT("StudioGroundArtVariations"),TEXT("StudioGroundAccentPositions"),TEXT("StudioGroundAccentMacro"),TEXT("StudioGroundAccentMotion"),TEXT("StudioMossColonies"),TEXT("StudioCanopyGroundResponse"),TEXT("StudioGrassSwardPilot"),TEXT("StudioGrassSwardLush"),TEXT("StudioFernNaturalScale"),TEXT("StudioFernScaleReadback"),TEXT("StudioBermudaNearTrial"),TEXT("StudioBermudaMicroPacking"),TEXT("StudioBermudaOrganicBeds"),TEXT("StudioBermudaFeatheredBeds"),TEXT("StudioOpenBladeGap"),TEXT("StudioBermudaMediumSward"),TEXT("StudioBermudaConformingSward"),TEXT("StudioVendorGrassTrial"),TEXT("StudioBermudaMeasuredPacking"),TEXT("StudioBermudaOpticalWitness"),TEXT("StudioShrub03OpticalWitness"),TEXT("StudioHanamiThe8FloorWitness"),TEXT("StudioHanamiThe8MotionWitness"),TEXT("StudioHanamiThe8MotionArm"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioCanopyTransect"),TEXT("StudioLitterDrifts"),TEXT("StudioDuffBedsMaterial"),TEXT("StudioDuffTileableRockTrial"),TEXT("StudioDuffHabitatOpticsWitness"),TEXT("StudioDuffHabitatOpticsTrial"),TEXT("StudioDuffBedsGeometry"),TEXT("StudioPhotographicReliefTrial"),TEXT("StudioPhotographicReliefWitness"),TEXT("StudioPhotographicReliefUVRebase"),TEXT("StudioGrassBoundsWitness"),TEXT("StudioGrassTightBounds"),TEXT("StudioSlopePockets"),TEXT("StudioSteepSlopeMaterial"),TEXT("StudioSteepSlopeMaterialV2"),TEXT("StudioSteepSlopeMaterialV3"),TEXT("StudioSlopeFaceWitness"),TEXT("StudioTileableRockTrial"),TEXT("StudioTileableRockWitness"),TEXT("StudioShelfTileableRockPair"),TEXT("StudioRockShelfReliefTrial"),TEXT("StudioRockShelfSiteWitness"),TEXT("StudioWaterWeatherWitness"),TEXT("StudioWaterLocalAirWitness"),TEXT("StudioWaterGustSeries"),TEXT("StudioGustStreamlineWitness"),TEXT("StudioControlledGustFront"),TEXT("StudioControlledGustStrong"),TEXT("StudioWaveActionPreview"),TEXT("StudioWaveActionGpuTrial"),TEXT("StudioWaveActionGpuSteady"),TEXT("StudioWaveActionLinearSeed"),TEXT("StudioWaveActionCPUStudy"),TEXT("StudioWaveActionSteadyControl"),TEXT("StudioControlledGustDetail"),TEXT("WildwoodStudioWaterLocalAirTrial"),TEXT("WildwoodStudioWaterLocalAirSpectrumTrial"),TEXT("WildwoodStudioWaterPixelFootprintTrial"),TEXT("StudioTemporal1600"),TEXT("StudioCanopyStreamWitness"),TEXT("StudioCanopyPlanPrefetch"),TEXT("WildwoodStudioWaterOpticsTrial"),TEXT("WildwoodStudioWaterOpticsV2Trial"),TEXT("WildwoodStudioWaterOpticsV3Trial"),TEXT("StudioReferenceKey"),TEXT("StudioReferenceGrade"),TEXT("StudioHighlightContrastWitness"),TEXT("StudioHighlightContrastTrial"),TEXT("StudioDirectKeyWitness"),TEXT("StudioDirectKeyTrial"),TEXT("StudioReferenceVolume"),
        TEXT("StudioTransportSequence"),TEXT("StudioGIScreenTraceSequence"),TEXT("StudioGIShadedStudy"),TEXT("StudioCC0Production"),TEXT("StudioWindOptical"),TEXT("StudioLumenGeometryDiagnostics"),TEXT("StudioWoodOcclusionTrial"),TEXT("StudioCC0AssetsReview"),TEXT("StudioMaterialMatched"),TEXT("StudioSlopeShelves")})if(FParse::Param(Args,Flag))return false;
    FString Value;
    if(FParse::Value(Args,TEXT("StudioMicroclimateFogTrial="),Value))return false;
    if(FParse::Param(Args,TEXT("StudioBermudaAlphaArm"))||FParse::Value(Args,TEXT("StudioBermudaAlphaArm="),Value)||FParse::Param(Args,TEXT("StudioBermudaAlphaBuffer"))||FParse::Value(Args,TEXT("StudioBermudaAlphaBuffer="),Value))return false;
    if(FParse::Value(Args,TEXT("StudioLightTransport="),Value)||FParse::Value(Args,TEXT("StudioFixedEV="),Value)||FParse::Value(Args,TEXT("StudioMaterialBuffer="),Value)||FParse::Value(Args,TEXT("StudioSlopeDiagnosticMode="),Value)||FParse::Value(Args,TEXT("StudioSlopeDiagnosticSequence="),Value)||FParse::Value(Args,TEXT("StudioGustCorridorCandidate="),Value)||FParse::Value(Args,TEXT("StudioShrubMotionBuffer="),Value)||FParse::Param(Args,TEXT("StudioShrubMotionBuffer"))||FParse::Value(Args,TEXT("StudioShrubStemBearing="),Value)||FParse::Param(Args,TEXT("StudioShrubStemBearing"))||FParse::Value(Args,TEXT("StudioFernMotionBuffer="),Value)||FParse::Param(Args,TEXT("StudioFernMotionBuffer"))||FParse::Value(Args,TEXT("StudioGustSurfaceBuffer="),Value)||FParse::Param(Args,TEXT("StudioGustSurfaceBuffer"))||FParse::Value(Args,TEXT("StudioGroundSSSArm="),Value)||FParse::Value(Args,TEXT("StudioLeafTintEndpoint="),Value))return false;
    FPaths::NormalizeDirectoryName(Dir);
    const FString Root=TEXT("D:/UnwrittenLands");
    if(!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir))return false;
    if(FPaths::IsSamePath(Dir,Root/TEXT("StudioPlayerProfile")))return !FApp::IsUnattended()&&!FParse::Param(Args,TEXT("WaymarkTest"))&&!FParse::Param(Args,TEXT("RenderOffscreen"));
    const FString Name=FPaths::GetCleanFilename(Dir);
    return FApp::IsUnattended()&&FParse::Param(Args,TEXT("WaymarkTest"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
        (FParse::Param(Args,TEXT("WildwoodStudioReview"))||FParse::Param(Args,TEXT("WildwoodStudioCoverage")))&&
        FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests"))&&Name.StartsWith(TEXT("WayfinderTest-Studio-"));
#else
    return false;
#endif
}
inline bool LocalPreviewEnabled(const UWorld* World){return Visiting(World)&&LocalPreviewCommandScope();}
}
