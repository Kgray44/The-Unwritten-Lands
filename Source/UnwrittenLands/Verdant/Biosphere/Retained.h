#pragma once
#include "Understory.h"
#include <type_traits>

namespace Verdant::Biosphere
{
// Living::Floor follows the five tree groups. Arch and Stack are offshore.
// Appended beach groups must never shift the existing Wrack and Scarp slots.
struct RetainedRoot { double X,Y,Radius; };

template<class Scale>
double RetainedRadius(int k,const Scale& s)
{
    constexpr int floorSlot=5,wrack=floorSlot+SpeciesCount+2,scarp=wrack+1,beach=scarp+1;
    if (k<floorSlot || k==wrack-2 || k==wrack-1 || k>=beach+6) return 0.;
    double radius;
    // Strand preserves S.Scale on Z even on the base form. Long
    // and wide scales are presentation only. Shale shares its slot
    // with river gravel. Use a single conservative envelope there
    // so toggling beach art cannot change an inland exclusion.
    if (k==scarp) radius=std::hypot(1.61*s.X,.96*s.Y)+.17;
    else if (k==wrack || (k>=beach && k<beach+3)) radius=.93*s.Z;
    else if (k>=beach+3) radius=.50*s.Z;
    else if (k==floorSlot+int(Herb::Shale)) radius=.50*std::max(s.X,s.Z);
    else radius=s.X*Library[k-floorSlot].Space;
    return radius;
}

template<class Stand,class Roots>
bool IndexRetained(const Request& r,int floorIndex,const Stand& scene,Roots& retained)
{
    constexpr int floorSlot=5,arch=floorSlot+SpeciesCount,stack=arch+1;
    constexpr int wrack=stack+1,scarp=wrack+1,beach=scarp+1;
    constexpr int total=int(std::extent_v<decltype(scene.Plants)>);
    if (floorIndex!=floorSlot || (total!=beach && total!=beach+6)) return false;

    for (int k=floorSlot;k<total;++k)
    {
        if (k==arch || k==stack) continue;
        if (scene.Plants[k].Num()>8192) return false;
        for (const auto& t:scene.Plants[k])
        {
            const auto v=t.GetLocation()*.01;
            if (std::abs(v.X-(r.X+.5)*TileM)>16. || std::abs(v.Y-(r.Y+.5)*TileM)>16.) continue;
            if (t.ContainsNaN() || retained.Num()>=2048) return false;
            const double radius=RetainedRadius(k,t.GetScale3D().GetAbs());
            if (!(radius>0.) || !std::isfinite(radius)) return false;
            retained.Add(RetainedRoot{v.X,v.Y,radius});
        }
    }
    return true;
}
}
