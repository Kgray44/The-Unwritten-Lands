#pragma once
#include "StudioHanamiLeafColorScope.h"
#include "StudioHanamiArtOpenSubstratePrivate.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
namespace WildwoodStudio::HanamiArtOpenSubstrateNative {
inline constexpr TCHAR ArtMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiArtOpenSubstrate/M_HanamiArtOpenSubstrate.M_HanamiArtOpenSubstrate");
inline constexpr TCHAR PetalMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiArtOpenSubstrate/M_HanamiPetalOpenSubstrate.M_HanamiPetalOpenSubstrate");
inline bool Requested(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Dir;
    if(!HanamiLeafColor::Requested()||!HanamiPreview02GroupedScope()||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtOpenSubstrate"))||
       !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;
    const FString Leaf=FPaths::GetCleanFilename(Dir);const auto* Args=FCommandLine::Get();
    // Only the exact centrally admitted next cohort may shorten the name.
    const bool Compact=(Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-OpenSoil-ShoreBands-LowSward-r01"),ESearchCase::CaseSensitive)||(Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-r01"),ESearchCase::CaseSensitive)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiOuterCanopyStock"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtLocalWater"))))&&
        FParse::Param(Args,TEXT("StudioHanamiPreview02TerrainGeomorphology"))&&FParse::Param(Args,TEXT("StudioHanamiPreview02BankCutbanks"))&&
        FParse::Param(Args,TEXT("StudioHanamiPreview02ArtCoherentOpenSubstrate"))&&FParse::Param(Args,TEXT("StudioHanamiShoreDepositBands"))&&FParse::Param(Args,TEXT("StudioHanamiWildGrassLowSward"));
    return Leaf.Contains(TEXT("-OpenSubstrate-"),ESearchCase::CaseSensitive)||Compact;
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
