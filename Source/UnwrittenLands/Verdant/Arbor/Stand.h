#pragma once

#include <cstdint>

// Portable asset limits for Biosphere. No distribution, camera, loading or world RNG.
// Units are metres from the ground pivot before uniform scale, for upright yaw only.
// Multiply every length (including ReliefM) by scale. Measure absolute relief
// from the centre throughout RootM on the final carved terrain. MaxGrade = rise/run.
// CrownM includes every tier and horizontal sway. ClearanceM is a conservative
// lower bound on live foliage after downward movement, not a walkability test.
// TrunkHeightM includes capsule ends. ExistingProxy centre is (.04,-.02,1.99).
// The decorative measurements are visual only. RequiresAuthority envelopes
// are screening hints, never permission to synthesize a collider. Windfall
// lies along +X, Coppice needs multiple stems. Neither has a stock proxy.
namespace Verdant::Arbor::Stand
{
enum class Age { Sapling, Young, Mature, Ancient, Fallen };
enum class Collision { Decorative, ExistingProxy, RequiresAuthority };
struct Range { double Min, Max; };
struct Profile
{
    std::uint32_t Code;
    const char *Species, *Variant, *Stage;
    Age Class;
    Collision Intent;
    double MinScale, MaxScale, CrownM, RootM, TrunkRadiusM, TrunkHeightM;
    double ClearanceM, ReliefM, MaxGrade;
    Range Warmth, Moisture, Drainage, Exposure, Sun;
    double MaxSalt;
};

// These normalized ecological ranges are artistic preferences. A missing field
// is unknown. Never substitute transient rain for long-term site moisture.
// Stable keys are the explicit codes, independent of row order and mesh LOD.
inline constexpr Profile Forms[] = {
    {101,"picea_rubens","Spire","young-adult",Age::Young,Collision::ExistingProxy,
     .90,1.06,2.91,1.15,.16,4.67,1.47,.26,.58,
     {.12,.62},{.38,.86},{.35,1.},{.10,.65},{.16,.94},.21},
    {102,"picea_rubens","Gale","mature",Age::Mature,Collision::ExistingProxy,
     .90,1.06,3.86,1.15,.16,4.67,1.75,.26,.58,
     {.09,.62},{.38,.86},{.35,1.},{.60,1.},{.28,1.},.21},
    {103,"picea_rubens","Break","mature-damaged",Age::Mature,Collision::ExistingProxy,
     .90,1.06,3.27,1.15,.16,4.67,2.73,.26,.58,
     {.12,.65},{.38,.86},{.35,1.},{.30,1.},{.16,.94},.21},
    {201,"acer_saccharum","Whip","sapling",Age::Sapling,Collision::Decorative,
     .90,1.06,1.37,.12,.019,2.04,.62,.018,.43,
     {.29,.78},{.39,.77},{.42,1.},{.02,.56},{.09,.69},.12},
    {202,"acer_saccharum","Vault","mature",Age::Mature,Collision::ExistingProxy,
     .90,1.06,3.75,1.,.16,4.67,2.52,.20,.46,
     {.31,.78},{.39,.77},{.42,1.},{.02,.61},{.31,.92},.12},
    {203,"acer_saccharum","Reach","mature",Age::Mature,Collision::ExistingProxy,
     .90,1.06,4.40,1.,.16,4.67,2.54,.20,.46,
     {.31,.78},{.39,.77},{.42,1.},{.19,.72},{.31,.92},.12},
    {204,"acer_saccharum","Elder","ancient",Age::Ancient,Collision::RequiresAuthority,
     .90,1.06,8.36,2.25,.43,4.67,1.74,.42,.34,
     {.33,.75},{.44,.75},{.47,1.},{.04,.52},{.28,.94},.12},
    {205,"acer_saccharum","Windfall","fallen",Age::Fallen,Collision::RequiresAuthority,
     .90,1.06,3.27,3.27,.27,5.87,0.,.08,.16,
     {.29,.78},{.39,.77},{.42,1.},{0.,1.},{0.,1.},.12},
    {301,"betula_papyrifera","Switch","sapling",Age::Sapling,Collision::Decorative,
     .90,1.06,1.85,.26,.028,2.72,.18,.05,.54,
     {.14,.69},{.29,.80},{.30,1.},{.13,.88},{.44,1.},.14},
    {302,"betula_papyrifera","Lantern","mature",Age::Mature,Collision::ExistingProxy,
     .90,1.06,4.25,1.,.16,4.67,2.35,.21,.50,
     {.16,.71},{.32,.81},{.32,1.},{.12,.80},{.51,1.},.14},
    {303,"betula_papyrifera","Coppice","young-adult",Age::Young,Collision::RequiresAuthority,
     .90,1.06,5.30,1.10,.13,4.67,.84,.21,.48,
     {.14,.69},{.36,.81},{.34,1.},{.13,.86},{.49,1.},.14}
};

constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& Form : Forms)
        if (Form.Code == Code) return &Form;
    return nullptr;
}
}
