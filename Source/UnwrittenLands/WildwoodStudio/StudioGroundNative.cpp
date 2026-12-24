#include "StudioGroundNative.h"
#include "CoreMinimal.h"
#include "Engine/Texture.h"
#include "StudioGroundTextureWitness.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace WildwoodStudio
{
namespace
{
constexpr TCHAR Reference[]=TEXT("/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Materials/MI_wjvpaff.MI_wjvpaff");
constexpr TCHAR Trial[]=TEXT("/Game/Foundry/StudioTerrain/MI_WildwoodStudioGround.MI_WildwoodStudioGround");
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

bool TrialMatches(UMaterialInterface* Material)
{
    if (!Material || Material->GetBlendMode()!=BLEND_Opaque ||
        !ScalarIs(Material,TEXT("StudioBlendStrength"),1.f) ||
        !ScalarIs(Material,TEXT("StudioHeightBlend"),.82f) ||
        !ScalarIs(Material,TEXT("StudioWetResponse"),1.f)) return false;
    if (!TextureMatches(Material,TEXT("SoilBase"),SoilBase,true,false,false) ||
        !TextureMatches(Material,TEXT("SoilNormal"),SoilNormal,false,true,false) ||
        !TextureMatches(Material,TEXT("SoilORH"),SoilORH,false,false,true) ||
        !TextureMatches(Material,TEXT("RockBase"),RockBase,true,false,false) ||
        !TextureMatches(Material,TEXT("RockNormal"),RockNormal,false,true,false) ||
        !TextureMatches(Material,TEXT("RockORH"),RockORH,false,false,true)) return false;
    for (const TCHAR* Layer:{TEXT("Moss"),TEXT("Leaf"),TEXT("Needle")})
    {
        for (const TCHAR* Map:{TEXT("Base"),TEXT("Normal"),TEXT("ORH")})
        {
            const FString Parameter=FString(Layer)+Map;
            const FString Path=FString::Printf(TEXT("/Game/Foundry/OrganicStudy/T_Lh%s.T_Lh%s"),*Parameter,*Parameter);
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
    const bool bTrial=FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioGroundTrial"));
    UMaterialInterface* Material=LoadObject<UMaterialInterface>(nullptr,bTrial?Trial:Reference);
    const bool bValid=bTrial?TrialMatches(Material):ReferenceMatches(Material);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND mode=%s admitted=%d actual=%s uv_tile_cm=200 channels=moisture_canopy_rock_exposure geometry=unchanged"),
        bTrial?TEXT("private_height_blend_trial"):TEXT("exact_reference"),int(bValid),*GetNameSafe(Material));
    return bValid?Material:nullptr; // Explicit trial never silently falls back.
}
bool GroundTextureReadback(UMaterialInterface* Current,const FString& Stage,bool Log)
{
    return ObserveGroundTextures(Current,FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioGroundTrial")),*Stage,Log).Ready();
}
}
