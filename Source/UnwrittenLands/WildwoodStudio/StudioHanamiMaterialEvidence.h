#pragma once
#include "CoreMinimal.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstance.h"

namespace WildwoodStudio::HanamiMaterialEvidence
{
// Actual direct parent and effective native properties. This is not an
// original graph claim: the existing private fresh migration receipt and
// package seals verify the runtime derivative separately from native motion.
inline constexpr TCHAR RuntimeParent[]=TEXT("/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MasterMaterials/MA_Foliage_Trees.MA_Foliage_Trees");
struct FSurface
{
    FString ParentPath;
    int32 Blend=-1,TwoSided=-1;
    uint32 ShadingMask=0;
    double OpacityMaskClip=0.;
};
inline bool ReadRuntimeSurface(UMaterialInterface* Material,FSurface& Out)
{
    Out={};
    const auto* Instance=Cast<UMaterialInstance>(Material);
    const auto* Parent=Instance?Cast<UMaterial>(Instance->Parent.Get()):nullptr;
    if(!Parent||Parent->GetPathName()!=RuntimeParent||Material->GetMaterial()!=Parent)return false;
    const auto Shading=Material->GetShadingModels();const double Clip=Material->GetOpacityMaskClipValue();
    if(!Shading.IsValid()||!FMath::IsFinite(Clip)||Clip<0.||Clip>1.)return false;
    Out.ParentPath=Parent->GetPathName();
    Out.Blend=int32(Material->GetBlendMode());Out.TwoSided=int32(Material->IsTwoSided());
    Out.ShadingMask=uint32(Shading.GetShadingModelField());Out.OpacityMaskClip=Clip;
    return true;
}
}
