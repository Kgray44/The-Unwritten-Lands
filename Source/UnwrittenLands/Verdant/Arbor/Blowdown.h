#pragma once
#include <cstdint>
#include <span>

namespace Verdant::Arbor::Blowdown
{
// A33. Local metres at the fitted plane. +X down the bole or into the
// shelter, +Z normal. Bounds and pads scale uniformly. No added sink.
// Bands cover every tier and are exclusion volumes, NOT blocking shapes.
struct Band { double X0,X1,Y0,Y1,Z0,Z1; };
struct Pad { double X,Y,Radius; };
struct Lip { double X,Y; };
struct Profile
{
    std::uint32_t Code;
    const char *Mesh,*Material;
    Band Bounds;
    std::span<const Band> Bands;
    std::span<const Pad> Feet; // absolute local coordinates, independent of Lip
    std::uint32_t Triangles[4];
    double Screens[4];
    bool Keel,Chamber;
    Lip Mouth;
};

inline constexpr Band Overturn[]={
    {-.50,0.,-1.07,1.52,-.08,1.30},{0.,.35,-.66,1.54,-.08,.94},
    {.35,.70,-.26,1.52,-.08,.83},{.70,1.,-.26,1.35,-.08,.73},
    {1.,1.70,-.31,.30,-.03,.61},{1.70,3.65,-.38,.29,-.03,.65},
    {3.65,4.55,-.26,.45,-.03,.53},{4.55,6.10,-.27,.22,-.03,.50}
};
inline constexpr Band Hollow[]={
    {-.08,.70,-.27,.27,-.03,.54},{.70,1.70,-.31,.47,-.03,.71},
    {1.70,2.75,-.28,.35,-.03,.64},{2.75,3.65,-.32,.27,-.03,.65},
    {3.65,4.55,-.26,.22,-.03,.71},{4.55,6.10,-.30,.22,-.03,.54}
};
inline constexpr Band Arch[]={
    {-.10,.40,-.54,.55,-.08,.77},{.40,.90,-.53,.54,-.08,.83},
    {.90,1.18,-.39,.38,-.09,.76},{1.18,1.72,-.21,.20,-.08,1.17}
};
inline constexpr Pad PlateFeet[]={
    {-.20,.60,.10},{-.20,1.38,.10},{.53,.60,.10},{.53,1.38,.10},
    {.87,.99,.19},{.08,-.56,.18},{.10,0.,.22}
};
inline constexpr Pad Feet[]={
    {.06,-.39,.10},{.06,.39,.10},{.79,-.39,.10},{.79,.39,.10},
    {1.13,0.,.19},{1.50,0.,.22}
};
inline constexpr Profile Forms[]={
    {451,"SM_Blowdown_Overturn","MI_RedSpruceC_Gale",
     {-.65,6.12,-1.10,1.64,-.12,1.65},Overturn,PlateFeet,
     {16632,7475,3366,2139},{1.,.47,.18,.064},true,true,{-.26,.99}},
    {452,"SM_Blowdown_Hollow","MI_SugarMaple_Vault",
     {-.12,6.12,-.65,.65,-.06,.96},Hollow,{},
     {9660,3651,1232,756},{1.,.47,.18,.064},true,false,{}},
    {453,"SM_Blowdown_Den","MI_RedSpruceC_Break",
     {-.18,1.72,-.70,.70,-.12,1.25},Arch,Feet,
     {3212,2024,1350,909},{1.,.31,.128,.045},false,true,{}},
    {454,"SM_Blowdown_Undercut","MI_RedSpruceC_Break",
     {-.10,1.18,-.54,.55,-.09,.83},std::span{Arch}.first<3>(),std::span{Feet}.first<5>(),
     {2888,1832,1224,820},{1.,.31,.128,.045},false,true,{}}
};
constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& P:Forms)
        if (P.Code==Code) return &P;
    return nullptr;
}
// Unit scale only with an occupied chamber. Keep the approach and
// interior free in the physical proxies, including on the underside.
// The maple bore opens at the butt on y=0 and is not a rabbit mouth.
inline constexpr Band LaneAtLip={-.70,.87,-.24,.24,-.25,.50};
inline constexpr double BoreZ=.23,BoreRadius=.13,BoreDepth=.58;
inline constexpr double SupportX=6.,SupportHalfWidth=.30,KeelFirst=.50,KeelLast=5.50;
inline constexpr double KeelHalfWidth=.035,KeelDepth=.03,MinPadDepth=.04;
inline constexpr double MaxResidual=.018,MaxGrade=.23,MinScale=.90,MaxScale=1.06;
// Requires a Core body grant, V6 support and a rigid display.
// Disable WPO, set Response=0 and instance wetness from the current site.
}
