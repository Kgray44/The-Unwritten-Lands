#pragma once
#include "Reiteration.h"
#include <string_view>

// A112 second, disjoint edition. Keep every previously certified 11201
// measurement independent. Never map either edition onto a retained save.
namespace Verdant::Arbor::PalmarRelease
{
using Reiteration::Fork;
using Reiteration::Point;
using Reiteration::Cylinder;
using Reiteration::StemHalfM;
using Reiteration::StemRadiusM;
inline constexpr unsigned Revision=11202;

inline constexpr std::optional<Fork> Resolve(unsigned display,unsigned sector)
{
    auto f=Reiteration::Resolve(display,sector);
    if (f && display==11202)
    {
        constexpr const char* names[]={
            "SM_PalmarRelease_Vault0","SM_PalmarRelease_Vault1",
            "SM_PalmarRelease_Vault2","SM_PalmarRelease_Vault3",
            "SM_PalmarRelease_Vault4","SM_PalmarRelease_Vault5",
            "SM_PalmarRelease_Vault6","SM_PalmarRelease_Vault7"};
        f->Parent="SM_Palmate_Vault";
        f->Mesh=names[sector];
    }
    return f;
}

// Check against the actual parent and its whole component before selecting.
// Registered composite and local + packed pose checks still belong to the host.
inline constexpr std::optional<Fork> Bind(unsigned display,unsigned sector,
                                          std::string_view parent,unsigned revision)
{
    const auto f=Resolve(display,sector);
    if (!f || revision!=Revision || parent!=f->Parent) return std::nullopt;
    return f;
}

static_assert(Reiteration::Revision==11201 &&
              Bind(11203,5,"SM_Scaffold_Reach",Revision).has_value() &&
              Bind(11202,2,"SM_Palmate_Vault",Revision).has_value() &&
              !Bind(11202,2,"SM_Bankwood_Vault",Revision) &&
              !Bind(11202,2,"SM_SugarLift_Vault",Revision) &&
              !Bind(11202,2,"SM_Palmate_Vault",11201) &&
              !Bind(11203,5,"SM_Shoulder_Reach",Revision) &&
              !Bind(11202,8,"SM_Palmate_Vault",Revision) &&
              !Resolve(809,0));
}
