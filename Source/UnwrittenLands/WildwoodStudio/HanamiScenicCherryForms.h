#pragma once
#include "YoshinoBCPhysical.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace WildwoodStudio::HanamiScenicCherry
{
// Explicit spatial archetypes, not a generated white/tree/age claim. Actual
// source positions supplied by the named Rosewater owner, never the camera.
struct XY{double X=0.,Y=0.;};
struct Anchors
{
    bool Ready=false;XY Approach,Grove,Shoulder,Bank,Island,Meadow,Ridge;
    bool Valid()const{
        if(!Ready)return false;
        const std::array<XY,7> A{{Approach,Grove,Shoulder,Bank,Island,Meadow,Ridge}};
        for(const auto& p:A)if(!std::isfinite(p.X+p.Y)||std::abs(p.X)>256.||std::abs(p.Y)>256.)return false;
        return std::hypot(Approach.X-Grove.X,Approach.Y-Grove.Y)>3.&&std::hypot(Island.X-Meadow.X,Island.Y-Meadow.Y)>5.;
    }
};
enum class Relationship{MixedApproach,Grove,Shoulder,WetEdge,Island,Meadow,Ridge,Background};
inline double Distance(XY a,double x,double y){return std::hypot(a.X-x,a.Y-y);}
inline Relationship At(const Anchors& a,double x,double y)
{
    if(!a.Valid()||!std::isfinite(x+y))return Relationship::Background;
    // Protect landmark foreground and original approach; never consume
    // meadow canopy space. Other bands use nearest actual named anchor.
    if(Distance(a.Island,x,y)<10.)return Relationship::Island;
    if(Distance(a.Approach,x,y)<12.)return Relationship::MixedApproach;
    if(Distance(a.Meadow,x,y)<14.)return Relationship::Meadow;
    const std::array<XY,4> Nodes{{a.Grove,a.Shoulder,a.Bank,a.Ridge}};
    const std::array<Relationship,4> Names{{Relationship::Grove,Relationship::Shoulder,Relationship::WetEdge,Relationship::Ridge}};
    unsigned best=0;double nearest=24.;
    for(unsigned i=0;i<Nodes.size();++i){const double d=Distance(Nodes[i],x,y);if(d<nearest){nearest=d;best=i+1;}}
    return best?Names[best-1]:Relationship::Background;
}
// Real B 7.3186m secondary crown only. Never a young sapling or white form.
// Existing BCSeat remains final physical gate (all eight support samples,
// exact source proxy, clearance, age/lineage). Clustered proposal only.
inline bool SecondaryB(Relationship r,double share,double age,double district,double core,double exposure,double canopy,double patch,double roulette)
{
    if(r==Relationship::MixedApproach||r==Relationship::Island||r==Relationship::Meadow||
       !std::isfinite(share+age+district+core+exposure+canopy+patch+roulette)||
       age<.20||age>.72||exposure<.18||exposure>.78||canopy<.15||canopy>.92||
       !YoshinoBC::LineageHabitat(YoshinoBC::B,share,age,district,core))return false;
    const double region=r==Relationship::Grove?.65:r==Relationship::Shoulder?.62:r==Relationship::WetEdge?.52:r==Relationship::Ridge?.48:.37;
    // Smooth spatial group bias; retain independent individual lottery
    // and preserve rare mature A broad crowns throughout all bands.
    const double opportunity=region*(.55+.45*std::clamp(patch,0.,1.));
    return roulette<opportunity;
}
}
