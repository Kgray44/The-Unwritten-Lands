#pragma once
#include "StudioRoute.h"
#include "StudioHanamiPetalDepositScope.h"
#include "StudioHanamiLeafColorScope.h"
#include "StudioHanamiArtOpenSubstrateScope.h"
#include "Misc/Paths.h"
namespace WildwoodStudio
{
inline constexpr TCHAR HanamiSpringFloorMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiSpringFloor/M_HanamiSpringFloor.M_HanamiSpringFloor");
inline bool HanamiSpringFloorScope(const TCHAR* Args)
{
    if(HanamiPreview02Requested())return HanamiPreview02Scope();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Dir,Value,EV,Transport;float E=0.f;
    // A separate, explicit V6 or V7 mapped study; ordinary and earlier mapped recipes never opt in.
    const bool V6=FParse::Param(Args,TEXT("StudioHanamiMappedV6")),V7=FParse::Param(Args,TEXT("StudioHanamiMappedV7"));
    if(!HanamiYoshinoCommandScope()||V6==V7||FParse::Value(Args,TEXT("StudioHanamiMappedV7="),Value)||
       FParse::Value(Args,TEXT("StudioHanamiMappedV6="),Value)||!FParse::Param(Args,TEXT("StudioHanamiSpringFloorTrial"))||
       FParse::Value(Args,TEXT("StudioHanamiSpringFloorTrial="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir)||

       !FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
       (!HanamiAutoEyeScope(Args)&&(!FParse::Value(Args,TEXT("StudioFixedEV="),EV)||!LexTryParseString(E,*EV)||!FMath::IsNearlyEqual(E,-4.614979f,.0001f))))return false;
    FPaths::NormalizeDirectoryName(Dir);
    if(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-SpringFloor-"),ESearchCase::CaseSensitive))return false;
    for(const TCHAR* Flag:{TEXT("WildwoodStudioGroundTrial"),TEXT("StudioReferenceVolume"),TEXT("StudioLightingReadback")})
        if(!FParse::Param(Args,Flag))return false;
    for(const TCHAR* Flag:{TEXT("StudioHumidForestFloorTrial"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioGroundWetFilmTrial"),
        TEXT("StudioDuffBedsMaterial"),TEXT("StudioDuffBedsGeometry"),TEXT("StudioDuffTileableRockTrial"),TEXT("StudioDuffHabitatOpticsTrial"),
        TEXT("StudioTileableRockTrial"),TEXT("StudioPhotoReliefUV"),TEXT("StudioSteepSlopeMaterial"),TEXT("StudioSteepSlopeMaterialV2"),
        TEXT("StudioSteepSlopeMaterialV3"),TEXT("StudioSlopeShelves"),TEXT("StudioReferenceGrade"),TEXT("StudioDirectKeyTrial"),
        TEXT("StudioHighlightContrastTrial"),TEXT("StudioMaterialMatched"),TEXT("StudioSurfaceReadback")})if(FParse::Param(Args,Flag))return false;
    return !FParse::Value(Args,TEXT("StudioMaterialBuffer="),Value)&&!FParse::Value(Args,TEXT("StudioSlopeDiagnosticMode="),Value);
#else
    return false;
#endif
}
inline constexpr TCHAR HanamiMappedPigmentMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiMappedPigment/M_HanamiMappedPigment.M_HanamiMappedPigment");
inline constexpr TCHAR HanamiHabitatMosaicMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiHabitatMosaic/M_HanamiHabitatMosaic.M_HanamiHabitatMosaic");
inline constexpr TCHAR HanamiMeadowSurfaceMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiMeadowSurface/M_HanamiMeadowSurface.M_HanamiMeadowSurface");
inline constexpr TCHAR HanamiLitterCoatMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiLitterCoat/M_HanamiLitterCoat.M_HanamiLitterCoat");
inline constexpr TCHAR HanamiFarSubstrateMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiFarSubstrate/M_HanamiFarSubstrate.M_HanamiFarSubstrate");
inline constexpr TCHAR HanamiGroundContinuityMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiGroundContinuity/M_HanamiGroundContinuity.M_HanamiGroundContinuity");
inline constexpr TCHAR HanamiGroundAntiRepeatMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiGroundAntiRepeat/M_HanamiGroundAntiRepeat.M_HanamiGroundAntiRepeat");
inline int32 HanamiGroundAntiRepeatArm(const TCHAR* Args){if(HanamiPreview04Owner())return 1;if(!HanamiPreview02Scope()||!HanamiPreview02RichVisual()||!FApp::IsUnattended()||!HanamiPreview02GroupedScope()||!FParse::Param(Args,TEXT("StudioHanamiPreview02TerrainRaw")))return -1;FString V;if(!FParse::Value(Args,TEXT("StudioHanamiPreview02AntiRepeat="),V))return -1;return V==TEXT("reference")?0:V==TEXT("candidate")?1:-1;}
inline constexpr TCHAR HanamiGroundAntiRepeat3mMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiGroundAntiRepeat3m/M_HanamiGroundAntiRepeat3m.M_HanamiGroundAntiRepeat3m");
inline int32 HanamiGroundAntiRepeat3mArm(const TCHAR* Args){if(HanamiPreview04Owner())return 1;if(HanamiGroundAntiRepeatArm(Args)!=1)return -1;FString V;if(!FParse::Value(Args,TEXT("StudioHanamiPreview02AntiRepeat3m="),V))return -1;return V==TEXT("reference")?0:V==TEXT("candidate")?1:-1;}
inline constexpr TCHAR HanamiRockMossFinishMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiRockMossFinish/M_HanamiRockMossFinish.M_HanamiRockMossFinish");
inline int32 HanamiRockMossFinishArm(const TCHAR* Args){if(HanamiPreview04Owner())return 1;if(HanamiGroundAntiRepeat3mArm(Args)!=1)return -1;FString V;if(!FParse::Value(Args,TEXT("StudioHanamiPreview02RockMossFinish="),V))return -1;return V==TEXT("reference")?0:V==TEXT("candidate")?1:-1;}
inline int32 HanamiGroundContinuityArm(const TCHAR* Args){if(HanamiPreview04Owner())return 3;
    if(!HanamiPreview02Scope()||!FApp::IsUnattended()||!HanamiPreview02GroupedScope())return -1;
    if(HanamiPreview02LandscapeArm()!=HanamiPreview02::LandscapeArm::Off)return 3;
    static const int32 Arm=[Args](){FString V;if(!FParse::Value(Args,TEXT("StudioHanamiPreview02GroundContinuity="),V))return -1;return V==TEXT("reference")?0:V==TEXT("coat")?1:V==TEXT("far")?2:V==TEXT("combined")?3:-1;}();return Arm;
}
inline int32 HanamiFarSubstrateArm(const TCHAR* Args){if(HanamiPreview04Owner())return 1;
    if(!HanamiPreview02Scope()||!FApp::IsUnattended()||!HanamiPreview02GroupedScope())return -1;
    if(const int32 Continuity=HanamiGroundContinuityArm(Args);Continuity>=0)return (Continuity>>1)&1;
    static const int32 Arm=[Args](){FString V;if(!FParse::Value(Args,TEXT("StudioHanamiPreview02FarSubstrate="),V))return -1;return V==TEXT("control")?0:V==TEXT("candidate")?1:-1;}();return Arm;
}
inline int32 HanamiLitterCoatArm(const TCHAR* Args){if(HanamiPreview04Owner())return 1;
    if(!HanamiPreview02Scope()||!FApp::IsUnattended()||!HanamiPreview02GroupedScope())return -1;
    if(const int32 Continuity=HanamiGroundContinuityArm(Args);Continuity>=0)return Continuity&1;
    const auto Composite=HanamiPreview02CompositeArm();
    if(Composite!=HanamiPreview02::WorldCompositeArm::Off)return Composite==HanamiPreview02::WorldCompositeArm::Candidate?1:0;
    static const int32 Arm=[Args](){FString V;if(!FParse::Value(Args,TEXT("StudioHanamiPreview02LitterCoat="),V))return -1;
        return V==TEXT("control")?0:V==TEXT("candidate")?1:-1;}();return Arm;
}
inline int32 HanamiMeadowSurfaceArm(const TCHAR* Args)
{ if(HanamiPreview02Scope())return HanamiPreview02Has(HanamiPreview02::GreenMap)?1:-1; FString Value;if(!FParse::Value(Args,TEXT("StudioHanamiMeadowSurface="),Value))return FParse::Param(Args,TEXT("StudioHanamiMeadowSurface"))?-2:-1;
  return Value==TEXT("control")?0:Value==TEXT("candidate")?1:-2; }
inline bool HanamiMappedPigmentScope(const TCHAR* Args,int32& Arm)
{
    Arm=-1;if(HanamiPreview02Requested()){if(!HanamiPreview02Scope())return false;Arm=HanamiPreview02Has(HanamiPreview02::GreenMap)?1:-1;return true;}
    FString Value,Dir,Unused;
    const bool Mosaic=FParse::Param(Args,TEXT("StudioHanamiHabitatMosaic")),Duff=FParse::Param(Args,TEXT("StudioHanamiHabitatDuff"));
    const int32 MeadowSurfaceArm=HanamiMeadowSurfaceArm(Args);
    if(MeadowSurfaceArm==-2||(MeadowSurfaceArm>=0&&(!Mosaic||Duff)))return false;
    if(FParse::Value(Args,TEXT("StudioHanamiHabitatMosaic="),Unused)||FParse::Value(Args,TEXT("StudioHanamiHabitatDuff="),Unused)||(Duff&&!Mosaic))return false;
    if(!FParse::Value(Args,TEXT("StudioHanamiMappedPigment="),Value))return !Mosaic&&!Duff&&!FParse::Param(Args,TEXT("StudioHanamiMappedPigment"));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(!HanamiSpringFloorScope(Args)||HanamiAttendedPreviewRequested()||!FApp::IsUnattended()||
       !FParse::Param(Args,TEXT("StudioHanamiMappedV7"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||
       !FPaths::GetCleanFilename(Dir).Contains(TEXT("-MappedPigment-"))||
       FParse::Value(Args,TEXT("StudioAtmosphereAerosol="),Unused)||FParse::Value(Args,TEXT("StudioShaftPhaseStudy="),Unused))return false;
    for(const TCHAR* Flag:{TEXT("StudioHanamiAsyncLongWalk"),TEXT("StudioHanamiMeadowEcotone"),TEXT("StudioWaterClearFilmSightline"),
        TEXT("StudioMicroclimateFogTrial"),TEXT("StudioRayFogInjectionWitness"),TEXT("StudioHanamiGeographySurvey")})
        if(FParse::Param(Args,Flag))return false;
    if(Value==TEXT("control"))Arm=0;else if(Value==TEXT("candidate"))Arm=1;else return false;
    if(Mosaic&&(!FParse::Param(Args,TEXT("StudioHanamiCanonicalEye"))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-HabitatMosaic-"))))return false;
    if(MeadowSurfaceArm>=0&&(Arm!=1||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-MeadowSurface-"))))return false;
    if(Duff&&(Arm!=1||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-HabitatDuff-"))))return false;
    return true;
#else
    return false;
#endif
}

inline constexpr TCHAR HanamiArtForestFloorMaster[]=TEXT("/Game/Foundry/StudioTerrain/HanamiArtForestFloor/M_HanamiArtForestFloor.M_HanamiArtForestFloor");
inline const TCHAR* HanamiMappedGroundMaster(const TCHAR* Args,int32 Arm)
{
    if(HanamiArtOpenSubstrateNative::Requested()&&Arm==1)return HanamiPreview02PetalDepositUndercoat()?HanamiArtOpenSubstrateNative::PetalMaster:HanamiArtOpenSubstrateNative::ArtMaster;
    if(HanamiLeafColor::Requested()&&Arm==1)return HanamiPreview02PetalDepositUndercoat()?HanamiLeafColor::PetalMaster:HanamiLeafColor::ArtMaster;
    if(HanamiPreview02PetalDepositUndercoat()&&Arm==1)return HanamiPetalDeposit::Master;
    if(HanamiPreview02ArtOverhaul()&&Arm==1)return HanamiArtForestFloorMaster;
    return Arm<0?HanamiSpringFloorMaster:HanamiGroundContinuityArm(Args)>=0?(HanamiGroundAntiRepeatArm(Args)>=0?(HanamiGroundAntiRepeat3mArm(Args)>=0?(HanamiRockMossFinishArm(Args)>=0?HanamiRockMossFinishMaster:HanamiGroundAntiRepeat3mMaster):HanamiGroundAntiRepeatMaster):HanamiGroundContinuityMaster):HanamiFarSubstrateArm(Args)>=0?HanamiFarSubstrateMaster:HanamiLitterCoatArm(Args)>=0?HanamiLitterCoatMaster:HanamiMeadowSurfaceArm(Args)>=0?HanamiMeadowSurfaceMaster:FParse::Param(Args,TEXT("StudioHanamiHabitatMosaic"))?HanamiHabitatMosaicMaster:HanamiMappedPigmentMaster;
}

}
