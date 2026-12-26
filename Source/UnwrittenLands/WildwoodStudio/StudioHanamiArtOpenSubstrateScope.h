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
    return HanamiLeafColor::Requested()&&HanamiPreview02GroupedScope()&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtOpenSubstrate"))&&
        FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-OpenSubstrate-"),ESearchCase::CaseSensitive);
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
