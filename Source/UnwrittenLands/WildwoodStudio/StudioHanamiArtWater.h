#pragma once
#include "StudioHanamiPreview02Native.h"
#include "StudioFreshwaterSpectral.h"
#include "StudioFreshwaterScattering.h"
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
#if __has_include("StudioHanamiWaterPacketFramesApproval.h")
#include "StudioHanamiWaterPacketFramesApproval.h"
#else
namespace WildwoodStudio::HanamiWaterPacketFramesApproval {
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
inline bool LocalWaterRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtLocalWater"));}
inline bool FreshwaterScatteringRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02FreshwaterScattering"));}
inline constexpr const TCHAR* PacketFramesPath=TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPacketFrames.M_WildwoodStudioInlandWaterPacketFrames");
inline const TCHAR* MaterialPath(){return HanamiPreview02WaterPacketFramesArm()==2?PacketFramesPath:DielectricRequested()?DielectricPath:Path;}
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
    const FString Leaf=FPaths::GetCleanFilename(Dir);
    // Explicit short disposable composite name only; central manifest still
    // binds every raw arm and complete executable revision.
    const bool HumanAirLeaf=(HanamiPreview02ArtSurfaceRiparianScope()||Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HAF-r01"),ESearchCase::CaseSensitive)||
        (Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HAS-r01"),ESearchCase::CaseSensitive)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SedimentContour")))||
        (Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HAT-r01"),ESearchCase::CaseSensitive)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassTallOpenStock")))||
        ((Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HST-r01"),ESearchCase::CaseSensitive)||(Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HST-Soil-r01"),ESearchCase::CaseSensitive)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ForestSoilMicrorelief"))))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SedimentContour"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassTallOpenStock"))));
    const bool Compact=(Leaf.Contains(TEXT("-DWater-PNInfill-OpenArea-CrownFall-Fresh-"),ESearchCase::CaseSensitive)||
       ((Leaf.Contains(TEXT("-DWater-PNInfill-OpenArea-FarGrass-DeepArt-"),ESearchCase::CaseSensitive)||(Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-OpenSubstrate-Small008Witness-r01"),ESearchCase::CaseSensitive)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02TerrainGeomorphology"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiShoreSmall008Witness")))||((Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-OpenSoil-ShoreBands-LowSward-r01"),ESearchCase::CaseSensitive)||((Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-r01"),ESearchCase::CaseSensitive)||((Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-PBR-r01"),ESearchCase::CaseSensitive)||((Leaf.EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-PBR-Human-AirFresh-r01"),ESearchCase::CaseSensitive)||HumanAirLeaf)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02HumanLandforms"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirFresh"))))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02LivingSurfaceRoles"))))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiOuterCanopyStock"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtLocalWater"))))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02TerrainGeomorphology"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02BankCutbanks"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtCoherentOpenSubstrate"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiShoreDepositBands"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassLowSward"))))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02PhysicalMicroClasts"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02LeafColorTransfer"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWildGrassFar"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirLOD"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirRaster"))))&&
       FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02NaturalDryLandforms"))&&
       FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownFallUndercoat"))&&FreshwaterScatteringRequested();
    if((!Compact&&!Leaf.Contains(TEXT("-DielectricWater-"),ESearchCase::CaseSensitive))||
       (Compact||Leaf.Contains(TEXT("-FreshwaterScattering-"),ESearchCase::CaseSensitive))!=FreshwaterScatteringRequested())return false;
    return ExactFile(FPaths::ProjectContentDir()/TEXT("UnwrittenLands/Environment/M_WildwoodStudioInlandWaterDielectric.uasset"),AssetSha1,78164)&&
           ExactFile(Dir/TEXT("StudioHanamiWaterDielectricAuthorFresh.json"),AuthorSha1)&&
           ExactFile(Dir/TEXT("StudioHanamiWaterDielectricAdditiveTransfer.json"),TransferSha1);
#else
    return false;
