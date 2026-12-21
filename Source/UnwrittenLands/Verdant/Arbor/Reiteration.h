#pragma once
#include <array>
#include <optional>

// A112. Additional wood only, in the original upright parent's frame (metres).
// This is never a replacement for the parent's authority or old masks.
namespace Verdant::Arbor::Reiteration
{
inline constexpr unsigned Revision=11201;
inline constexpr double StemRadiusM=.60, StemHalfM=.15;
struct Point { double X,Y,Z; };
struct Cylinder { double X,Y,RadiusM,LowM,HighM; };
struct Fork
{
    const char* Mesh;
    const char* Parent;
    std::array<Point,7> Path;
    Cylinder Head, Hard;
};

// Sweep the whole polyline continuously (each chord plus a horizontal disk
// and vertical interval), and the head cylinder. Both include 35/35/8 cm
// motion, but no registration allowance. Apply uniform scale once, then
// parent yaw and pivot. Hard includes all wood and the proximal 35% of
// each masked rib. First trial requires Full against Full on both sides.
inline constexpr std::optional<Fork> Resolve(unsigned display,unsigned sector)
{
    if ((display!=11203 && display!=11202) || sector>=8) return std::nullopt;
    constexpr const char* reach[]={
        "SM_Reiteration_Reach0","SM_Reiteration_Reach1","SM_Reiteration_Reach2","SM_Reiteration_Reach3",
        "SM_Reiteration_Reach4","SM_Reiteration_Reach5","SM_Reiteration_Reach6","SM_Reiteration_Reach7"};
    constexpr const char* vault[]={
        "SM_Reiteration_Vault0","SM_Reiteration_Vault1","SM_Reiteration_Vault2","SM_Reiteration_Vault3",
        "SM_Reiteration_Vault4","SM_Reiteration_Vault5","SM_Reiteration_Vault6","SM_Reiteration_Vault7"};
    constexpr double d=.7071067811865475244;
    constexpr double c[]={1,d,0,-d,-1,-d,0,d};
    const double x=c[sector],y=c[(sector+6)%8];
    const bool wide=display==11203;
    const auto start=wide ? Point{.3389960019259466,.06366178495012634,7.460625}
                          : Point{.08979619168144165,.009276490180610136,7.385};
    // Assign each member separately for MSVC constant evaluation under Unreal.
    Fork item{};
    item.Mesh=wide ? reach[sector] : vault[sector];
    item.Parent=wide ? "SM_Scaffold_Reach" : "SM_Bankwood_Vault";
    item.Path={{start, wide ? Point{.18,-.27,7.88} : Point{.45,-.09,7.81},
                  wide ? Point{.06,-.53,8.76} : Point{.73,-.16,8.69},
                  wide ? Point{.04,-.42,10.4} : Point{.68,-.14,10.4},
                  {0,0,12},{1.60*x,1.60*y,13.30},{3.10*x,3.10*y,14.55}}};
    item.Head={3.10*x,3.10*y,2.85,13.35,16.35};
    item.Hard={3.10*x,3.10*y,2.72,13.35,16.35};
    return item;
}
static_assert(!Resolve(808,0) && !Resolve(11203,8) &&
              Resolve(11202,2)->Path[6].Y==3.10 && Resolve(11203,4)->Head.X==-3.10);
}
