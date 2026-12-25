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
enum class Arm { Ordinary,Reference,Positive,Negative,Invalid };
inline Arm Selection(const UWorld* World)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();
    if(!FParse::Param(Args,TEXT("StudioGroundSSSControl")))return Arm::Ordinary;
    FString Dir,Name;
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
        FString Token;return FFileHelper::LoadFileToString(Token,*(FPaths::Combine(Dir,TEXT("StudioSSSControlAdmission.txt"))))&&
          Token.TrimStartAndEnd()==TEXT("83d9efd04c787252422cf9b351fda92638bd4a3b16019c8557da10829a5391d8");
    }();
    if(!Receipt)return Arm::Invalid;
    return Name==TEXT("Reference")?Arm::Reference:Name==TEXT("Positive")?Arm::Positive:Arm::Negative;
#else
    return Arm::Ordinary;
#endif
}
inline const TCHAR* Name(Arm A)
{
    switch(A){case Arm::Reference:return TEXT("Reference");case Arm::Positive:return TEXT("Positive");case Arm::Negative:return TEXT("Negative");case Arm::Ordinary:return TEXT("Ordinary");default:return TEXT("Invalid");}
}
inline const TCHAR* Package(Arm A,bool Grass)
{
    if(A==Arm::Invalid)return nullptr;
    if(A==Arm::Positive)return Grass?TEXT("/Game/Foundry/StudioSSSDerivative/MI_GrassPositive"):TEXT("/Game/Foundry/StudioSSSDerivative/MI_FernPositive");
    if(A==Arm::Negative)return Grass?TEXT("/Game/Foundry/StudioSSSDerivative/MI_GrassNegative"):TEXT("/Game/Foundry/StudioSSSDerivative/MI_FernNegative");
    return Grass?TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingGrass"):TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingFern");
}
inline FString ObjectPath(Arm A,bool Grass)
{
    const TCHAR* P=Package(A,Grass);return P?FString(P)+TEXT(".")+FPaths::GetCleanFilename(P):FString();
}
}
