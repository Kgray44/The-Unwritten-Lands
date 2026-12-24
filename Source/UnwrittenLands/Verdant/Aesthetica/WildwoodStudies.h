#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/StrongObjectPtr.h"

namespace Verdant::Aesthetica::Study
{
inline bool Swale(const FString& Parent)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Parent==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Massif/MI_Massif.MI_Massif")) return true;
#endif
    return Parent==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Swale/MI_Swale.MI_Swale")
        || Parent==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Mulch/MI_Mulch.MI_Mulch");
}

// The two 512² fields use different physical slope ranges.
inline const TCHAR* FieldPath(const FString& Parent)
{
    return Swale(Parent) ?
        TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Swale/T_Swale_Field.T_Swale_Field") :
        TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Drift/T_Drift_Field.T_Drift_Field");
}

inline bool Extra(const FString& Parent)
{
    return Swale(Parent) || Parent==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Understory/MI_Understory.MI_Understory")
        || Parent==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Berm/MI_Berm.MI_Berm");
}

// The private Lantern floor is a reviewed derivative of canonical Mulch.
// It must receive the same frozen-canopy material data, but only on the
// comparison destination. An arbitrary parent or ordinary Wildwood may not
// opt into this asset path.
inline bool LanternMulch(const FString& Parent)
{
    return Parent==TEXT("/Game/Foundry/RuntimeTerrain/MI_LanternWildwoodGround.MI_LanternWildwoodGround");
}
inline bool LitterParent(const FString& Parent,bool LanternComparison)
{
    if (LanternComparison) return LanternMulch(Parent);
    return Parent==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Litter/MI_Litter.MI_Litter")
        || Parent==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Drift/MI_Drift.MI_Drift")
        || Extra(Parent);
}
inline const TCHAR* LitterFieldPath(const FString& Parent,bool LanternComparison)
{
    return LanternComparison && LanternMulch(Parent) ?
        FieldPath(TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Mulch/MI_Mulch.MI_Mulch")) : FieldPath(Parent);
}

// Only called after Core's existing Drift material, field and parent checks.
// A failed or ambiguous review selection always leaves this control intact.
inline UMaterialInterface* FromDrift(UMaterialInterface* Drift,bool bWood,bool bBeach,bool bSwale,bool bMulch=false)
{
    check(IsInGameThread());
    if (int32(bWood)+int32(bBeach)+int32(bSwale)+int32(bMulch)!=1 || !IsValid(Drift) ||
        Drift->GetPathName()!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Drift/MI_Drift.MI_Drift"))
        return Drift;
#if !(WITH_EDITOR && UE_BUILD_DEVELOPMENT)
    if (!bSwale && !bMulch) return Drift;
#endif
    const TCHAR* Kind=bMulch ? TEXT("Mulch") : bSwale ? TEXT("Swale") : bWood ? TEXT("Understory") : TEXT("Berm");
    const FString Package=FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/%s/MI_%s"),Kind,Kind);
    if (!FPackageName::DoesPackageExist(Package)) return Drift;
    const FString Object=Package+TEXT(".MI_")+Kind;
    auto* Trial=LoadObject<UMaterialInterface>(nullptr,*Object);
    if (!IsValid(Trial) || Trial->GetPathName()!=Object) return Drift;
    for (const TCHAR* Name : {TEXT("LitterMix"),TEXT("CanopyValid"),TEXT("DriftMix"),TEXT("BankBlend"),
         TEXT("GroundWetness"),TEXT("ValleyMix"),TEXT("DriftRelief"),
         TEXT("CliffTileCm"),TEXT("JointMix"),TEXT("JointRelief"),TEXT("CatchmentMix")})
    {
        const FHashedMaterialParameterInfo Key(Name);
        float A=0.f,B=0.f;
        if (!Drift->GetScalarParameterValue(Key,A) || !Trial->GetScalarParameterValue(Key,B) || A!=B)
            return Drift;
    }
    for (const TCHAR* Name : {TEXT("VlCanopy"),TEXT("VlPigment"),TEXT("VlField"),
         TEXT("VgField"),TEXT("VfField"),TEXT("VcBaseMap"),TEXT("VcNormalMap"),TEXT("VcORHMap")})
    {
        const FHashedMaterialParameterInfo Key(Name);
        UTexture *A=nullptr,*B=nullptr;
        if (!Drift->GetTextureParameterValue(Key,A) || !Trial->GetTextureParameterValue(Key,B) ||
            !IsValid(A) || A!=B) return Drift;
    }
    UTexture* Relief=nullptr;
    if (!Trial->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VrField")),Relief) ||
        !IsValid(Relief) || Relief->GetPathName()!=FieldPath(Object)) return Drift;
    if (bSwale) return Trial;
    float Gain=0.f;
    if (!Trial->GetScalarParameterValue(FHashedMaterialParameterInfo(
        bBeach ? TEXT("BermMix") : TEXT("HumusCover")),Gain) || Gain!=1.f) return Drift;
    if (bMulch && (!Trial->GetScalarParameterValue(
        FHashedMaterialParameterInfo(TEXT("LitterRetention")),Gain) || Gain!=1.f)) return Drift;
    if (bBeach)
    {
        UTexture* Map=nullptr;
        float Depth=0.f;
        if (!Trial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("BermRelief")),Depth) ||
            Depth!=1.f || !Trial->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VoField")),Map) ||
            !IsValid(Map) || Map->GetPathName()!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Berm/T_Berm_Field.T_Berm_Field"))
            return Drift;
    }
    return Trial;
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// Called only for the existing standalone review path after Mulch has
// been admitted. Any missing, edited or incompatible input keeps Mulch.
inline UMaterialInterface* Massif(UMaterialInterface* Control)
{
    check(IsInGameThread());
    if (!IsValid(Control) || Control->GetPathName()!=
        TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Mulch/MI_Mulch.MI_Mulch")) return Control;
    const TCHAR* Package=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Massif/MI_Massif");
    if (!FPackageName::DoesPackageExist(Package)) return Control;
    const FString Object=FString(Package)+TEXT(".MI_Massif");
    auto* Trial=LoadObject<UMaterialInstance>(nullptr,*Object);
    if (!IsValid(Trial) || Trial->GetPathName()!=Object || !IsValid(Trial->Parent.Get()) ||
        Trial->Parent->GetPathName()!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Massif/M_Massif.M_Massif"))
        return Control;
    for (const TCHAR* Name : {TEXT("LitterMix"),TEXT("CanopyValid"),TEXT("LitterRetention"),TEXT("HumusCover"),
         TEXT("GroundWetness"),TEXT("WetDarkening"),TEXT("WetGloss"),TEXT("DetailStrength"),TEXT("GrainRelief"),
         TEXT("DriftMix"),TEXT("DriftRelief"),TEXT("ValleyMix"),TEXT("BankBlend"),TEXT("CatchmentMix"),
         TEXT("CliffMix"),TEXT("CliffTileCm"),TEXT("CliffRelief"),TEXT("JointMix"),TEXT("JointRelief"),
         TEXT("SectionM"),TEXT("SectionRelief"),TEXT("SurfaceMix"),TEXT("PebbleMix")})
    {
        const FHashedMaterialParameterInfo Key(Name);
        float A=0.f,B=0.f;
        if (!Control->GetScalarParameterValue(Key,A) || !Trial->GetScalarParameterValue(Key,B) || A!=B)
            return Control;
    }
    for (const TCHAR* Name : {TEXT("VlCanopy"),TEXT("VlPigment"),TEXT("VlField"),TEXT("VrField"),
         TEXT("VgField"),TEXT("VfField"),TEXT("VcBaseMap"),TEXT("VcNormalMap"),TEXT("VcORHMap"),
         TEXT("VaBaseMap"),TEXT("VaNormalMap"),TEXT("VaORHMap"),TEXT("VbBaseMap"),TEXT("VbNormalMap"),TEXT("VbORHMap")})
    {
        const FHashedMaterialParameterInfo Key(Name);
        UTexture *A=nullptr,*B=nullptr;
        if (!Control->GetTextureParameterValue(Key,A) || !Trial->GetTextureParameterValue(Key,B) ||
            !IsValid(A) || A!=B) return Control;
    }
    for (const TCHAR* Name : {TEXT("MassifMix"),TEXT("MassifRelief")})
    {
        float Gain=0.f;
        if (!Trial->GetScalarParameterValue(FHashedMaterialParameterInfo(Name),Gain) || Gain!=1.f) return Control;
    }
    UTexture* Section=nullptr;
    if (!Trial->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VxField")),Section) ||
        !IsValid(Section) || Section->GetPathName()!=
        TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Massif/T_Massif_Field.T_Massif_Field")) return Control;
    return Trial;
}

// Separate review on a freshly created Massif MID. The validated parent,
// canopy, original fine controls and later GroundWetness writes stay intact.
inline bool BedStudy(UMaterialInstanceDynamic* Mid,bool bRefit)
{
    check(IsInGameThread());
    if (!IsValid(Mid) || !IsValid(Mid->Parent.Get()) ||
        Mid->Parent->GetPathName()!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Massif/MI_Massif.MI_Massif"))
        return false;
    const FName Mix(TEXT("MassifMix")),Relief(TEXT("MassifRelief")),Field(TEXT("VxField"));
    UTexture* Original=Mid->K2_GetTextureParameterValue(Field);
    if (!IsValid(Original) || Original->GetPathName()!=
        TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Massif/T_Massif_Field.T_Massif_Field") ||
        Mid->K2_GetScalarParameterValue(Mix)!=1.f || Mid->K2_GetScalarParameterValue(Relief)!=1.f)
        return false;
    if (!bRefit)
    {
        Mid->SetScalarParameterValue(Mix,.28f);
        Mid->SetScalarParameterValue(Relief,.75f);
        if (Mid->K2_GetScalarParameterValue(Mix)==.28f && Mid->K2_GetScalarParameterValue(Relief)==.75f)
            return true;
        Mid->SetScalarParameterValue(Mix,1.f);
        Mid->SetScalarParameterValue(Relief,1.f);
        return false;
    }
    const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Lamina/T_Lamina_Field");
    if (!FPackageName::DoesPackageExist(Package)) return false;
    const FString Path=Package+TEXT(".T_Lamina_Field");
    auto* Map=LoadObject<UTexture2D>(nullptr,*Path);
    if (!IsValid(Map) || Map->GetPathName()!=Path || !Map->Source.IsValid() || Map->Source.GetSizeX()!=1024 ||
        Map->Source.GetSizeY()!=1024 || Map->SRGB || Map->CompressionSettings!=TC_BC7 ||
        Map->GetTextureAddressX()!=TA_Wrap || Map->GetTextureAddressY()!=TA_Wrap ||
        Map->NeverStream || Map->VirtualTextureStreaming || Map->CompressionNoAlpha) return false;
    Mid->SetTextureParameterValue(Field,Map);
    if (Mid->K2_GetTextureParameterValue(Field)==Map) return true;
    Mid->SetTextureParameterValue(Field,Original);
    return false;
}

// Bind only the existing cliff inputs on a newly created Wildwood soil MID.
// Never change WetStone, the parent material, collision, masks or weather.
inline bool Granofels(UMaterialInstanceDynamic* Mid)
{
    check(IsInGameThread());
    if (!IsValid(Mid) || !IsValid(Mid->Parent.Get()) ||
        Mid->K2_GetScalarParameterValue(TEXT("CliffTileCm"))!=128.f) return false;
    const FString Parent=Mid->Parent->GetPathName();
    if (!Extra(Parent) &&
        Parent!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Litter/MI_Litter.MI_Litter") &&
        Parent!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Drift/MI_Drift.MI_Drift"))
        return false;
    const TCHAR* Suffixes[]={TEXT("Base"),TEXT("Normal"),TEXT("ORH")};
    const FName Keys[]={TEXT("VcBaseMap"),TEXT("VcNormalMap"),TEXT("VcORHMap")};
    TStrongObjectPtr<UTexture2D> NewMaps[3];
    UTexture* Original[3]={};
    for (int32 I=0;I<3;++I)
    {
        Original[I]=Mid->K2_GetTextureParameterValue(Keys[I]);
        const FString Old=FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F1/T_Gneiss_%s.T_Gneiss_%s"),
                                           Suffixes[I],Suffixes[I]);
        if (!IsValid(Original[I]) || Original[I]->GetPathName()!=Old) return false;
        const FString Name=FString(TEXT("T_Granofels_"))+Suffixes[I];
        const FString Package=FString(TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Granofels/"))+Name;
        if (!FPackageName::DoesPackageExist(Package)) return false;
        const FString Path=Package+TEXT(".")+Name;
        auto* Map=LoadObject<UTexture2D>(nullptr,*Path);
        if (!IsValid(Map) || Map->GetPathName()!=Path || !Map->Source.IsValid() || Map->Source.GetSizeX()!=1024 ||
            Map->Source.GetSizeY()!=1024 || Map->SRGB!=Original[I]->SRGB ||
            Map->CompressionSettings!=Original[I]->CompressionSettings) return false;
        NewMaps[I].Reset(Map);
    }
    for (int32 I=0;I<3;++I) Mid->SetTextureParameterValue(Keys[I],NewMaps[I].Get());
    for (int32 I=0;I<3;++I)
    {
        if (Mid->K2_GetTextureParameterValue(Keys[I])==NewMaps[I].Get()) continue;
        for (int32 J=0;J<3;++J) Mid->SetTextureParameterValue(Keys[J],Original[J]);
        return false;
    }
    return true;
}
#endif
}
