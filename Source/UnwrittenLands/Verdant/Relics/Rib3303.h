#pragma once
#include "Overturn3302.h"

namespace Verdant::Relics::Bodies::Trial3303
{
// One opt-in Core build across all translation units. Never infer a
// different source for an existing asset, instance, save or LOD.
#if defined(VERDANT_RELICS_RIB_3303) && VERDANT_RELICS_RIB_3303
inline constexpr bool Selected=true;
#else
inline constexpr bool Selected=false;
#endif
inline constexpr unsigned Revision=Selected ? 3303u : 3302u;
inline constexpr const char* Source(unsigned code,const char* original)
{
    if (code==Uprooted) return Selected ? "SM_Blowdown_OverturnRib" : Trial3302::MeshName;
    if (code==Undercut && Selected) return "SM_Blowdown_UndercutRib";
    return original;
}

// First +Y intersection projected in the local XZ plane. Double-sided
// geometry in cm. This supplements the signed mesh and body contracts.
// Do not infer a hidden animal from hitting one rib.
struct Sight
{
    double FirstCm=1.e6;
    void Add(Point a,Point b,Point c)
    {
        const auto u=Delta(b,a),v=Delta(c,a);
        const double det=u.X*v.Z-u.Z*v.X;
        if (std::abs(det)<=1.e-10) return;
        const double dx=52.-a.X,dz=15.-a.Z;
        const double x=(dx*v.Z-dz*v.X)/det,z=(dz*u.X-dx*u.Z)/det;
        const double depth=a.Y+x*u.Y+z*v.Y;
        if (x>=-1.e-8 && z>=-1.e-8 && x+z<=1.+1.e-8 &&
            depth>=0. && depth<=49.) FirstCm=std::min(FirstCm,depth);
    }
    bool Matches(unsigned level) const
    {
        constexpr double depth[]={36.183,36.383,36.872,36.614};
        return level<4 && std::abs(FirstCm-depth[level])<.01;
    }
};
}
