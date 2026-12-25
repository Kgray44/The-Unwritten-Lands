#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
namespace WildwoodStudio::BermudaAlphaEdge {
enum class Arm:uint8 {Ordinary,Reference,PadOnly,PadRepair,Invalid};
inline Arm Selection(const TCHAR* Args=FCommandLine::Get()){
    FString Value;
    if(!FParse::Value(Args,TEXT("StudioBermudaAlphaArm="),Value))
        return FParse::Param(Args,TEXT("StudioBermudaAlphaArm"))?Arm::Invalid:Arm::Ordinary;
    if(Value==TEXT("Reference"))return Arm::Reference;
    if(Value==TEXT("PadOnly"))return Arm::PadOnly;
    if(Value==TEXT("PadRepair"))return Arm::PadRepair;
    return Arm::Invalid;
}
inline const TCHAR* Name(Arm A){
    switch(A){case Arm::Ordinary:return TEXT("Ordinary");case Arm::Reference:return TEXT("Reference");case Arm::PadOnly:return TEXT("PadOnly");case Arm::PadRepair:return TEXT("PadRepair");default:return TEXT("Invalid");}
}
inline const TCHAR* Material(Arm A){
    if(A==Arm::PadOnly)return TEXT("/Game/Foundry/StudioBermudaAlphaEdge/M_BermudaRootWindPadOnly.M_BermudaRootWindPadOnly");
    if(A==Arm::PadRepair)return TEXT("/Game/Foundry/StudioBermudaAlphaEdge/M_BermudaRootWindPadRepair.M_BermudaRootWindPadRepair");
    if(A==Arm::Invalid)return nullptr;
    return TEXT("/Game/Foundry/StudioMeadowPrototype/grass_bermuda_01/Materials/M_grass_bermuda_01_RootWind.M_grass_bermuda_01_RootWind");
}
inline const TCHAR* Diffuse(Arm A){
    if(A==Arm::PadOnly)return TEXT("/Game/Foundry/StudioBermudaAlphaEdge/T_BermudaPadOnly.T_BermudaPadOnly");
    if(A==Arm::PadRepair)return TEXT("/Game/Foundry/StudioBermudaAlphaEdge/T_BermudaPadRepair.T_BermudaPadRepair");
    if(A==Arm::Invalid)return nullptr;
    return TEXT("/Game/Foundry/StudioMeadowPrototype/grass_bermuda_01/Textures/T_Diffuse.T_Diffuse");
}
// Authorable existing CC0 derivatives only. SHA1 mirrors the existing native
// per-package check; future driver independently requires SHA256/fresh receipt.
struct Seal {const TCHAR* File;const TCHAR* SHA1;};
inline constexpr Seal Seals[]={
    {TEXT("Content/Foundry/StudioBermudaAlphaEdge/T_BermudaPadOnly.uasset"),TEXT("5057be21afb9a8da554b8d5ad6d9b2e209253838")},
    {TEXT("Content/Foundry/StudioBermudaAlphaEdge/M_BermudaRootWindPadOnly.uasset"),TEXT("8ced9bcc95c500ddad982954fbc87ce8ac65df95")},
    {TEXT("Content/Foundry/StudioBermudaAlphaEdge/T_BermudaPadRepair.uasset"),TEXT("8c6dff1545b25fcbe2bd447b7ea5cd3bf8a95f43")},
    {TEXT("Content/Foundry/StudioBermudaAlphaEdge/M_BermudaRootWindPadRepair.uasset"),TEXT("3fa659d85f6d8894331af549e674423741493e37")}
};
inline bool Scoped(Arm A,const TCHAR* Args,const FString& Profile){
    if(A==Arm::Ordinary)return !FParse::Param(Args,TEXT("StudioBermudaAlphaBuffer"))&&!FString(Args).Contains(TEXT("StudioBermudaAlphaBuffer="));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    return A!=Arm::Invalid&&Profile.StartsWith(TEXT("WayfinderTest-Studio-Coverage-Bermuda-AlphaEdge-"))&&
        FParse::Param(Args,TEXT("StudioBermudaNearTrial"))&&FParse::Param(Args,TEXT("StudioBermudaOpticalWitness"))&&
        !FParse::Param(Args,TEXT("StudioBermudaMicroPacking"))&&!FParse::Param(Args,TEXT("StudioBermudaMeasuredPacking"))&&
        !FParse::Param(Args,TEXT("StudioBermudaOrganicBeds"))&&!FParse::Param(Args,TEXT("StudioBermudaFeatheredBeds"))&&!FParse::Param(Args,TEXT("StudioCanopyTransect"));
#else
    return false;
#endif
}
}
