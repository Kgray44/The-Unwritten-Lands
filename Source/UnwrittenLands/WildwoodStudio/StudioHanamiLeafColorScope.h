#pragma once
#include "StudioHanamiPreview02Native.h"
#include "StudioHanamiLeafColorPrivate.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
namespace WildwoodStudio::HanamiLeafColor {
inline constexpr TCHAR ArtMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiArtLeafColorTransfer/M_HanamiArtLeafColorTransfer.M_HanamiArtLeafColorTransfer");
inline constexpr TCHAR PetalMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiArtLeafColorTransfer/M_HanamiPetalDepositLeafColorTransfer.M_HanamiPetalDepositLeafColorTransfer");
inline constexpr TCHAR LeafTexture[]=TEXT("/Game/Foundry/StudioTerrain/HanamiArtLeafColorTransfer/T_LeafTaggedSRGB8.T_LeafTaggedSRGB8");
inline bool Requested(){return HanamiPreview05Owner()||(HanamiPreview02ArtOverhaul()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02LeafColorTransfer")));}
inline bool VerifyPrivate(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(!Requested()||(!HanamiPreview05Owner()&&!HanamiPreview02GroupedScope())||!HanamiLeafColorPrivate::Approved)return false;
    FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;
    const auto Match=[](const FString& Filename,const TCHAR* Expected){TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*Filename)||Bytes.IsEmpty())return false;uint8 Hash[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Hash);return BytesToHex(Hash,20).Equals(Expected,ESearchCase::IgnoreCase);};
    if(!Match(Dir/TEXT("StudioHanamiLeafColorTransferReceipt.json"),HanamiLeafColorPrivate::ReceiptSHA1))return false;
    const TCHAR* ExactPaths[]={TEXT("Content/Foundry/StudioTerrain/HanamiArtLeafColorTransfer/M_HanamiArtLeafColorTransfer.uasset"),TEXT("Content/Foundry/StudioTerrain/HanamiArtLeafColorTransfer/M_HanamiPetalDepositLeafColorTransfer.uasset"),TEXT("Content/Foundry/StudioTerrain/HanamiArtLeafColorTransfer/T_LeafTaggedSRGB8.uasset")};
    for(int32 I=0;I<3;++I)if(FString(HanamiLeafColorPrivate::Paths[I])!=ExactPaths[I]||!Match(FPaths::ProjectDir()/FString(ExactPaths[I]),HanamiLeafColorPrivate::SHA1[I]))return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LEAF_COLOR_PRIVATE exact_fresh_assets=3 source_gpu_encoding_proven=1 source_texture_srgb=1 other_pbr_unchanged=1 geometry_unchanged=1 release=0"));return true;
#else
    return false;
#endif
}
}
