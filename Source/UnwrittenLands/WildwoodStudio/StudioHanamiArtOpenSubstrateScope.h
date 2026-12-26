#pragma once
#include "StudioHanamiLeafColorScope.h"
#include "StudioHanamiArtOpenSubstratePrivate.h"
#if __has_include("StudioHanamiLivingSurfaceRolesPrivate.h")
#include "StudioHanamiLivingSurfaceRolesPrivate.h"
#else
namespace WildwoodStudio::HanamiLivingSurfaceRolesPrivate {
inline constexpr bool Approved=false;
inline constexpr TCHAR ReceiptSHA1[]=TEXT("");
inline constexpr const TCHAR* Paths[2]={TEXT(""),TEXT("")};
inline constexpr const TCHAR* SHA1[2]={TEXT(""),TEXT("")};
}
#endif
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
namespace WildwoodStudio::HanamiArtOpenSubstrateNative {
inline constexpr TCHAR ArtMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiArtOpenSubstrate/M_HanamiArtOpenSubstrate.M_HanamiArtOpenSubstrate");
inline constexpr TCHAR PetalMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiArtOpenSubstrate/M_HanamiPetalOpenSubstrate.M_HanamiPetalOpenSubstrate");
inline bool Requested(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(HanamiPreview05Owner())return HanamiLeafColor::Requested()&&HanamiOwnerProductionFlag(TEXT("StudioHanamiPreview02ArtOpenSubstrate"));
    FString Dir;
    if(!HanamiLeafColor::Requested()||!HanamiPreview02GroupedScope()||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtOpenSubstrate"))||
       !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;
    const FString Leaf=FPaths::GetCleanFilename(Dir);const auto* Args=FCommandLine::Get();
    // Only the exact centrally admitted next cohort may shorten the name.
    const bool HumanAirLeaf=(HanamiPreview02ArtSurfaceRiparianScope()||Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HAF-r01"),ESearchCase::CaseSensitive)||
        (Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HAS-r01"),ESearchCase::CaseSensitive)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SedimentContour")))||
        (Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HAT-r01"),ESearchCase::CaseSensitive)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassTallOpenStock")))||
        ((Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HST-r01"),ESearchCase::CaseSensitive)||(Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HST-Soil-r01"),ESearchCase::CaseSensitive)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ForestSoilMicrorelief"))))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SedimentContour"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassTallOpenStock"))));
    const bool Compact=(Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-OpenSoil-ShoreBands-LowSward-r01"),ESearchCase::CaseSensitive)||((Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-r01"),ESearchCase::CaseSensitive)||((Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-PBR-r01"),ESearchCase::CaseSensitive)||((Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-PBR-Human-AirFresh-r01"),ESearchCase::CaseSensitive)||HumanAirLeaf)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02HumanLandforms"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirFresh"))))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02LivingSurfaceRoles"))))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiOuterCanopyStock"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtLocalWater"))))&&
        FParse::Param(Args,TEXT("StudioHanamiPreview02TerrainGeomorphology"))&&FParse::Param(Args,TEXT("StudioHanamiPreview02BankCutbanks"))&&
        FParse::Param(Args,TEXT("StudioHanamiPreview02ArtCoherentOpenSubstrate"))&&FParse::Param(Args,TEXT("StudioHanamiShoreDepositBands"))&&FParse::Param(Args,TEXT("StudioHanamiWildGrassLowSward"));
    return Leaf.Contains(TEXT("-OpenSubstrate-"),ESearchCase::CaseSensitive)||Compact;
#else
    return false;
#endif
}
inline bool LivingRequested(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    return Requested()&&HanamiOwnerProductionFlag(TEXT("StudioHanamiPreview02LivingSurfaceRoles"));
#else
    return false;
#endif
}
inline constexpr TCHAR LivingArtMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiLivingSurfaceRoles/M_HanamiLivingSurfaceRoles.M_HanamiLivingSurfaceRoles");
inline constexpr TCHAR LivingPetalMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiLivingSurfaceRoles/M_HanamiPetalLivingSurfaceRoles.M_HanamiPetalLivingSurfaceRoles");
inline const TCHAR* SelectedMaster(bool Petal){
    return LivingRequested()?(Petal?LivingPetalMaster:LivingArtMaster):(Petal?PetalMaster:ArtMaster);
}
inline bool VerifyLivingPrivate(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(!LivingRequested()||!HanamiLivingSurfaceRolesPrivate::Approved)return false;
    FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;
    const auto Match=[](const FString& File,const TCHAR* Expected){TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.IsEmpty())return false;uint8 Hash[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Hash);return BytesToHex(Hash,20).Equals(Expected,ESearchCase::IgnoreCase);};
    if(!Match(Dir/TEXT("StudioHanamiLivingSurfaceRolesReceipt.json"),HanamiLivingSurfaceRolesPrivate::ReceiptSHA1))return false;
    const TCHAR* ExactPaths[]={TEXT("Content/Foundry/StudioTerrain/HanamiLivingSurfaceRoles/M_HanamiLivingSurfaceRoles.uasset"),TEXT("Content/Foundry/StudioTerrain/HanamiLivingSurfaceRoles/M_HanamiPetalLivingSurfaceRoles.uasset")};
    for(int32 I=0;I<2;++I)if(FString(HanamiLivingSurfaceRolesPrivate::Paths[I])!=ExactPaths[I]||!Match(FPaths::ProjectDir()/FString(ExactPaths[I]),HanamiLivingSurfaceRolesPrivate::SHA1[I]))return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LIVING_SURFACE_PRIVATE exact_fresh_assets=2 original_role_textures=1 no_global_tint=1 release=0"));return true;
#else
    return false;
#endif
}
inline bool VerifyPrivate(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(!Requested()||!HanamiArtOpenSubstratePrivate::Approved)return false;
    FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;
    const auto Match=[](const FString& Filename,const TCHAR* Expected){TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*Filename)||Bytes.IsEmpty())return false;uint8 Hash[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Hash);return BytesToHex(Hash,20).Equals(Expected,ESearchCase::IgnoreCase);};
    if(!Match(Dir/TEXT("StudioHanamiArtOpenSubstrateReceipt.json"),HanamiArtOpenSubstratePrivate::ReceiptSHA1))return false;
    const TCHAR* ExactPaths[]={TEXT("Content/Foundry/StudioTerrain/HanamiArtOpenSubstrate/M_HanamiArtOpenSubstrate.uasset"),TEXT("Content/Foundry/StudioTerrain/HanamiArtOpenSubstrate/M_HanamiPetalOpenSubstrate.uasset")};
    for(int32 I=0;I<2;++I)if(FString(HanamiArtOpenSubstratePrivate::Paths[I])!=ExactPaths[I]||!Match(FPaths::ProjectDir()/FString(ExactPaths[I]),HanamiArtOpenSubstratePrivate::SHA1[I]))return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_OPEN_SUBSTRATE_PRIVATE exact_fresh_assets=2 original_pbr_wires=1 corrected_leaf_retained=1 no_geometry_claim=1 release=0"));return true;
#else
    return false;
#endif
}
}
