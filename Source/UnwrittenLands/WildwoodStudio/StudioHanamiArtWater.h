#pragma once
#include "StudioFreshwaterSpectral.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#if __has_include("StudioHanamiWaterDielectricApproval.h")
#include "StudioHanamiWaterDielectricApproval.h"
#else
namespace WildwoodStudio::HanamiWaterDielectricApproval {
inline constexpr bool Enabled=false;
inline constexpr const TCHAR* AssetSha1=TEXT("");
inline constexpr const TCHAR* AuthorSha1=TEXT("");
inline constexpr const TCHAR* TransferSha1=TEXT("");
}
#endif
namespace WildwoodStudio::HanamiArtWater {
inline constexpr const TCHAR* Path=TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPixelFootprint.M_WildwoodStudioInlandWaterPixelFootprint");
inline constexpr const TCHAR* DielectricPath=TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterDielectric.M_WildwoodStudioInlandWaterDielectric");
inline bool DielectricRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02DielectricWater"));}
inline const TCHAR* MaterialPath(){return DielectricRequested()?DielectricPath:Path;}
inline bool ExactFile(const FString& File,const FString& Expected,int32 Size=0){
    TArray<uint8> Bytes;
    if(Expected.Len()!=40||!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.IsEmpty()||(Size>0&&Bytes.Num()!=Size))return false;
    uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);
    return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
}
inline bool ExactDielectric(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    using namespace HanamiWaterDielectricApproval;
    FString Dir;
    if(!Enabled||!FParse::Param(FCommandLine::Get(),TEXT("unattended"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||
       !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);
    if(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-DielectricWater-"),ESearchCase::CaseSensitive))return false;
    return ExactFile(FPaths::ProjectContentDir()/TEXT("UnwrittenLands/Environment/M_WildwoodStudioInlandWaterDielectric.uasset"),AssetSha1,78164)&&
           ExactFile(Dir/TEXT("StudioHanamiWaterDielectricAuthorFresh.json"),AuthorSha1)&&
           ExactFile(Dir/TEXT("StudioHanamiWaterDielectricAdditiveTransfer.json"),TransferSha1);
#else
    return false;
#endif
}
inline bool ExactSource(){
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPixelFootprint.uasset")))||Bytes.Num()!=77983)return false;
    uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);
    return BytesToHex(Digest,20).Equals(TEXT("6DB336445B94D4179735BD571813E52ACE5ADE4C"),ESearchCase::IgnoreCase)&&(!DielectricRequested()||ExactDielectric());
}
inline FLinearColor Color(const std::array<double,3>& V){return FLinearColor(float(V[0]),float(V[1]),float(V[2]),1.f);}
inline bool Read(UMaterialInstanceDynamic& MID,bool Initial,const FString& Stage,bool Log){
    if(!MID.GetMaterial()||MID.GetMaterial()->GetPathName()!=MaterialPath())return false;
    const auto Reference=FreshwaterSpectral::Build(FreshwaterSpectral::Arm::Reference);
    const auto Low=FreshwaterSpectral::Build(FreshwaterSpectral::Arm::Low);
    FLinearColor Absorb,Scatter;float GridValid=-1.f,Phase=-1.f,Bed=-1.f;
    const auto V=[&](const TCHAR* Key,FLinearColor& Out){return MID.GetVectorParameterValue(FHashedMaterialParameterInfo(FName(Key)),Out);};
    const auto S=[&](const TCHAR* Key,float& Out){return MID.GetScalarParameterValue(FHashedMaterialParameterInfo(FName(Key)),Out);};
    if(!V(TEXT("AbsorbPerCm"),Absorb)||!V(TEXT("ScatterPerCm"),Scatter)||!S(TEXT("StudioLocalAirValid"),GridValid)||
       !S(TEXT("PhaseG"),Phase)||!S(TEXT("SeabedLight"),Bed)||GridValid!=0.f||!Scatter.Equals(Color(Reference.ScatteringPerCm),1.e-7f)||
       !FMath::IsNearlyEqual(Phase,.12f,1.e-6f)||!FMath::IsNearlyEqual(Bed,1.f,1.e-6f))return false;
    // Conservative physically derived freshwater absorption candidate. No observed chemistry,
    // no tint, no change to V6 optical slope/roughness or original material asset.
    if(Initial){if(!Absorb.Equals(Color(Reference.AbsorptionPerCm),1.e-7f))return false;
        MID.SetVectorParameterValue(TEXT("AbsorbPerCm"),Color(Low.AbsorptionPerCm));
        if(!V(TEXT("AbsorbPerCm"),Absorb))return false;}
    if(!Absorb.Equals(Color(Low.AbsorptionPerCm),1.e-7f))return false;
    if(Log&&DielectricRequested()){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DIELECTRIC_WATER stage=%s exact_v6_wave=1 private_author_transfer=1 local_grid_valid=0 action_atlas=0 actual_live_regional_wind=1 spatial_ripple=1 additional_cdom_a440_m1=%.6f absorb_cm=%.9f,%.9f,%.9f scatter_unchanged=1 actual_chemistry=0 actual_gust_cue=0 wet_geometry_unchanged=1 release=0"),*Stage,Low.AddedA440,Absorb.R,Absorb.G,Absorb.B);}
    else if(Log){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_WATER stage=%s exact_v6=1 local_grid_valid=0 action_atlas=0 actual_live_regional_wind=1 spatial_ripple=1 additional_cdom_a440_m1=%.6f absorb_cm=%.9f,%.9f,%.9f scatter_unchanged=1 actual_chemistry=0 actual_gust_cue=0 wet_geometry_unchanged=1 release=0"),*Stage,Low.AddedA440,Absorb.R,Absorb.G,Absorb.B);}
    return true;
}
}
