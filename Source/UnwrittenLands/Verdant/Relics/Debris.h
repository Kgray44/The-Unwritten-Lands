#pragma once
#include "Windthrow.h"

namespace Verdant::Relics
{
// Id is the owning event plus the unthinned ordinal. Never re-number
// survivors when a reservation suppresses a fragment. Yaw in radians.
struct Fragment
{
    std::uint64_t EventId;
    unsigned Ordinal,Code;
    Frame Pose;
    double Scale,RadiusM;
    bool operator==(const Fragment&) const=default;
};

inline constexpr unsigned Slots=18;
template<class Clear>
std::optional<Fragment> Debris(const World& w,const Canopy& trees,std::uint64_t token,
                               const Event& e,unsigned slot,const Clear& clear)
{
    if ((e.Code!=Uprooted && e.Code!=Hollow) || slot>=Slots || !Current(w,trees,token,e)) return {};
    const auto& p=e.Past;
    const bool spruce=e.Code==Uprooted;
    const auto draw=[&](int n)
    {
        return Coast::Unit(Coast::Scramble(w.Field.Seed^w.Digest^w.Producer),
                           int(e.Id&1023u),int((e.Id>>10)&1023u),28200+int(slot)*12+n);
    };
    // Breakage travels toward the crown. Wetter pockets retain leaf
    // drifts, punkwood and later fern recruitment on the sheltered flank.
    const bool fern=slot>=14,branch=slot<6;
    const double chance=fern ? p.Fern : branch ? .29+.42*p.Storm+.22*(1.-p.Decay) : .67;
    if (draw(0)>chance) return {};
    const double along=branch ? 4.4+3.7*draw(1) : .32+5.53*draw(1);
    const auto& h=e.Bed.Holds[0];
    const double centre=-Art::Find(e.Code)->Mouth.Y;
    const double side=centre+(slot%2 ? 1. : -1.)*(.70+1.21*draw(2)*draw(2));
    const double x=h.X+along*h.DX-side*h.DY,y=h.Y+along*h.DY+side*h.DX;
    const auto site=w.At(x,y);
    if (!site || !Woods::Usable(*site)) return {};
    const auto floor=trees.At(w,x,y);
    if (!floor) return {};
    const double wear=.61*p.Decay+.25*site->Moisture+.14*floor->Shade;
    const double size=fern ? .58+.35*draw(3) : .84+.28*draw(3);
    const double heading=std::atan2(h.DY,h.DX)+(draw(4)-.5)*(branch ? 1.9 : 6.28);
    unsigned code;
    double radius,support,grade,relief;
    if (fern)
    {
        code=site->Moisture>.43 ? 504u : 503u;
        const auto& a=*Biosphere::Vale::Find(code);
        radius=size*a.TiltedRadiusM;
        support=size*a.SupportM;
        grade=.61;
        relief=size*.18*a.BuriedM;
    }
    else
    {
        if (branch) code=spruce ? 408u : draw(5)<wear ? 410u : 407u;
        else if (floor->Birch>.045 && draw(6)<.34)
            code=draw(7)<.32 ? 409u : draw(5)<wear ? 404u : 403u;
        else code=spruce ? (draw(5)<wear ? 405u : 406u) : (draw(5)<wear ? 402u : 401u);
        const auto& a=*Arbor::Litter::Find(code);
        support=size*a.RadiusM;
        grade=a.MaxGrade;
        relief=size*a.ReliefM;
        radius=support+size*std::max(a.HeightM,a.DepthM)*grade;
    }
    const double pad=radius+.025;
    if (std::hypot(x,y)<=6.71+pad ||
        (x>=-pad && x<=68.+pad && std::abs(y)<=3.55+pad) ||
        (x>=43.-pad && x<=61.+pad && y>=-pad && y<=7.+pad) || clear(x,y,pad)!=true) return {};
    // Caller also arbitrates fragments against each other and other logs.
    if (!e.Bed.ClearAll([&](double u,double v,double r){
        return std::hypot(u-x,v-y)>r+pad;
    })) return {};
    const Woods::Bud bud{e.Id,e.Neighbour,code,0,x,y,heading,size,radius,support,grade,relief};
    const auto bed=Woods::DryContact(w,bud,site->ElevationM,true);
    if (!bed) return {};
    const Frame pose=Tangent({x,y,bed->Z},std::cos(heading),std::sin(heading),*bed);
    return Fragment{e.Id,slot,code,pose,size,pad};
}
}
