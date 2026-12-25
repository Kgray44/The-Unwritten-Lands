#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "../Atmosphere/LivingField.h"
#include "StudioVendorPPWind.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
namespace WildwoodStudio::VendorPP {
// No catalog asset path or guessed vendor parameter. The exact private graph
// seal must establish both parameter names and preserve all remaining PBR.
// A caller owns the private MIDs and must never reuse them outside this scope.
struct NativeBinding {
    UMaterialInstanceDynamic* Instance=nullptr;
    FName Direction=NAME_None,Amplitude=NAME_None;
    bool ExactMaterialSeal=false,PrivateInstance=false;
    Calibration Map;
};
inline bool Scope(const AIsland& Owner){
    const auto* World=Owner.GetWorld();
    if(!World||!World->IsGameWorld()||World->GetNetMode()!=NM_Standalone||
       !Owner.HasAuthority()||!FApp::IsUnattended()||IsRunningCommandlet())return false;
    const TCHAR* Args=FCommandLine::Get();
    for(const TCHAR* Flag:{TEXT("game"),TEXT("RenderOffscreen"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("StudioVendorPPWindTrial"),TEXT("SaveToUserDir")})
        if(!FParse::Param(Args,Flag))return false;
    FString Profile;if(!FParse::Value(Args,TEXT("UserDir="),Profile)||FPaths::IsRelative(Profile))return false;
    FPaths::NormalizeDirectoryName(Profile);
    return FPaths::IsSamePath(FPaths::GetPath(Profile),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Profile).StartsWith(TEXT("WayfinderTest-Studio-VendorPP-"));
}
inline Frame SampleAndResolve(const AIsland& Owner,const FVector& Location,const Calibration& Map){
    if(!Scope(Owner))return {};
    const auto* Clock=Owner.GetWorld()->GetGameState();
    const double T=Clock?Clock->GetServerWorldTimeSeconds():Owner.GetWorld()->GetTimeSeconds();
    auto Here=Owner.SampleEnvironment(Location);
    if(!Here.bValid||!FMath::IsNearlyEqual(Here.ServerSeconds,T,.001))return {};
    Here.ServerSeconds=T;Here.Wind=Owner.WindAt(T);Here.Gust=Owner.GustAt(Location,T);
    Here.Rain=Owner.RainAt(Location,T);Here.Wetness=Owner.GroundWetness(T);Here.Climate=Owner.ClimateAt(T);
    const auto Air=Owner.SampleAtmosphere(Location,Here);
    if(!Air.Valid)return {};
    return Resolve(Map,{Air.Wind.x,Air.Wind.y,Air.Seconds,true},T);
}
inline bool Apply(const AIsland& Owner,const FVector& Location,const NativeBinding& Binding){
    if(!Binding.ExactMaterialSeal||!Binding.PrivateInstance||!IsValid(Binding.Instance)||
       Binding.Direction.IsNone()||Binding.Amplitude.IsNone()||Binding.Direction==Binding.Amplitude)return false;
    const Frame Actual=SampleAndResolve(Owner,Location,Binding.Map);
    if(!Actual.Valid)return false;
    // Preserve the graph's original Z/A; no change until calibrated XY and amplitude.
    // Graph audit must prove these controls exist and describe their independent roles.
    FLinearColor OldDirection;float OldAmplitude=0;
    const FMaterialParameterInfo DirectionInfo(Binding.Direction),AmplitudeInfo(Binding.Amplitude);
    if(!Binding.Instance->GetVectorParameterValue(DirectionInfo,OldDirection)||
       !Binding.Instance->GetScalarParameterValue(AmplitudeInfo,OldAmplitude))return false;
    const FLinearColor Intended(static_cast<float>(Actual.X),static_cast<float>(Actual.Y),OldDirection.B,OldDirection.A);
    Binding.Instance->SetVectorParameterValue(Binding.Direction,Intended);
    Binding.Instance->SetScalarParameterValue(Binding.Amplitude,static_cast<float>(Actual.Amplitude));
    FLinearColor Effective;float EffectiveAmplitude=0;
    return Binding.Instance->GetVectorParameterValue(DirectionInfo,Effective)&&
           Binding.Instance->GetScalarParameterValue(AmplitudeInfo,EffectiveAmplitude)&&
           Effective.Equals(Intended,.00001f)&&FMath::IsNearlyEqual(EffectiveAmplitude,static_cast<float>(Actual.Amplitude),.00001f);
}
}
#endif
