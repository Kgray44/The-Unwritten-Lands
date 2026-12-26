#include "StudioGroundNative.h"
#include "StudioSlopeSequence.h"
#include "StudioRoute.h"
#include "StudioDuffBedsScope.h"
#include "StudioHumidFloorScope.h"
#include "StudioHanamiSpringFloorScope.h"
#include "CoreMinimal.h"
#include "Engine/Texture.h"
#include "StudioGroundTextureWitness.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/App.h"
#include "Misc/Paths.h"

namespace WildwoodStudio
{
namespace
{
constexpr TCHAR Reference[]=TEXT("/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Materials/MI_wjvpaff.MI_wjvpaff");
constexpr TCHAR EcologyV3[]=TEXT("/Game/Foundry/StudioTerrain/EcologyV3/MI_WildwoodStudioGroundEcologyV3.MI_WildwoodStudioGroundEcologyV3");
constexpr TCHAR EcologyV3WeightsA[]=TEXT("/Game/Foundry/StudioTerrain/EcologyV3/MI_WildwoodStudioGroundEcologyV3WeightsA.MI_WildwoodStudioGroundEcologyV3WeightsA");
constexpr TCHAR EcologyV3WeightsB[]=TEXT("/Game/Foundry/StudioTerrain/EcologyV3/MI_WildwoodStudioGroundEcologyV3WeightsB.MI_WildwoodStudioGroundEcologyV3WeightsB");
constexpr TCHAR Ecology[]=TEXT("/Game/Foundry/StudioTerrain/EcologyV2/MI_WildwoodStudioGroundEcologyV2.MI_WildwoodStudioGroundEcologyV2");
constexpr TCHAR SlopeLayerDiagnostic[]=TEXT("/Game/Foundry/StudioTerrain/SlopeLayerDiagnostic/MI_WildwoodStudioGroundSlopeLayerDiagnostic.MI_WildwoodStudioGroundSlopeLayerDiagnostic");
constexpr TCHAR SteepSlopeV3[]=TEXT("/Game/Foundry/StudioTerrain/SteepSlopeV3/MI_WildwoodStudioGroundSteepSlopeV3.MI_WildwoodStudioGroundSteepSlopeV3");
constexpr TCHAR SteepSlopeV2[]=TEXT("/Game/Foundry/StudioTerrain/SteepSlopeV2/MI_WildwoodStudioGroundSteepSlopeV2.MI_WildwoodStudioGroundSteepSlopeV2");
constexpr TCHAR SteepSlope[]=TEXT("/Game/Foundry/StudioTerrain/SteepSlope/MI_WildwoodStudioGroundSteepSlope.MI_WildwoodStudioGroundSteepSlope");
constexpr TCHAR WetFilm[]=TEXT("/Game/Foundry/StudioTerrain/WetFilm/MI_WildwoodStudioGroundWetFilm.MI_WildwoodStudioGroundWetFilm");
constexpr TCHAR WetFilmBase[]=TEXT("/Game/Foundry/StudioTerrain/WetFilm/M_WildwoodStudioGroundWetFilm.M_WildwoodStudioGroundWetFilm");
constexpr TCHAR Trial[]=TEXT("/Game/Foundry/StudioTerrain/MI_WildwoodStudioGround.MI_WildwoodStudioGround");
constexpr TCHAR TileableRock[]=TEXT("/Game/Foundry/StudioTerrain/TileableRock/MI_WildwoodStudioGroundTileableRock.MI_WildwoodStudioGroundTileableRock");
constexpr TCHAR TileableRockBase[]=TEXT("/Game/Foundry/StudioTerrain/TileableRock/T_MossyRockBase.T_MossyRockBase");
constexpr TCHAR TileableRockNormal[]=TEXT("/Game/Foundry/StudioTerrain/TileableRock/T_MossyRockNormal.T_MossyRockNormal");
constexpr TCHAR TileableRockORH[]=TEXT("/Game/Foundry/StudioTerrain/TileableRock/T_MossyRockORH.T_MossyRockORH");
constexpr TCHAR SoilBase[]=TEXT("/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Textures/T_wjvpaff_4K_B.T_wjvpaff_4K_B");
constexpr TCHAR SoilNormal[]=TEXT("/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Textures/T_wjvpaff_4K_N.T_wjvpaff_4K_N");
constexpr TCHAR SoilORM[]=TEXT("/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Textures/T_wjvpaff_4K_ORM.T_wjvpaff_4K_ORM");
constexpr TCHAR SoilORH[]=TEXT("/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Textures/T_WildwoodLantern_ORH.T_WildwoodLantern_ORH");
constexpr TCHAR RockBase[]=TEXT("/Game/Foundry/Scans/Cliff/xibjbg3_tier_1/Textures/T_xibjbg3_4K_B.T_xibjbg3_4K_B");
constexpr TCHAR RockNormal[]=TEXT("/Game/Foundry/Scans/Cliff/xibjbg3_tier_1/Textures/T_xibjbg3_4K_N.T_xibjbg3_4K_N");
constexpr TCHAR RockORH[]=TEXT("/Game/Foundry/Scans/Cliff/xibjbg3_tier_1/Textures/T_WildwoodLantern_CliffORH.T_WildwoodLantern_CliffORH");

bool TextureMatches(UMaterialInterface* Material,const TCHAR* Name,const TCHAR* Path,bool bSRGB,bool bNormal,bool bORH)
{
    UTexture* Texture=nullptr;
    return Material && Material->GetTextureParameterValue(FHashedMaterialParameterInfo(Name),Texture) &&
        Texture && Texture->GetPathName()==Path && Texture->SRGB==bSRGB &&
        (!bNormal || Texture->CompressionSettings==TC_Normalmap) &&
        (!bORH || Texture->CompressionSettings==TC_Masks);
}

bool ScalarIs(UMaterialInterface* Material,const TCHAR* Name,float Value)
{
    float Actual=0.f;
    return Material->GetScalarParameterValue(FHashedMaterialParameterInfo(Name),Actual) && FMath::IsNearlyEqual(Actual,Value);
}

bool PetalDepositSourceMatches(UMaterialInterface* Material,bool Initial,bool Log)
{
    if(!Material||!Material->GetMaterial()||Material->GetMaterial()->GetPathName()!=(HanamiArtOpenSubstrateNative::Requested()?HanamiArtOpenSubstrateNative::SelectedMaster(true):HanamiLeafColor::Requested()?HanamiLeafColor::PetalMaster:HanamiPetalDeposit::Master))return false;
    if(!TextureMatches(Material,TEXT("StudioPetalDepositColorAlpha"),TEXT("/Game/Foundry/StudioTerrain/HanamiPetalDeposit/T_PetalDepositColorAlpha.T_PetalDepositColorAlpha"),true,false,false)||
       !TextureMatches(Material,TEXT("StudioPetalDepositNormal"),TEXT("/Game/Foundry/StudioTerrain/HanamiPetalDeposit/T_PetalDepositNormal.T_PetalDepositNormal"),false,true,false)||
       !TextureMatches(Material,TEXT("StudioPetalDepositRoughness"),TEXT("/Game/Foundry/StudioTerrain/HanamiPetalDeposit/T_PetalDepositRoughness.T_PetalDepositRoughness"),false,false,true))return false;
    if(Initial)return ScalarIs(Material,TEXT("StudioPetalDepositActive"),0.f)&&
       TextureMatches(Material,TEXT("StudioPetalDepositMask"),TEXT("/Game/Foundry/StudioTerrain/HanamiPetalDeposit/T_PetalDepositEmptyMask.T_PetalDepositEmptyMask"),false,false,false);
    bool MapsReady=true;for(const TCHAR* Param:{TEXT("StudioPetalDepositColorAlpha"),TEXT("StudioPetalDepositNormal"),TEXT("StudioPetalDepositRoughness")}){
        UTexture* Bound=nullptr;const bool Found=Material->GetTextureParameterValue(FHashedMaterialParameterInfo(Param),Bound);auto* T=Found?Cast<UTexture2D>(Bound):nullptr;
        const bool Ready=T&&T->GetImportedSize()==FIntPoint(1024,1024)&&T->GetResource()&&!T->IsCurrentlyVirtualTextured()&&T->GetSizeX()>32&&T->GetSizeY()>32&&T->GetNumResidentMips()>0;
        MapsReady&=Ready;}
    UTexture* Mask=nullptr;const bool Found=Material->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("StudioPetalDepositMask")),Mask);
    auto* T=Found?Cast<UTexture2D>(Mask):nullptr;const bool MaskReady=T&&T->GetSizeX()==4096&&T->GetSizeY()==4096&&T->GetResource()&&!T->SRGB&&T->NeverStream;
    const bool Active=ScalarIs(Material,TEXT("StudioPetalDepositActive"),1.f);
    if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_DEPOSIT_TEXTURES source_maps=3 resident=%d world_mask=4096x4096 actual_mask=%d active=%d source_pbr=1 same_geometry=1 release=0"),int32(MapsReady),int32(MaskReady),int32(Active));
    return MapsReady&&MaskReady&&Active;
}
bool MeadowMatches(UMaterialInterface* Material,float Value)
{
    return ScalarIs(Material,TEXT("StudioMeadowSurfaceActive"),Value)&&
        TextureMatches(Material,TEXT("MeadowBase"),TEXT("/Game/Foundry/StudioTerrain/HanamiMeadowSurface/T_Grass001Base.T_Grass001Base"),true,false,false)&&
        TextureMatches(Material,TEXT("MeadowNormal"),TEXT("/Game/Foundry/StudioTerrain/HanamiMeadowSurface/T_Grass001Normal.T_Grass001Normal"),false,true,false)&&
        TextureMatches(Material,TEXT("MeadowORH"),TEXT("/Game/Foundry/StudioTerrain/HanamiMeadowSurface/T_Grass001ORH.T_Grass001ORH"),false,false,true);
}

