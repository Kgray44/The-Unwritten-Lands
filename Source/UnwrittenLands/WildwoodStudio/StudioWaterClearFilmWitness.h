#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "ProceduralMeshComponent.h"
#include "StudioWaterWeatherWitness.h"
#include "StudioHydraulicWitness.h"
namespace WildwoodStudio::WaterClearFilm {
enum class Arm : uint8 { Ordinary,Invalid,Original,Clear };
inline Arm Requested(const UWorld* World,bool Authority)
{
    FString Value;
    if(!FParse::Value(FCommandLine::Get(),TEXT("StudioWaterClearFilmArm="),Value))return Arm::Ordinary;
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
    return Value==TEXT("Original")?Arm::Original:Value==TEXT("Clear")?Arm::Clear:Arm::Invalid;
#else
    (void)World;(void)Authority;return Arm::Invalid;
#endif
}
inline const TCHAR* Path(Arm Selection){return Selection==Arm::Clear?TEXT("/Game/UnwrittenLands/Environment/M_StudioInlandWaterClearFilmStudy.M_StudioInlandWaterClearFilmStudy"):TEXT("/Game/UnwrittenLands/Environment/M_RiverOutlet.M_RiverOutlet");}
inline bool Read(UProceduralMeshComponent& Sea,Arm Selection,const FString& Stage,bool Log)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(Selection!=Arm::Original&&Selection!=Arm::Clear)return false;
    auto* Mid=Cast<UMaterialInstanceDynamic>(Sea.GetMaterial(0));
    FLinearColor Scattering=FLinearColor::Black,Absorption=FLinearColor::Black;float Phase=0.f,Bed=0.f;
    const bool Good=Mid&&Mid->GetMaterial()&&Mid->GetMaterial()->GetPathName()==Path(Selection)&&
        Mid->GetShadingModels().HasShadingModel(MSM_SingleLayerWater)&&HydraulicFilmReadback(Sea)&&
        Mid->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("ScatterPerCm")),Scattering)&&
        Mid->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("AbsorbPerCm")),Absorption)&&
        Mid->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("PhaseG")),Phase)&&
        Mid->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("SeabedLight")),Bed)&&
        Scattering.Equals(FLinearColor(.00012f,.00038f,.00044f,1.f),1.e-8f)&&
        Absorption.Equals(FLinearColor(.0033f,.0016f,.0011f,1.f),1.e-8f)&&FMath::IsNearlyEqual(Phase,.12f)&&FMath::IsNearlyEqual(Bed,1.f);
    if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_CLEAR_FILM_VOLUME stage=%s ready=%d arm=%s actual=%s scatter_per_cm=%.8f,%.8f,%.8f absorb_per_cm=%.8f,%.8f,%.8f phase=%.6f seabed=%.6f flow_solved=0"),
        *Stage,int32(Good),Selection==Arm::Clear?TEXT("Clear"):TEXT("Original"),Mid&&Mid->GetMaterial()?*Mid->GetMaterial()->GetPathName():TEXT("none"),
        Scattering.R,Scattering.G,Scattering.B,Absorption.R,Absorption.G,Absorption.B,Phase,Bed);
    return Good;
#else
    (void)Sea;(void)Selection;(void)Stage;(void)Log;return false;
#endif
}
}
