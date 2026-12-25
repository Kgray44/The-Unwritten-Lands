#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "StudioRoute.h"

namespace WildwoodStudio::LeafTint
{
// Only the authentic source instances and their actual native audited values.
// BaseColor Tint.A is the original graph's Tint Strength input to a lerp;
// neutral alpha0 bypasses that authored overlay, not the rest of the graph.
constexpr TCHAR SpruceMaterial[]=TEXT("/Game/Megaplant_Library/Tree_Norway_Spruce/Materials/MI_Norway_Spruce_Foliage_01.MI_Norway_Spruce_Foliage_01");
constexpr TCHAR AspenMaterial[]=TEXT("/Game/Megaplant_Library/Tree_European_Aspen/Materials/MI_European_Aspen_Foliage_01.MI_European_Aspen_Foliage_01");
constexpr TCHAR MasterMaterial[]=TEXT("/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MasterMaterials/MA_Foliage_Trees.MA_Foliage_Trees");
enum class EEndpoint:uint8 {Absent,Authored,SpruceNeutral,AspenNeutral,Invalid};
inline EEndpoint Selection()
{
    const TCHAR* Args=FCommandLine::Get();const bool Witness=FParse::Param(Args,TEXT("StudioLeafTintWitness"));FString Endpoint;
    const bool Requested=FParse::Value(Args,TEXT("StudioLeafTintEndpoint="),Endpoint);
    if(!Witness&&!Requested)return EEndpoint::Absent;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Dir;
    if(!Witness||!Requested||LocalPreviewRequested()||!FApp::IsUnattended()||!FParse::Value(Args,TEXT("UserDir="),Dir))return EEndpoint::Invalid;
    FPaths::NormalizeDirectoryName(Dir);
    if(!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-SurfaceReadback-LeafTint-")))return EEndpoint::Invalid;
    for(const TCHAR* Flag:{TEXT("StudioSurfaceReadback"),TEXT("StudioMaterialMatched"),TEXT("WildwoodStudioCoverage"),TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioGroundTrial"),TEXT("StudioLightingReadback"),TEXT("WaymarkTest"),TEXT("SaveToUserDir"),TEXT("RenderOffscreen")})if(!FParse::Param(Args,Flag))return EEndpoint::Invalid;
    for(const TCHAR* Flag:{TEXT("StudioBiomePopulationTrial"),TEXT("StudioGroundWetFilmWitness"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioGroundArtTrial"),TEXT("StudioWoodOcclusionTrial"),TEXT("StudioCanopyTransect"),TEXT("StudioDirectKeyWitness"),TEXT("StudioHighlightContrastWitness"),TEXT("StudioTemporal1600")})if(FParse::Param(Args,Flag))return EEndpoint::Invalid;
    if(Endpoint==TEXT("Authored"))return EEndpoint::Authored;
    if(Endpoint==TEXT("SpruceNeutral"))return EEndpoint::SpruceNeutral;
    if(Endpoint==TEXT("AspenNeutral"))return EEndpoint::AspenNeutral;
#endif
    return EEndpoint::Invalid;
}
inline int32 Species(const FString& Path){return Path==SpruceMaterial?1:Path==AspenMaterial?2:0;}
inline FLinearColor Authored(int32 SpeciesId)
{
    return SpeciesId==1?FLinearColor(.3505209982395172f,.43601399660110474f,.5f,1.f):FLinearColor(.515625f,.44874998927116394f,.31505799293518066f,1.f);
}
inline bool Neutral(EEndpoint Mode,int32 SpeciesId){return (Mode==EEndpoint::SpruceNeutral&&SpeciesId==1)||(Mode==EEndpoint::AspenNeutral&&SpeciesId==2);}
inline FLinearColor EndpointTint(FLinearColor Source,bool bNeutral){if(bNeutral)Source.A=0.f;return Source;}
}
