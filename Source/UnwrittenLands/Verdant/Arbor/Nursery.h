#pragma once
#include <cstdint>

// SM_Nursery_<Name>, static mesh only. Use M_HerbWind through the existing
// owner with the indicated StemClass. No collision, tick or new weather.
// SI tangent coordinates, uniform scale about (0,0,0) on the fitted ground.
// Multiply all lengths by scale. No extra sink. Check grade as rise/run,
// ReliefM as maximum absolute departure from the plane throughout RootM.
// RadiusM includes full motion. RootM includes the moving ground crossing.
// Inspect overhead obstacles separately. Bark and dead matter use Litter.h.
namespace Verdant::Arbor::Nursery
{
struct Profile
{
    std::uint32_t Code;
    const char *Name, *Species, *Stage;
    int StemClass;
    double RadiusM, RootM, MaxGrade, ReliefM, DepthM, HeightM;
    double MinScale=.84, MaxScale=1.12;
};

inline constexpr Profile Forms[] = {
    {411,"MossHummock","woodland_moss","sporophyte",0,.14,.14,.44,.005,.018,.098},
    {412,"MapleSeedling","acer_saccharum","seedling",1,.18,.04,.48,.012,.048,.36},
    {413,"BirchSeedling","betula_papyrifera","seedling",1,.19,.04,.48,.012,.048,.485},
    {414,"SpruceSeedling","picea_rubens","seedling",1,.18,.04,.48,.012,.048,.39}
};

constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& F:Forms) if (F.Code==Code) return &F;
    return nullptr;
}
}
