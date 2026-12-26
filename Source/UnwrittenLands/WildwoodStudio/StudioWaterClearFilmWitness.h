#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "ProceduralMeshComponent.h"
#include "StudioWaterWeatherWitness.h"
#include "StudioHydraulicWitness.h"
#include "StudioFreshwaterSpectral.h"
namespace WildwoodStudio::WaterClearFilm {
enum class Arm : uint8 { Ordinary,Invalid,Original,Clear };
inline FreshwaterSpectral::Arm FreshwaterArm(){
    FString V;const TCHAR* Args=FCommandLine::Get();
    if(!FParse::Value(Args,TEXT("StudioFreshwaterCDOM="),V))return FParse::Param(Args,TEXT("StudioFreshwaterCDOM"))?FreshwaterSpectral::Arm::Invalid:FreshwaterSpectral::Arm::Off;
    return V==TEXT("Reference")?FreshwaterSpectral::Arm::Reference:V==TEXT("Low")?FreshwaterSpectral::Arm::Low:V==TEXT("Moderate")?FreshwaterSpectral::Arm::Moderate:FreshwaterSpectral::Arm::Invalid;
}
inline const TCHAR* FreshwaterName(FreshwaterSpectral::Arm A){return A==FreshwaterSpectral::Arm::Reference?TEXT("Reference"):A==FreshwaterSpectral::Arm::Low?TEXT("Low"):A==FreshwaterSpectral::Arm::Moderate?TEXT("Moderate"):TEXT("Off");}
inline FLinearColor FreshwaterAbsorption(FreshwaterSpectral::Arm A){
    const auto P=FreshwaterSpectral::Build(A);return FLinearColor(float(P.AbsorptionPerCm[0]),float(P.AbsorptionPerCm[1]),float(P.AbsorptionPerCm[2]),1.f);
}
inline Arm Requested(const UWorld* World,bool Authority)
{
    FString Value;
    const auto CDOM=FreshwaterArm();
    if(CDOM==FreshwaterSpectral::Arm::Invalid)return Arm::Invalid;
    if(!FParse::Value(FCommandLine::Get(),TEXT("StudioWaterClearFilmArm="),Value))return CDOM==FreshwaterSpectral::Arm::Off?Arm::Ordinary:Arm::Invalid;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Dir,Transport,EVText,PhaseArm;float EV=0.f;
    if(!WaterWeatherWitness::FixedWind(World,Authority).IsSet()||
        !FParse::Param(Args,TEXT("StudioHydraulicWitness"))||!FParse::Param(Args,TEXT("StudioHydraulicCloseWitness"))||
        !FParse::Value(Args,TEXT("UserDir="),Dir)||
        !(FParse::Param(Args,TEXT("StudioWaterClearFilmSightline"))?FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-WaterClearFilm-")):FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-WaterAB-ClearFilm-")))||
        !FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
        !FParse::Value(Args,TEXT("StudioFixedEV="),EVText)||!LexTryParseString(EV,*EVText)||!FMath::IsNearlyEqual(EV,-4.614979f,.00001f)||
        FParse::Param(Args,TEXT("StudioLocalPreviewV1"))||FParse::Param(Args,TEXT("StudioReferenceKey"))||
        FParse::Value(Args,TEXT("StudioShaftPhaseStudy="),PhaseArm)||FParse::Param(Args,TEXT("StudioTransportSequence")))return Arm::Invalid;
    if(FreshwaterSpectral::Valid(CDOM)&&(!World||!Authority||!FApp::IsUnattended()||Value!=TEXT("Original")||
       !FParse::Param(Args,TEXT("StudioWaterClearFilmSightline"))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-FreshwaterOptics-"),ESearchCase::CaseSensitive)))return Arm::Invalid;
    return Value==TEXT("Original")?Arm::Original:Value==TEXT("Clear")?Arm::Clear:Arm::Invalid;
#else
    (void)World;(void)Authority;return Arm::Invalid;
#endif
}
inline const TCHAR* Path(Arm Selection){return Selection==Arm::Clear?TEXT("/Game/UnwrittenLands/Environment/M_StudioInlandWaterClearFilmStudy.M_StudioInlandWaterClearFilmStudy"):TEXT("/Game/UnwrittenLands/Environment/M_RiverOutlet.M_RiverOutlet");}
inline bool ApplyFreshwater(UProceduralMeshComponent& Sea,Arm Selection){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const auto A=FreshwaterArm();if(A==FreshwaterSpectral::Arm::Off)return true;
    if(!FreshwaterSpectral::Valid(A)||Selection!=Arm::Original)return false;
    auto* Mid=Cast<UMaterialInstanceDynamic>(Sea.GetMaterial(0));FLinearColor Before,Scatter;float Phase=0.f,Bed=0.f;
    if(!Mid||!Mid->GetMaterial()||Mid->GetMaterial()->GetPathName()!=Path(Arm::Original)||!Mid->GetShadingModels().HasShadingModel(MSM_SingleLayerWater)||
       !Mid->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("AbsorbPerCm")),Before)||!Before.Equals(FLinearColor(.0033f,.0016f,.0011f,1.f),1.e-8f)||
       !Mid->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("ScatterPerCm")),Scatter)||!Scatter.Equals(FLinearColor(.00012f,.00038f,.00044f,1.f),1.e-8f)||
       !Mid->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("PhaseG")),Phase)||!FMath::IsNearlyEqual(Phase,.12f)||
       !Mid->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("SeabedLight")),Bed)||!FMath::IsNearlyEqual(Bed,1.f))return false;
    const FLinearColor Expected=FreshwaterAbsorption(A);if(A!=FreshwaterSpectral::Arm::Reference)Mid->SetVectorParameterValue(TEXT("AbsorbPerCm"),Expected);
    FLinearColor Actual=FLinearColor::Black;const bool Good=Mid->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("AbsorbPerCm")),Actual)&&Actual.Equals(Expected,1.e-8f);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_FRESHWATER_SPECTRAL_BIND arm=%s actual=%d a440_added_per_m=%.6f slope_per_nm=%.6f absorb_per_cm=%.9f,%.9f,%.9f original_native_parameter=1 actual_chemistry_measured=0 surface_and_wind_unchanged=1 release=0"),FreshwaterName(A),int32(Good),FreshwaterSpectral::AddedA440PerM(A),FreshwaterSpectral::SlopePerNm,Actual.R,Actual.G,Actual.B);return Good;
