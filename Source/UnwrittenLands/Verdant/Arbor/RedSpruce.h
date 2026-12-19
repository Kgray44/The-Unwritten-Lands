#pragma once

#include "../Contracts.h"

// Arbor A1, units relative to the existing source transform. Bounds include
// every authored tier and the local displacement envelope, rounded outwards.
namespace Verdant::Arbor
{
struct FForm
{
    const TCHAR* Name;
    const TCHAR* Stage;
    FBox BoundsCm;
    double CrownRadiusCm; // rest shape, not a gameplay exclusion or spacing rule
    double Compliance;
    double ExposureMin, ExposureMax; // artistic normalized wind exposure range

    FAsset Asset(bool NewRoots=false) const
    {
        FAsset A;
        A.Species=TEXT("picea_rubens");
        A.Variant=FName(Name);
        A.Stage=FName(Stage);
        A.Revision=NewRoots ? 3 : 2;
        A.WindProfile=TEXT("CoastSpruceV1");
        A.LicenseRecord=TEXT("Arbor-A1-Original");
        const auto Path=[this](const TCHAR* Stem)
        {
            const FString Item=FString::Printf(TEXT("%s_%s"),Stem,Name);
            return FSoftObjectPath(FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Arbor/%s.%s"),*Item,*Item));
        };
        A.Mesh=Path(NewRoots ? TEXT("SM_RedSpruceD") : TEXT("SM_RedSpruceC"));
        A.Material=Path(TEXT("MI_RedSpruceC"));
        A.Fallback=FSoftObjectPath(TEXT("/Game/UnwrittenLands/Environment/SM_FirNanite.SM_FirNanite"));
        A.BoundsCm=BoundsCm;
        A.AnchorCm=FVector::ZeroVector;
        A.Intent=EIntent::ExistingProxy;
        return A;
    }
};

inline const FForm Forms[]={
    {TEXT("Spire"),TEXT("young-adult"),FBox(FVector(-235,-217,-85),FVector(276,207,1124)),242.,.93,.10,.65},
    {TEXT("Gale"),TEXT("mature"),FBox(FVector(-172,-282,-85),FVector(368,298,994)),337.,.76,.60,1.},
    {TEXT("Break"),TEXT("mature-damaged"),FBox(FVector(-222,-304,-84),FVector(284,290,864)),278.,.82,.30,1.}
};

// Habitat hints only. None of these claim that a field has been sampled.
// ExistingProxy requires the original registered SM_FirNanite collision.
inline constexpr double MinWater=.38, MaxWater=.86, MinDrainage=.35, MaxSalt=.21;
inline constexpr double MinSun=.16, MaxSun=.94, MaxGrade=.58;
inline constexpr double ScreenSizes[]={1.,.66,.225,.072};
inline const FVector CapsuleCenterCm(4.,-2.,199.);
inline constexpr double CapsuleRadiusCm=16., CapsuleCylinderCm=435.;
}