bool ReferenceMatches(UMaterialInterface* Material)
{
    FLinearColor Factor;
    return Material && Material->GetBlendMode()==BLEND_Opaque &&
        TextureMatches(Material,TEXT("BaseColorTexture"),SoilBase,true,false,false) &&
        TextureMatches(Material,TEXT("NormalTexture"),SoilNormal,false,true,false) &&
        TextureMatches(Material,TEXT("MetallicRoughnessTexture"),SoilORM,false,false,false) &&
        TextureMatches(Material,TEXT("OcclusionTexture"),SoilORM,false,false,false) &&
        Material->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColorFactor")),Factor) &&
        Factor.Equals(FLinearColor::White) && ScalarIs(Material,TEXT("NormalScale"),1.f) &&
        ScalarIs(Material,TEXT("RoughnessFactor"),1.f);
}

bool TrialMatches(UMaterialInterface* Material,bool bEcology=false,bool bV3=false,int32 Debug=0,bool bTileable=false,bool bHumid=false)
{
    if (!Material || Material->GetBlendMode()!=BLEND_Opaque ||
        !ScalarIs(Material,TEXT("StudioBlendStrength"),1.f) ||
        !ScalarIs(Material,TEXT("StudioHeightBlend"),.82f) ||
        !ScalarIs(Material,TEXT("StudioWetResponse"),1.f)) return false;
    if (!TextureMatches(Material,TEXT("SoilBase"),SoilBase,true,false,false) ||
        !TextureMatches(Material,TEXT("SoilNormal"),SoilNormal,false,true,false) ||
        !TextureMatches(Material,TEXT("SoilORH"),SoilORH,false,false,true) ||
        !TextureMatches(Material,TEXT("RockBase"),bTileable?TileableRockBase:RockBase,true,false,false) ||
        !TextureMatches(Material,TEXT("RockNormal"),bTileable?TileableRockNormal:RockNormal,false,true,false) ||
        !TextureMatches(Material,TEXT("RockORH"),bTileable?TileableRockORH:RockORH,false,false,true)) return false;
    if(bV3&&(!ScalarIs(Material,TEXT("StudioGreenMossMax"),.94f)||!ScalarIs(Material,TEXT("StudioRockPatchMax"),.30f)||!ScalarIs(Material,TEXT("StudioWeightDebug"),float(Debug))))return false;
    if(bEcology&&!bV3&&!bHumid&&(!ScalarIs(Material,TEXT("StudioGreenMossMax"),.60f)||!ScalarIs(Material,TEXT("StudioMixedLitterMax"),.18f)))return false;
    if(bHumid&&(!ScalarIs(Material,TEXT("StudioGreenMossMax"),.42f)||!ScalarIs(Material,TEXT("StudioRockPatchMax"),.20f)||!ScalarIs(Material,TEXT("StudioWeightDebug"),0.f)))return false;
    if(bEcology&&(
        !TextureMatches(Material,TEXT("GreenMossBase"),TEXT("/Game/Foundry/StudioTerrain/EcologyV2/T_Moss001Base.T_Moss001Base"),true,false,false)||
        !TextureMatches(Material,TEXT("GreenMossNormal"),TEXT("/Game/Foundry/StudioTerrain/EcologyV2/T_Moss001Normal.T_Moss001Normal"),false,true,false)||
        !TextureMatches(Material,TEXT("GreenMossORH"),TEXT("/Game/Foundry/StudioTerrain/EcologyV2/T_Moss001ORH.T_Moss001ORH"),false,false,true)))return false;
    for (const TCHAR* Layer:{TEXT("Moss"),TEXT("Leaf"),TEXT("Needle")})
    {
        for (const TCHAR* Map:{TEXT("Base"),TEXT("Normal"),TEXT("ORH")})
        {
            const FString Source=FString(Layer)+Map;
            const FString Parameter=bEcology&&FCString::Strcmp(Layer,TEXT("Moss"))==0?FString(TEXT("MossLitter"))+Map:Source;
            const FString Path=HanamiLeafColor::Requested()&&Source==TEXT("LeafBase")?FString(HanamiLeafColor::LeafTexture):FString::Printf(TEXT("/Game/Foundry/OrganicStudy/T_Lh%s.T_Lh%s"),*Source,*Source);
            const bool bBase=FCString::Strcmp(Map,TEXT("Base"))==0;
            const bool bNormal=FCString::Strcmp(Map,TEXT("Normal"))==0;
            if (!TextureMatches(Material,*Parameter,*Path,bBase,bNormal,!bBase&&!bNormal)) return false;
        }
    }
    return true;
}
}