#else
    (void)Sea;(void)Selection;return FreshwaterArm()==FreshwaterSpectral::Arm::Off;
#endif
}
inline bool Read(UProceduralMeshComponent& Sea,Arm Selection,const FString& Stage,bool Log)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(Selection!=Arm::Original&&Selection!=Arm::Clear)return false;
    const auto CDOM=FreshwaterArm();if(CDOM==FreshwaterSpectral::Arm::Invalid||(FreshwaterSpectral::Valid(CDOM)&&Selection!=Arm::Original))return false;
    const FLinearColor ExpectedAbsorption=FreshwaterSpectral::Valid(CDOM)?FreshwaterAbsorption(CDOM):FLinearColor(.0033f,.0016f,.0011f,1.f);
    auto* Mid=Cast<UMaterialInstanceDynamic>(Sea.GetMaterial(0));
    FLinearColor Scattering=FLinearColor::Black,Absorption=FLinearColor::Black;float Phase=0.f,Bed=0.f;
    const bool Good=Mid&&Mid->GetMaterial()&&Mid->GetMaterial()->GetPathName()==Path(Selection)&&
        Mid->GetShadingModels().HasShadingModel(MSM_SingleLayerWater)&&HydraulicFilmReadback(Sea)&&
        Mid->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("ScatterPerCm")),Scattering)&&
        Mid->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("AbsorbPerCm")),Absorption)&&
        Mid->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("PhaseG")),Phase)&&
        Mid->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("SeabedLight")),Bed)&&
        Scattering.Equals(FLinearColor(.00012f,.00038f,.00044f,1.f),1.e-8f)&&
        Absorption.Equals(ExpectedAbsorption,1.e-8f)&&FMath::IsNearlyEqual(Phase,.12f)&&FMath::IsNearlyEqual(Bed,1.f);
    if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_CLEAR_FILM_VOLUME stage=%s ready=%d arm=%s actual=%s scatter_per_cm=%.8f,%.8f,%.8f absorb_per_cm=%.8f,%.8f,%.8f phase=%.6f seabed=%.6f flow_solved=0"),
        *Stage,int32(Good),Selection==Arm::Clear?TEXT("Clear"):TEXT("Original"),Mid&&Mid->GetMaterial()?*Mid->GetMaterial()->GetPathName():TEXT("none"),
        Scattering.R,Scattering.G,Scattering.B,Absorption.R,Absorption.G,Absorption.B,Phase,Bed);
    if(Log&&FreshwaterSpectral::Valid(CDOM))UE_LOG(LogTemp,Display,TEXT("STUDIO_FRESHWATER_SPECTRAL_READ stage=%s arm=%s actual=%d absorb_per_cm=%.9f,%.9f,%.9f scatter_unchanged=%d phase_unchanged=%d actual_chemistry_measured=0 release=0"),*Stage,FreshwaterName(CDOM),int32(Good),Absorption.R,Absorption.G,Absorption.B,int32(Good),int32(Good));
    return Good;
#else
    (void)Sea;(void)Selection;(void)Stage;(void)Log;return false;
#endif
}
}
