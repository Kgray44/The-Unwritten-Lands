#pragma once
// Editor-only private matched ground transmission control. Never mutates a material asset.
#include "CoreMinimal.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Engine/World.h"
namespace WildwoodStudio::SSSTrial {
enum class Arm { Ordinary,Reference,Positive,Negative,CleanReference,CleanPositive,CleanNegative,FernReference,FernPositive,Invalid };
inline Arm Selection(const UWorld* World)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();
    const bool Clean=FParse::Param(Args,TEXT("StudioGroundSSSCleanControl"));
    const bool FernTrial=FParse::Param(Args,TEXT("StudioFernTransmissionTrial"));
    const bool FernMotion=FParse::Param(Args,TEXT("StudioFernTransmissionMotion"));
    FString FernMotionBuffer;
    const bool FernBufferRequested=FParse::Value(Args,TEXT("StudioFernMotionBuffer="),FernMotionBuffer);
    if((FParse::Param(Args,TEXT("StudioFernMotionBuffer"))&&!FernBufferRequested)||
        (FernBufferRequested&&(!FernTrial||!FernMotion||(FernMotionBuffer!=TEXT("BaseColor")&&FernMotionBuffer!=TEXT("ShadingModel")))))return Arm::Invalid;
    if(!FParse::Param(Args,TEXT("StudioGroundSSSControl")))return Clean||FernTrial||FernMotion?Arm::Invalid:Arm::Ordinary;
    if(FParse::Param(Args,TEXT("StudioBermudaMicroPacking"))||FParse::Param(Args,TEXT("StudioBermudaOrganicBeds"))||FParse::Param(Args,TEXT("StudioShrubPopulationTrial"))||FParse::Param(Args,TEXT("StudioBermudaFeatheredBeds"))||FParse::Param(Args,TEXT("StudioOpenBladeGap"))||FParse::Param(Args,TEXT("StudioBermudaMediumSward"))||FParse::Param(Args,TEXT("StudioBermudaConformingSward"))||FParse::Param(Args,TEXT("StudioVendorGrassTrial"))||FParse::Param(Args,TEXT("WildwoodStudioWaterPixelFootprintTrial")))return Arm::Invalid;
    FString ShrubBuffer;if(FParse::Param(Args,TEXT("StudioShrubMotionBuffer"))||FParse::Value(Args,TEXT("StudioShrubMotionBuffer="),ShrubBuffer)||FParse::Param(Args,TEXT("StudioShrubStemBearing"))||FParse::Value(Args,TEXT("StudioShrubStemBearing="),ShrubBuffer))return Arm::Invalid;
    if(FParse::Param(Args,TEXT("StudioBermudaAlphaArm"))||FParse::Value(Args,TEXT("StudioBermudaAlphaArm="),ShrubBuffer)||FParse::Param(Args,TEXT("StudioBermudaAlphaBuffer"))||FParse::Value(Args,TEXT("StudioBermudaAlphaBuffer="),ShrubBuffer))return Arm::Invalid;
    FString Dir,Name;
    if(FernTrial){
        FString EV,Transport;
        if(Clean||!World||!World->IsGameWorld()||World->GetNetMode()!=NM_Standalone||!FApp::IsUnattended()||
            !FParse::Param(Args,TEXT("WaymarkTest"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
            !FParse::Param(Args,TEXT("WildwoodStudioProject"))||!FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||
            !FParse::Param(Args,TEXT("StudioSeatWitness"))||!FParse::Param(Args,TEXT("StudioLightingReadback"))||
            !FParse::Param(Args,TEXT("SaveToUserDir"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||
            !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
            !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-FernTransmission-"))||
            FParse::Param(Args,TEXT("StudioGroundTransmissionWitness"))||FParse::Param(Args,TEXT("StudioGroundMaterialPhysicsWitness"))||
            FParse::Param(Args,TEXT("StudioGroundAccentMotion"))!=FernMotion||FParse::Param(Args,TEXT("StudioGroundAccentMacro"))!=FernMotion||
            (FernMotion&&FParse::Param(Args,TEXT("StudioTemporal1600")))||
            !FParse::Value(Args,TEXT("StudioGroundSSSArm="),Name)||(Name!=TEXT("Reference")&&Name!=TEXT("Positive"))||
            !FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
            !FParse::Value(Args,TEXT("StudioFixedEV="),EV)||EV!=TEXT("-4.614979"))return Arm::Invalid;
        // Driver separately verifies actual 6f75 true-normal review, author/fresh
        // package bytes, all dependencies and retained owner. Marker is a route seal only.
        static const bool FernReceipt=[&](){FString Token;return FFileHelper::LoadFileToString(Token,*FPaths::Combine(Dir,TEXT("FernTransmissionAdmission.txt")))&&
            Token.TrimStartAndEnd()==TEXT("b9bbb78b0ddce495978d5249e6c992f5ee2ae52040b542f5d6824706604e3017:cf413489e42c5ff73cf1290ab960b8dc0155e472b0dd1d47257afdb0a4ef75b3");}();
        if(FernBufferRequested&&!FernMotion)return Arm::Invalid;
        if(FernBufferRequested){
            // The native Lit pair is real but optical tracking was held due to
            // moving shadows. Admit only this separate buffer process + receipt.
            static const bool FernBufferReceipt=[&](){FString Token;return FFileHelper::LoadFileToString(Token,*FPaths::Combine(Dir,TEXT("FernMotionBufferAdmission.txt")))&&
                Token.TrimStartAndEnd()==FString(TEXT("e5bc2a21e5aab6dda4ce6d0d11ef3eebe1b563870e873b1f3f9501069647ff3a:a5d26a039f072fd9bd5a79fd555f6c051ee1b2bd1866b1b9d496b5d4fc135d39:"))+FernMotionBuffer;}();
            if(!FernBufferReceipt)return Arm::Invalid;
        }
        return !FernReceipt?Arm::Invalid:Name==TEXT("Reference")?Arm::FernReference:Arm::FernPositive;
    }
    if(FernMotion) return Arm::Invalid;
    if(!World||!World->IsGameWorld()||World->GetNetMode()!=NM_Standalone||!FApp::IsUnattended()||
        !FParse::Param(Args,TEXT("WaymarkTest"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
        !FParse::Param(Args,TEXT("WildwoodStudioProject"))||!FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||
        !FParse::Param(Args,TEXT("StudioGroundTransmissionWitness"))||!FParse::Param(Args,TEXT("StudioGroundMaterialPhysicsWitness"))||
        !FParse::Param(Args,TEXT("SaveToUserDir"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||
        !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
        !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-SSSControl-"))||
        !FParse::Value(Args,TEXT("StudioGroundSSSArm="),Name))return Arm::Invalid;
    if(Name!=TEXT("Reference")&&Name!=TEXT("Positive")&&Name!=TEXT("Negative"))return Arm::Invalid;
    // Root driver independently seals 12 exact authored packages and their existing dependencies.
    // Admission marker is not a cryptographic package check; it binds the private process to that review.
    static const bool Receipt=[&](){
        FString Token;
        if(Clean){
            // The isolated author/fresh receipt does not exist at source preparation.
            // A separate native driver MUST independently seal its four actual packages
            // and original dependencies. This marker only binds that exact receipt/route.
            FString Fresh;
            if(!FParse::Value(Args,TEXT("StudioGroundSSSCleanFreshSHA="),Fresh)||Fresh.Len()!=64)return false;
            for(TCHAR Ch:Fresh)if(!((Ch>=TEXT('0')&&Ch<=TEXT('9'))||(Ch>=TEXT('a')&&Ch<=TEXT('f'))))return false;
            if(!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-SSSControl-Clean-")))return false;
            return FFileHelper::LoadFileToString(Token,*(FPaths::Combine(Dir,TEXT("StudioSSSCleanControlAdmission.txt"))))&&
                Token.TrimStartAndEnd()==FString(TEXT("7a527225c0d95b8fb51a1fbe2e48d7cad92b7218:"))+Fresh;
        }
        return !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-SSSControl-Clean-"))&&
            FFileHelper::LoadFileToString(Token,*(FPaths::Combine(Dir,TEXT("StudioSSSControlAdmission.txt"))))&&
          Token.TrimStartAndEnd()==TEXT("83d9efd04c787252422cf9b351fda92638bd4a3b16019c8557da10829a5391d8");
    }();
    if(!Receipt)return Arm::Invalid;
    if(Clean)return Name==TEXT("Reference")?Arm::CleanReference:Name==TEXT("Positive")?Arm::CleanPositive:Arm::CleanNegative;
    return Name==TEXT("Reference")?Arm::Reference:Name==TEXT("Positive")?Arm::Positive:Arm::Negative;
#else
    return Arm::Ordinary;
#endif
}
inline const TCHAR* Name(Arm A)
{
    switch(A){case Arm::Reference:return TEXT("Reference");case Arm::Positive:return TEXT("Positive");case Arm::Negative:return TEXT("Negative");case Arm::CleanReference:return TEXT("CleanReference");case Arm::CleanPositive:return TEXT("CleanPositive");case Arm::CleanNegative:return TEXT("CleanNegative");case Arm::FernReference:return TEXT("FernReference");case Arm::FernPositive:return TEXT("FernPositive");case Arm::Ordinary:return TEXT("Ordinary");default:return TEXT("Invalid");}
}
inline bool FernCandidate(Arm A){return A==Arm::FernReference||A==Arm::FernPositive;}
inline const TCHAR* Package(Arm A,bool Grass)
{
    if(A==Arm::Invalid)return nullptr;
    if(A==Arm::FernPositive&&!Grass)return TEXT("/Game/Foundry/StudioSSSCleanGraph/M_FernPositive");
    if(A==Arm::CleanPositive)return Grass?TEXT("/Game/Foundry/StudioSSSCleanGraph/M_GrassPositive"):TEXT("/Game/Foundry/StudioSSSCleanGraph/M_FernPositive");
    if(A==Arm::CleanNegative)return Grass?TEXT("/Game/Foundry/StudioSSSCleanGraph/M_GrassNegative"):TEXT("/Game/Foundry/StudioSSSCleanGraph/M_FernNegative");
    if(A==Arm::Positive)return Grass?TEXT("/Game/Foundry/StudioSSSDerivative/MI_GrassPositive"):TEXT("/Game/Foundry/StudioSSSDerivative/MI_FernPositive");
    if(A==Arm::Negative)return Grass?TEXT("/Game/Foundry/StudioSSSDerivative/MI_GrassNegative"):TEXT("/Game/Foundry/StudioSSSDerivative/MI_FernNegative");
    return Grass?TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingGrass"):TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingFern");
}
inline FString ObjectPath(Arm A,bool Grass)
{
    const TCHAR* P=Package(A,Grass);return P?FString(P)+TEXT(".")+FPaths::GetCleanFilename(P):FString();
}
}