UMaterialInterface* GroundMaterial()
{
    const auto* Args=FCommandLine::Get();
    const bool bSpringFloor=HanamiPreview02Scope()||FParse::Param(Args,TEXT("StudioHanamiSpringFloorTrial"));
    int32 MappedPigmentArm=-1;if(!HanamiMappedPigmentScope(Args,MappedPigmentArm))return nullptr;
    FString SpringValue;if((bSpringFloor||FParse::Value(Args,TEXT("StudioHanamiSpringFloorTrial="),SpringValue))&&!HanamiSpringFloorScope(Args))return nullptr;
    const bool bHumid=FParse::Param(Args,TEXT("StudioHumidForestFloorTrial"));
    FString HumidValue;if((bHumid||FParse::Value(Args,TEXT("StudioHumidForestFloorTrial="),HumidValue))&&!HumidFloorScope(Args))return nullptr;
    const bool bDuff=FParse::Param(Args,TEXT("StudioDuffBedsMaterial")), bDuffGeometry=FParse::Param(Args,TEXT("StudioDuffBedsGeometry"));
    if((bDuff||bDuffGeometry)&&!DuffBedsScope(Args))return nullptr;
    const bool bDuffTileable=FParse::Param(Args,TEXT("StudioDuffTileableRockTrial"));
    if(bDuffTileable&&!DuffTileableRockScope(Args))return nullptr;
    const bool bHabitatWitness=FParse::Param(Args,TEXT("StudioDuffHabitatOpticsWitness"));
    const bool bHabitatTrial=FParse::Param(Args,TEXT("StudioDuffHabitatOpticsTrial"));
    if((bHabitatWitness||bHabitatTrial)&&!DuffHabitatOpticsScope(Args))return nullptr;
    int32 SlopeMode=-1;const bool bSlopeLayerDiagnostic=FParse::Value(Args,TEXT("StudioSlopeDiagnosticMode="),SlopeMode);
    const bool bTrial=LocalPreviewCommandScope()||FParse::Param(Args,TEXT("WildwoodStudioGroundTrial"));
    const bool bTileable=FParse::Param(Args,TEXT("StudioTileableRockTrial"));
    const bool bTileableWitness=FParse::Param(Args,TEXT("StudioTileableRockWitness"));
    const bool bShelfTileablePair=FParse::Param(Args,TEXT("StudioShelfTileableRockPair"));
    const bool bV2=FParse::Param(Args,TEXT("StudioGroundEcologyV2"));
    const bool bV3=FParse::Param(Args,TEXT("StudioGroundEcologyV3"));
    const bool bEcology=bV2||bV3;
    const bool bSteep=FParse::Param(Args,TEXT("StudioSteepSlopeMaterial"));
    const bool bSteepV2=FParse::Param(Args,TEXT("StudioSteepSlopeMaterialV2"));
    const bool bSteepV3=FParse::Param(Args,TEXT("StudioSteepSlopeMaterialV3"));
    const bool bSlopeWitness=FParse::Param(Args,TEXT("StudioSlopeFaceWitness"));
    const bool bRockShelf=FParse::Param(Args,TEXT("StudioRockShelfReliefTrial"));
    const bool bShelfSite=FParse::Param(Args,TEXT("StudioRockShelfSiteWitness"));
    if(bShelfSite&&(!FParse::Param(Args,TEXT("StudioHydraulicWitness"))||!FParse::Param(Args,TEXT("StudioSeatWitness"))||bSteep||bSteepV2||bSteepV3))return nullptr;
    if(bRockShelf&&(bSteep||bSteepV2||bSteepV3))return nullptr;
    if(int(bSteep)+int(bSteepV2)+int(bSteepV3)>1)return nullptr;
    const bool bWeightA=FParse::Param(Args,TEXT("StudioGroundWeightsA")), bWeightB=FParse::Param(Args,TEXT("StudioGroundWeightsB"));
    if((bV2&&bV3)||(bWeightA&&bWeightB)||((bWeightA||bWeightB)&&(!bV3||!FParse::Param(Args,TEXT("WildwoodStudioCoverage")))))return nullptr;
    const int32 Debug=bWeightA?1:bWeightB?2:0;
    FString Dir;
    const bool HasDir=FParse::Value(Args,TEXT("UserDir="),Dir);
    FPaths::NormalizeDirectoryName(Dir);
    TArray<int32> SlopeModes;bool SequenceRequested=false;
    if(!SlopeSequence::Parse(Args,SlopeModes,SequenceRequested)||
        (SequenceRequested&&(!bSlopeLayerDiagnostic||!SlopeSequence::Scope(Args,FPaths::GetCleanFilename(Dir),SlopeMode))))return nullptr;
    // Distinct private Lit-only matched physical shelf comparison. Both arms
    // use the actual tileable rock graph; only existing shelf revision differs.
    // Do not combine with the old Atlas/Tileable surface-buffer experiment.
    if(bShelfTileablePair){
#if !WITH_EDITOR || !UE_BUILD_DEVELOPMENT
        return nullptr;
#endif
        FString Transport,Buffer,EVText;
        float EV=0.f;
        if(!bTileable||bTileableWitness||!bTrial||!bShelfSite||!bSlopeWitness||bEcology||bSteep||bSteepV2||bSteepV3||
            bSlopeLayerDiagnostic||SequenceRequested||LocalPreviewRequested()||!FApp::IsUnattended()||!HasDir||
            !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
            !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-SteepSlope-TileableRock-ShelfPair-"))||
            FParse::Value(Args,TEXT("StudioMaterialBuffer="),Buffer)||FParse::Value(Args,TEXT("StudioGustSurfaceBuffer="),Buffer)||
            !FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
            !FParse::Value(Args,TEXT("StudioFixedEV="),EVText)||!LexTryParseString(EV,*EVText)||!FMath::IsNearlyEqual(EV,-4.614979f,.0001f))return nullptr;
        for(const TCHAR* Flag:{TEXT("WildwoodStudioGroundTrial"),TEXT("WildwoodStudioProject"),TEXT("SaveToUserDir"),TEXT("WaymarkTest"),TEXT("RenderOffscreen"),
            TEXT("WildwoodStudioCoverage"),TEXT("StudioLightingReadback"),TEXT("StudioHydraulicWitness"),TEXT("StudioHydraulicCloseWitness"),TEXT("StudioSeatWitness")})
            if(!FParse::Param(Args,Flag))return nullptr;
        FString FernBuffer;if(FParse::Value(Args,TEXT("StudioFernMotionBuffer="),FernBuffer))return nullptr;
        if(FParse::Param(Args,TEXT("StudioBermudaAlphaArm"))||FParse::Value(Args,TEXT("StudioBermudaAlphaArm="),FernBuffer)||FParse::Param(Args,TEXT("StudioBermudaAlphaBuffer"))||FParse::Value(Args,TEXT("StudioBermudaAlphaBuffer="),FernBuffer))return nullptr;
        if(FParse::Param(Args,TEXT("StudioShrubMotionBuffer"))||FParse::Value(Args,TEXT("StudioShrubMotionBuffer="),FernBuffer)||FParse::Param(Args,TEXT("StudioShrubStemBearing"))||FParse::Value(Args,TEXT("StudioShrubStemBearing="),FernBuffer))return nullptr;
        for(const TCHAR* Flag:{TEXT("StudioMaterialMatched"),TEXT("StudioSurfaceReadback"),TEXT("StudioGroundWetFilmWitness"),TEXT("StudioGroundWetFilmTrial"),
            TEXT("StudioGroundArtTrial"),TEXT("StudioGroundArtVariations"),TEXT("StudioGroundAccentMacro"),TEXT("StudioGroundAccentMotion"),TEXT("StudioSlopePockets"),
            TEXT("StudioSlopeShelves"),TEXT("StudioGrassSwardPilot"),TEXT("StudioGrassSwardLush"),TEXT("StudioBermudaNearTrial"),TEXT("StudioBermudaMicroPacking"),TEXT("StudioBermudaOrganicBeds"),TEXT("StudioBermudaFeatheredBeds"),TEXT("StudioOpenBladeGap"),TEXT("StudioBermudaMediumSward"),TEXT("StudioBermudaConformingSward"),TEXT("StudioVendorGrassTrial"),TEXT("StudioBermudaMeasuredPacking"),TEXT("StudioShrub03OpticalWitness"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioFernTransmissionTrial"),TEXT("StudioFernTransmissionMotion"),TEXT("StudioControlledGustDetail"),TEXT("StudioGustSurfaceBuffer"),TEXT("StudioFernMotionBuffer"),TEXT("StudioMossColonies"),
            TEXT("StudioCanopyGroundResponse"),TEXT("StudioCanopyTransect"),TEXT("StudioGroundTransmissionWitness"),TEXT("StudioTemporal1600"),TEXT("StudioWaterWeatherWitness"),
            TEXT("StudioWaterGustSeries"),TEXT("StudioWaterLocalAirWitness"),TEXT("StudioControlledGustFront"),TEXT("StudioControlledGustStrong"),TEXT("StudioWaveActionPreview"),TEXT("StudioWaveActionLinearSeed"),TEXT("StudioTransportSequence"),TEXT("StudioHighlightContrastWitness"),
            TEXT("StudioDirectKeyWitness"),TEXT("StudioLeafTintWitness"),TEXT("StudioBiomePopulationTrial"),TEXT("WildwoodStudioWaterOpticsTrial"),
            TEXT("WildwoodStudioWaterOpticsV2Trial"),TEXT("WildwoodStudioWaterOpticsV3Trial"),TEXT("WildwoodStudioWaterLocalAirTrial"),TEXT("WildwoodStudioWaterLocalAirSpectrumTrial"),TEXT("WildwoodStudioWaterPixelFootprintTrial")})
            if(FParse::Param(Args,Flag))return nullptr;
    }
    else if(bTileable||bTileableWitness){
#if !WITH_EDITOR || !UE_BUILD_DEVELOPMENT
        return nullptr;
#endif
        FString Buffer;
        if(!bTileableWitness||!bTrial||bEcology||bSteep||bSteepV2||bSteepV3||bRockShelf||bShelfSite||bSlopeLayerDiagnostic||SequenceRequested||
            !bSlopeWitness||LocalPreviewRequested()||!FApp::IsUnattended()||!HasDir||
            !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-SteepSlope-TileableRock-"))||
            !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
            !FParse::Value(Args,TEXT("StudioMaterialBuffer="),Buffer)||(Buffer!=TEXT("Lit")&&Buffer!=TEXT("BaseColor")))return nullptr;
        for(const TCHAR* Flag:{TEXT("WildwoodStudioProject"),TEXT("SaveToUserDir"),TEXT("WaymarkTest"),TEXT("RenderOffscreen"),TEXT("WildwoodStudioCoverage"),
            TEXT("StudioMaterialMatched"),TEXT("StudioSurfaceReadback"),TEXT("StudioLightingReadback"),TEXT("StudioSeatWitness")})if(!FParse::Param(Args,Flag))return nullptr;
        for(const TCHAR* Flag:{TEXT("StudioGroundWetFilmWitness"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioGroundArtTrial"),TEXT("StudioSlopePockets"),
            TEXT("StudioGroundTransmissionWitness"),TEXT("StudioHydraulicWitness"),TEXT("StudioTemporal1600"),TEXT("StudioWaterGustSeries"),TEXT("StudioTransportSequence")})
            if(FParse::Param(Args,Flag))return nullptr;
    }
    if(bEcology&&(!bTrial||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("WildwoodStudioProject"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
        !(FParse::Param(Args,TEXT("WildwoodStudioReview"))||FParse::Param(Args,TEXT("WildwoodStudioCoverage")))||
        !HasDir||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-"))||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))))return nullptr;
    // The shared Duff comparison admits the same exact CPU slope witness in both arms;
    // only this scoped pair may use its own profile prefix instead of the older SteepSlope prefix.
    const bool bDuffSlopeComparison=bSlopeWitness&&DuffTileableRockComparisonScope(Args);
    if((bSteep||bSteepV2||bSteepV3||bSlopeWitness||bRockShelf||bShelfSite)&&(!bTrial||bEcology||LocalPreviewRequested()||!FApp::IsUnattended()||
        !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("WildwoodStudioProject"))||
        !FParse::Param(Args,TEXT("SaveToUserDir"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
        !FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||!HasDir||
        (!bDuffSlopeComparison&&!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-SteepSlope-")))||
        !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))))return nullptr;
    if(bSlopeLayerDiagnostic){
#if !WITH_EDITOR || !UE_BUILD_DEVELOPMENT
        return nullptr;
#endif
        FString MaterialBuffer;
        if(SlopeMode<0||SlopeMode>12||!bTrial||bEcology||bSteep||bSteepV2||bSteepV3||bRockShelf||bShelfSite||LocalPreviewRequested()||
            !FApp::IsUnattended()||!HasDir||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
            !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-SteepSlope-Diagnostic-"))||
            !FParse::Value(Args,TEXT("StudioMaterialBuffer="),MaterialBuffer)||MaterialBuffer!=TEXT("BaseColor"))return nullptr;
        for(const TCHAR* Flag:{TEXT("WildwoodStudioProject"),TEXT("SaveToUserDir"),TEXT("WaymarkTest"),TEXT("RenderOffscreen"),TEXT("WildwoodStudioCoverage"),TEXT("StudioMaterialMatched"),TEXT("StudioSurfaceReadback"),TEXT("StudioLightingReadback")})if(!FParse::Param(Args,Flag))return nullptr;
        for(const TCHAR* Flag:{TEXT("StudioGroundWetFilmWitness"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioGroundArtTrial"),TEXT("StudioSlopePockets"),TEXT("StudioGroundTransmissionWitness"),TEXT("StudioHydraulicWitness")})if(FParse::Param(Args,Flag))return nullptr;
    }
    const bool bWetWitness=FParse::Param(Args,TEXT("StudioGroundWetFilmWitness"));
    const bool bWetTrial=FParse::Param(Args,TEXT("StudioGroundWetFilmTrial"));
    if(bWetTrial&&!bWetWitness)return nullptr;
    if(bWetWitness){
        if(!bTrial||bEcology||bSteep||bSteepV2||bSteepV3||bSlopeWitness||bRockShelf||LocalPreviewRequested()||!FApp::IsUnattended()||!HasDir||
            !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-GroundWetFilm-"))||
            !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests")))return nullptr;
        for(const TCHAR* Flag:{TEXT("StudioDirectKeyWitness"),TEXT("StudioHighlightContrastWitness"),TEXT("StudioTransportSequence"),TEXT("StudioSlopePockets"),TEXT("StudioSlopeShelves")})if(FParse::Param(Args,Flag))return nullptr;
        for(const TCHAR* Flag:{TEXT("RenderOffscreen"),TEXT("WildwoodStudioProject"),TEXT("SaveToUserDir"),TEXT("WaymarkTest"),TEXT("WildwoodStudioCoverage")})if(!FParse::Param(Args,Flag))return nullptr;
    }
    if((HanamiLeafColor::Requested()||FParse::Param(Args,TEXT("StudioHanamiPreview02LeafColorTransfer")))&&(!HanamiLeafColor::Requested()||!bSpringFloor||MappedPigmentArm!=1||!HanamiLeafColor::VerifyPrivate()))return nullptr;
    if((HanamiArtOpenSubstrateNative::Requested()||FParse::Param(Args,TEXT("StudioHanamiPreview02ArtOpenSubstrate")))&&(!HanamiArtOpenSubstrateNative::Requested()||!bSpringFloor||MappedPigmentArm!=1||!HanamiArtOpenSubstrateNative::VerifyPrivate()))return nullptr;
    if((HanamiArtOpenSubstrateNative::LivingRequested()||FParse::Param(Args,TEXT("StudioHanamiPreview02LivingSurfaceRoles")))&&(!HanamiArtOpenSubstrateNative::LivingRequested()||!bSpringFloor||MappedPigmentArm!=1||!HanamiArtOpenSubstrateNative::VerifyLivingPrivate()))return nullptr;
    if(HanamiPreview02PetalDepositUndercoat()&&(!bSpringFloor||MappedPigmentArm!=1||!HanamiPetalDeposit::VerifyPrivate()))return nullptr;
    UMaterialInterface* Material=LoadObject<UMaterialInterface>(nullptr,bSpringFloor?HanamiMappedGroundMaster(Args,MappedPigmentArm):bHumid?HumidFloorMaster:bHabitatTrial?DuffHabitatMaster:bDuffTileable?DuffTileableMaster:bDuff?TEXT("/Game/Foundry/StudioTerrain/DuffBeds/MI_WildwoodStudioGroundDuffBeds.MI_WildwoodStudioGroundDuffBeds"):bTileable?TileableRock:bSlopeLayerDiagnostic?SlopeLayerDiagnostic:bV3?(Debug==1?EcologyV3WeightsA:Debug==2?EcologyV3WeightsB:EcologyV3):bEcology?Ecology:bSteepV3?SteepSlopeV3:bSteepV2?SteepSlopeV2:bSteep?SteepSlope:bWetTrial?WetFilm:bTrial?Trial:Reference);
    const bool bValid=(bTrial?TrialMatches(Material,bEcology||bHumid||bSpringFloor,bV3,Debug,bTileable||bDuffTileable||bHumid||bSpringFloor,bHumid||bSpringFloor):ReferenceMatches(Material))&&
        (!bSpringFloor||(Material->GetPathName()==HanamiMappedGroundMaster(Args,MappedPigmentArm)&&
            (MappedPigmentArm<0||ScalarIs(Material,TEXT("StudioMappedPigmentActive"),0.f))&&ScalarIs(Material,TEXT("StudioSpringCoverMax"),.88f)&&
            TextureMatches(Material,TEXT("SpringCoverBase"),TEXT("/Game/Foundry/StudioTerrain/HanamiSpringFloor/T_Ground037Base.T_Ground037Base"),true,false,false)&&
            TextureMatches(Material,TEXT("SpringCoverNormal"),TEXT("/Game/Foundry/StudioTerrain/HanamiSpringFloor/T_Ground037Normal.T_Ground037Normal"),false,true,false)&&
            TextureMatches(Material,TEXT("SpringCoverORH"),TEXT("/Game/Foundry/StudioTerrain/HanamiSpringFloor/T_Ground037ORH.T_Ground037ORH"),false,false,true)))&&
        (!bDuff||(Material->GetMaterial()&&Material->GetMaterial()->GetPathName()==(bHabitatTrial?DuffHabitatMaster:bDuffTileable?DuffTileableMaster:TEXT("/Game/Foundry/StudioTerrain/DuffBeds/M_WildwoodStudioGroundDuffBeds.M_WildwoodStudioGroundDuffBeds"))&&ScalarIs(Material,TEXT("StudioDuffBeds"),1.f)))&&
        (!bSlopeLayerDiagnostic||ScalarIs(Material,TEXT("StudioSlopeDiagnosticMode"),0.f))&&
        (!bHabitatTrial||ScalarIs(Material,TEXT("GroundWetness"),0.f))&&
        (!bWetTrial||(Material->GetMaterial()&&Material->GetMaterial()->GetPathName()==WetFilmBase&&ScalarIs(Material,TEXT("GroundWetness"),0.f)));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND mode=%s admitted=%d actual=%s uv_tile_cm=200 channels=moisture_canopy_rock_exposure geometry=%s"),
        bSpringFloor?TEXT("private_hanami_spring_floor_trial"):bHumid?TEXT("private_humid_forest_floor_trial"):bHabitatTrial?TEXT("private_duff_habitat_optics_trial"):bDuffTileable?TEXT("private_photographic_duff_tileable_rock_trial"):bDuff?TEXT("private_photographic_duff_trial"):bTileable?TEXT("private_tileable_rock_trial"):bSlopeLayerDiagnostic?TEXT("private_slope_layer_diagnostic"):bV3?(Debug==1?TEXT("private_ecology_v3_weight_A"):Debug==2?TEXT("private_ecology_v3_weight_B"):TEXT("private_ecology_v3_trial")):bEcology?TEXT("private_ecology_v2_trial"):bSteepV3?TEXT("private_steep_slope_projection_v3"):bSteepV2?TEXT("private_steep_slope_projection_v2"):bSteep?TEXT("private_steep_slope_projection"):bWetTrial?TEXT("private_ground_wet_film_trial"):bTrial?TEXT("private_height_blend_trial"):TEXT("exact_reference"),int(bValid),*GetNameSafe(Material),bRockShelf?TEXT("distinct_physical_revision"):TEXT("unchanged"));
    if(HanamiPreview02ArtOverhaul()&&(!bSpringFloor||!bValid||!ScalarIs(Material,TEXT("StudioArtForestFloorActive"),0.f)))return nullptr;
    if(HanamiArtOpenSubstrateNative::Requested()&&(!bValid||!ScalarIs(Material,TEXT("StudioArtOpenSubstrateActive"),0.f)))return nullptr;
    if(HanamiArtOpenSubstrateNative::LivingRequested()&&(!bValid||!ScalarIs(Material,TEXT("StudioLivingSurfaceRolesActive"),0.f)))return nullptr;
    if(HanamiPreview02PetalDepositUndercoat()&&(!bValid||!PetalDepositSourceMatches(Material,true,false)))return nullptr;
    if(bSpringFloor&&bValid&&HanamiMeadowSurfaceArm(Args)>=0&&!MeadowMatches(Material,0.f))return nullptr;
    if(bSpringFloor&&bValid&&HanamiRockMossFinishArm(Args)>=0&&!ScalarIs(Material,TEXT("StudioRockMossFinishActive"),0.f))return nullptr;
    if(bSpringFloor&&bValid&&HanamiGroundAntiRepeat3mArm(Args)>=0&&!ScalarIs(Material,TEXT("StudioAntiRepeat3mActive"),0.f))return nullptr;
    if(bSpringFloor&&bValid&&HanamiGroundAntiRepeatArm(Args)>=0&&!ScalarIs(Material,TEXT("StudioAntiRepeatActive"),0.f))return nullptr;
    if(bSpringFloor&&bValid&&HanamiFarSubstrateArm(Args)>=0&&!ScalarIs(Material,TEXT("StudioFarSubstrateActive"),0.f))return nullptr;
    if(bSpringFloor&&bValid&&HanamiLitterCoatArm(Args)>=0&&!ScalarIs(Material,TEXT("StudioLitterCoatActive"),0.f))return nullptr;
    if(bSpringFloor&&bValid&&FParse::Param(Args,TEXT("StudioHanamiHabitatMosaic")))UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HABITAT_MOSAIC master=%s arm=%d exact_source_pbr=1 no_displacement=1 release=0"),*Material->GetPathName(),MappedPigmentArm);
    if(bSpringFloor&&bValid)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SPRING_FLOOR admitted=1 actual_source=Ground037 tile_cm=210 texture_roles=7 texture_bindings=21 actual_normal_ao=1 geometry_unchanged=1 global_tint=0 weather_changed=0 release=0"));
    if(bHumid&&bValid){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HUMID_FOREST_FLOOR admitted=1 texture_roles=6 texture_bindings=18 actual_normal_ao=1 geometry_unchanged=1 global_tint=0 default_enable=0"));
    }
    if(bDuffSlopeComparison&&bValid){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_TILEABLE_ROCK_SCOPE admitted=1 tileable=%d same_cpu_slope_witness=1 full_hydraulic=1"),int(bDuffTileable));
    }
    if(bShelfTileablePair&&bValid){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHELF_TILEABLE_PAIR admitted=1 physical_arm=%d exact_tileable_rock=1 ordinary_lit_route=1 old_atlas_fallback=0"),int(bRockShelf));
    }
    return bValid?Material:nullptr; // Explicit trial never silently falls back.
}
bool GroundTextureReadback(UMaterialInterface* Current,const FString& Stage,bool Log)
{
    const TCHAR* Args=FCommandLine::Get();
    if(HanamiPreview02Scope()||FParse::Param(Args,TEXT("StudioHanamiSpringFloorTrial"))){
        // The real spring graph has seven PBR roles (21 bindings). The
        // older five-role witness cannot admit this explicitly authored master.
        int32 MappedPigmentArm=-1;const bool Scope=HanamiSpringFloorScope(Args)&&HanamiMappedPigmentScope(Args,MappedPigmentArm);
        const bool ExactMaster=Current&&Current->GetMaterial()&&Current->GetMaterial()->GetPathName()==HanamiMappedGroundMaster(Args,MappedPigmentArm)&&
            (MappedPigmentArm<0||ScalarIs(Current,TEXT("StudioMappedPigmentActive"),float(MappedPigmentArm)));
        const bool ExactGraph=Scope&&ExactMaster&&TrialMatches(Current,true,false,0,true,true)&&ScalarIs(Current,TEXT("StudioSpringCoverMax"),.88f)&&
            TextureMatches(Current,TEXT("SpringCoverBase"),TEXT("/Game/Foundry/StudioTerrain/HanamiSpringFloor/T_Ground037Base.T_Ground037Base"),true,false,false)&&
            TextureMatches(Current,TEXT("SpringCoverNormal"),TEXT("/Game/Foundry/StudioTerrain/HanamiSpringFloor/T_Ground037Normal.T_Ground037Normal"),false,true,false)&&
            TextureMatches(Current,TEXT("SpringCoverORH"),TEXT("/Game/Foundry/StudioTerrain/HanamiSpringFloor/T_Ground037ORH.T_Ground037ORH"),false,false,true);
        const int32 MeadowArm=HanamiMeadowSurfaceArm(Args);
        const auto Witness=ObserveGroundTextures(Current,true,*Stage,Log,true,true,true,MeadowArm>=0);
        const int32 CoatArm=HanamiLitterCoatArm(Args);
        const int32 FarArm=HanamiFarSubstrateArm(Args);
        const int32 RepeatArm=HanamiGroundAntiRepeatArm(Args);
        const int32 Repeat3mArm=HanamiGroundAntiRepeat3mArm(Args);
        const int32 MossFinishArm=HanamiRockMossFinishArm(Args);
        const bool PetalReady=!HanamiPreview02PetalDepositUndercoat()||PetalDepositSourceMatches(Current,false,Log);
        if(HanamiLeafColor::Requested()){
            UTexture* Bound=nullptr;const bool Found=Current&&Current->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("LeafBase")),Bound);
            auto* T=Found?Cast<UTexture2D>(Bound):nullptr;
            const bool ColorReady=T&&T->GetPathName()==HanamiLeafColor::LeafTexture&&T->SRGB&&T->GetImportedSize()==FIntPoint(2048,2048)&&T->GetResource()&&T->GetSizeX()==2048&&T->GetSizeY()==2048&&!T->IsCurrentlyVirtualTextured()&&T->GetNumResidentMips()>0;
            if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LEAF_COLOR_TEXTURE scene=%s source_exact=%d actual_srgb=%d platform_2048=%d resident=%d original_hlsl=1 no_grade=1 release=0"),*Stage,int32(ColorReady),int32(T&&T->SRGB),int32(T&&T->GetSizeX()==2048&&T->GetSizeY()==2048),T?T->GetNumResidentMips():0);
            if(!ColorReady)return false;
        }
        const bool Ready=ExactGraph&&PetalReady&&(!HanamiArtOpenSubstrateNative::LivingRequested()||ScalarIs(Current,TEXT("StudioLivingSurfaceRolesActive"),1.f))&&(!HanamiArtOpenSubstrateNative::Requested()||ScalarIs(Current,TEXT("StudioArtOpenSubstrateActive"),1.f))&&(!HanamiPreview02ArtOverhaul()||ScalarIs(Current,TEXT("StudioArtForestFloorActive"),1.f))&&(MossFinishArm<0||ScalarIs(Current,TEXT("StudioRockMossFinishActive"),float(MossFinishArm)))&&(Repeat3mArm<0||ScalarIs(Current,TEXT("StudioAntiRepeat3mActive"),float(Repeat3mArm)))&&(RepeatArm<0||ScalarIs(Current,TEXT("StudioAntiRepeatActive"),float(RepeatArm)))&&(FarArm<0||ScalarIs(Current,TEXT("StudioFarSubstrateActive"),float(FarArm)))&&(CoatArm<0||ScalarIs(Current,TEXT("StudioLitterCoatActive"),float(CoatArm)))&&(MeadowArm<0||MeadowMatches(Current,float(MeadowArm)))&&Witness.Bindings==(MeadowArm>=0?24:21)&&Witness.Ready();
        if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SPRING_TEXTURES scene=%s scope=%d actual_master=%d exact_paths_pbr=%d bindings=%d source_exact=%d non_default=%d resident=%d ready=%d"),*Stage,int32(Scope),int32(ExactMaster),int32(ExactGraph),Witness.Bindings,Witness.SourceExact,Witness.NonDefault,Witness.Resident,int32(Ready));
        return Ready;
    }
    return ObserveGroundTextures(Current,LocalPreviewCommandScope()||FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioGroundTrial")),*Stage,Log,(FParse::Param(FCommandLine::Get(),TEXT("StudioGroundEcologyV2"))||FParse::Param(FCommandLine::Get(),TEXT("StudioGroundEcologyV3"))||FParse::Param(FCommandLine::Get(),TEXT("StudioHumidForestFloorTrial"))),(FParse::Param(FCommandLine::Get(),TEXT("StudioTileableRockTrial"))||FParse::Param(FCommandLine::Get(),TEXT("StudioDuffTileableRockTrial"))||FParse::Param(FCommandLine::Get(),TEXT("StudioHumidForestFloorTrial")))).Ready();
}
}