#endif
}
inline bool ExactPacketFrames(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    using namespace HanamiWaterPacketFramesApproval;
    FString Dir;
    if(!Enabled||HanamiPreview02WaterPacketFramesArm()==0||!DielectricRequested()||!LocalWaterRequested()||!FreshwaterScatteringRequested()||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);
    return ExactFile(FPaths::ProjectContentDir()/TEXT("UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPacketFrames.uasset"),AssetSha1,79207)&&
           ExactFile(Dir/TEXT("StudioHanamiWaterPacketFramesAuthorFresh.json"),AuthorSha1)&&
           ExactFile(Dir/TEXT("StudioHanamiWaterPacketFramesAdditiveTransfer.json"),TransferSha1);
#else
    return false;
#endif
}
inline bool ExactSource(){
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPixelFootprint.uasset")))||Bytes.Num()!=77983)return false;
    uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);
    return BytesToHex(Digest,20).Equals(TEXT("6DB336445B94D4179735BD571813E52ACE5ADE4C"),ESearchCase::IgnoreCase)&&(!DielectricRequested()||ExactDielectric())&&(HanamiPreview02WaterPacketFramesArm()==0||ExactPacketFrames());
}
inline FLinearColor Color(const std::array<double,3>& V){return FLinearColor(float(V[0]),float(V[1]),float(V[2]),1.f);}
inline bool Read(UMaterialInstanceDynamic& MID,bool Initial,const FString& Stage,bool Log){
    if(!MID.GetMaterial()||MID.GetMaterial()->GetPathName()!=MaterialPath())return false;
    const auto Reference=FreshwaterSpectral::Build(FreshwaterSpectral::Arm::Reference);
    const auto Low=FreshwaterSpectral::Build(FreshwaterSpectral::Arm::Low);
    const bool LowScattering=FreshwaterScatteringRequested();
    if(LowScattering&&!DielectricRequested())return false;
    const auto ScatteringExpected=LowScattering?FreshwaterScattering::LowPerCm():Reference.ScatteringPerCm;
    FLinearColor Absorb,Scatter;float GridValid=-1.f,Phase=-1.f,Bed=-1.f;
    const auto V=[&](const TCHAR* Key,FLinearColor& Out){return MID.GetVectorParameterValue(FHashedMaterialParameterInfo(FName(Key)),Out);};
    const auto S=[&](const TCHAR* Key,float& Out){return MID.GetScalarParameterValue(FHashedMaterialParameterInfo(FName(Key)),Out);};
    if(!V(TEXT("AbsorbPerCm"),Absorb)||!V(TEXT("ScatterPerCm"),Scatter)||!S(TEXT("StudioLocalAirValid"),GridValid)||
       !S(TEXT("PhaseG"),Phase)||!S(TEXT("SeabedLight"),Bed)||(GridValid!=0.f&&GridValid!=1.f)||(GridValid!=0.f&&(Initial||!LocalWaterRequested()))||
       !FMath::IsNearlyEqual(Phase,.12f,1.e-6f)||!FMath::IsNearlyEqual(Bed,1.f,1.e-6f))return false;
    // Conservative physically derived freshwater absorption candidate. No observed chemistry,
    // no tint, no change to V6 optical slope/roughness or original material asset.
    if(Initial){if(!Absorb.Equals(Color(Reference.AbsorptionPerCm),1.e-7f)||!Scatter.Equals(Color(Reference.ScatteringPerCm),1.e-7f))return false;
        MID.SetVectorParameterValue(TEXT("AbsorbPerCm"),Color(Low.AbsorptionPerCm));
        if(LowScattering)MID.SetVectorParameterValue(TEXT("ScatterPerCm"),Color(ScatteringExpected));
        if(!V(TEXT("AbsorbPerCm"),Absorb)||!V(TEXT("ScatterPerCm"),Scatter))return false;}
    if(!Absorb.Equals(Color(Low.AbsorptionPerCm),1.e-7f)||!Scatter.Equals(Color(ScatteringExpected),1.e-9f))return false;
    if(Log&&HanamiPreview02WaterPacketFramesArm()!=0){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PACKET_FRAMES_BIND stage=%s arm=%d actual_material=%s grid_valid=%d phase_g=%.6f bed_light=%.6f actual_parameter_readback=1 optical_acceptance=0 release=0"),*Stage,HanamiPreview02WaterPacketFramesArm(),*MID.GetMaterial()->GetPathName(),int32(GridValid),Phase,Bed);
    }
    if(Log&&LowScattering){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FRESHWATER_SCATTER stage=%s exact_v6_wave=1 private_author_transfer=1 molecular_table=1 particle550_m1=%.6f scatter_cm=%.9f,%.9f,%.9f absorb_cm=%.9f,%.9f,%.9f absorption_unchanged=1 phase_g=%.6f bed_light=%.6f local_grid_valid=%d actual_live_regional_wind=1 actual_chemistry=0 actual_gust_cue=0 wet_geometry_unchanged=1 release=0"),*Stage,FreshwaterScattering::LowParticle550PerM,Scatter.R,Scatter.G,Scatter.B,Absorb.R,Absorb.G,Absorb.B,Phase,Bed,int32(GridValid));}
    else if(Log&&DielectricRequested()){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DIELECTRIC_WATER stage=%s exact_v6_wave=1 private_author_transfer=1 local_grid_valid=0 action_atlas=0 actual_live_regional_wind=1 spatial_ripple=1 additional_cdom_a440_m1=%.6f absorb_cm=%.9f,%.9f,%.9f scatter_unchanged=1 actual_chemistry=0 actual_gust_cue=0 wet_geometry_unchanged=1 release=0"),*Stage,Low.AddedA440,Absorb.R,Absorb.G,Absorb.B);}
    else if(Log){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_WATER stage=%s exact_v6=1 local_grid_valid=0 action_atlas=0 actual_live_regional_wind=1 spatial_ripple=1 additional_cdom_a440_m1=%.6f absorb_cm=%.9f,%.9f,%.9f scatter_unchanged=1 actual_chemistry=0 actual_gust_cue=0 wet_geometry_unchanged=1 release=0"),*Stage,Low.AddedA440,Absorb.R,Absorb.G,Absorb.B);}
    return true;
}
}
