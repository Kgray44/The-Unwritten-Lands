#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/SoftObjectPath.h"

namespace Verdant::Aesthetica
{
// Call inside the existing Windward SurfaceTest. Core still controls both
// switches, the paired soil fallback and the original BoulderOverride.
inline const TCHAR* BoulderPath(bool bShoulder)
{
    if (bShoulder && FPackageName::DoesPackageExist(
            TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F3/MI_Shoulder")))
        return TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F3/MI_Shoulder.MI_Shoulder");
    return TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F1/MI_Gneiss.MI_Gneiss");
}

// One per Windward stand. The current async load holds the optional parent
// through ReviewValley. The Terra mesh retains the MID after registration.
// Adjacent shelves can share it while all other Landscape stones stay stock.
class FRidgeSurface
{
    FSoftObjectPath Path;
    TWeakObjectPtr<UMaterialInstanceDynamic> Surface;
    bool bMatchGround=false;

public:
    // Select the paired outcrop only after the actual F4 ground is bound.
    // For this trial skip new relief if ForOutcrop returns the stock Rock.
    void Append(TArray<FSoftObjectPath>& Assets, bool bEnabled, bool bBedrock=false, bool bDistance=false)
    {
        Reset();
        if (!bEnabled || (bDistance && !bBedrock)) return;
        const FSoftObjectPath Candidate(bDistance ?
            TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F4B/MI_Outcrop.MI_Outcrop") : bBedrock ?
            TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F4/MI_Outcrop.MI_Outcrop") :
            TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F3/MI_Ledge.MI_Ledge"));
        if (!FPackageName::DoesPackageExist(Candidate.GetLongPackageName())) return;
        bMatchGround=bBedrock;
        Path=Candidate;
        Assets.AddUnique(Path);
    }

    UMaterialInstanceDynamic* ForOutcrop(UMaterialInstanceDynamic* Rock, UObject* Owner, bool bClear)
    {
        if (!bClear || Path.IsNull() || !IsValid(Owner) || !IsValid(Rock) || !IsValid(Rock->Parent.Get()) ||
            Rock->Parent->GetPathName()!=TEXT("/Game/UnwrittenLands/Landscape/M_LittoralBeds.M_LittoralBeds"))
            return Rock;
        if (Surface.IsValid()) return Surface.Get();
        auto* Parent=Cast<UMaterialInterface>(Path.ResolveObject());
        if (!IsValid(Parent) || Parent->GetPathName()!=Path.ToString()) return Rock;
        auto* Mat=UMaterialInstanceDynamic::Create(Parent,Owner);
        if (!IsValid(Mat) ||
            !IsValid(Mat->K2_GetTextureParameterValue(bMatchGround ? TEXT("VcBaseMap") : TEXT("VaBaseMap"))) ||
            !IsValid(Mat->K2_GetTextureParameterValue(bMatchGround ? TEXT("VcNormalMap") : TEXT("VaNormalMap"))) ||
            !IsValid(Mat->K2_GetTextureParameterValue(bMatchGround ? TEXT("VcORHMap") : TEXT("VaORHMap")))) return Rock;
        Surface=Mat;
        Weather(Rock->K2_GetScalarParameterValue(TEXT("Wetness")));
        return Mat;
    }

    void Weather(float Wetness)
    {
        if (auto* Mat=Surface.Get()) Mat->SetScalarParameterValue(TEXT("Wetness"),Wetness);
    }

    void Reset()
    {
        Surface.Reset();
        Path.Reset();
        bMatchGround=false;
    }
};
}
