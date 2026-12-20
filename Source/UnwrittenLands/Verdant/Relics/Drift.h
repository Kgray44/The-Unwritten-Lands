#pragma once
#include "Debris.h"

namespace Verdant::Relics
{
// Independent of a downed trunk. A broken spruce can shed a snapped
// branch, spray and needle casts into clear lee pockets. Offer together
// or not at all, in fixed order. No stand change or per-frame simulation.
struct Drift
{
    std::uint64_t Id,Neighbour,Snapshot,Token;
    unsigned Producer,Digest;
    std::array<Fragment,5> Pieces{};
    unsigned Count=0;
    bool operator==(const Drift&) const=default;

    template<class Clear>
    bool ClearAll(const Clear& clear) const
    {
        if (Count<2 || Count>Pieces.size()) return false;
        for (unsigned k=0;k<Count;++k)
        {
            const auto& p=Pieces[k];
            if (clear(p.Pose.Origin.X,p.Pose.Origin.Y,p.RadiusM)!=true) return false;
        }
        return true;
    }
};

inline constexpr unsigned Gusts=6;
template<class Clear>
std::optional<Drift> Shed(const World& w,const Canopy& trees,std::uint64_t token,
                          std::size_t parent,unsigned attempt,const Clear& clear,unsigned slots=31u)
{
    if (!(slots&1u) || slots>31u || !token || attempt>=Gusts || !trees.Current(w)) return {};
    const auto p=trees.Parent(parent);
    if (!p || p->Form!=103) return {};
    const int i=int(p->Id&65535u),j=int((p->Id>>16)&65535u);
    const auto id=(std::uint64_t(w.Digest)<<32)|0x64000000u|(attempt<<20)|(unsigned(j)<<10)|unsigned(i);
    const auto salt=Coast::Scramble(w.Field.Seed^w.Producer^w.Digest^0x726c6301u);
    const Coast::Field field{salt,w.Field.Radius,w.Field.Relief};
    auto draw=[&](int n){return Coast::Unit(salt,i,j,28700+64*int(attempt)+n);};
    const double regional=1.23*field.Noise(p->X,p->Y,78.,28142);
    const double yaw=regional+2.8*((attempt+draw(0))/Gusts-.5);
    const double dx=std::cos(yaw),dy=std::sin(yaw);
    const double spread=Arbor::Stand::Find(103)->CrownM*p->Scale+.40+2.4*draw(1);
    Drift d{id,p->Id,trees.Snapshot(),token,w.Producer,w.Digest};
    for (unsigned slot=0;slot<d.Pieces.size();++slot)
    {
        if (!(slots&(1u<<slot))) continue; // preserve original sparse ordinals
        const int n=3+int(slot)*6;
        const unsigned code=slot==0 ? 408u : slot==1 ? 406u : 405u;
        const auto& a=*Arbor::Litter::Find(code);
        const double size=a.MinScale+(a.MaxScale-a.MinScale)*draw(n);
        const double support=a.RadiusM*size;
        const double radius=support+size*std::max(a.HeightM,a.DepthM)*a.MaxGrade+.025;
        const double u=spread+.25*slot+.14*draw(n+1);
        const double v=slot ? (slot%2 ? -.5 : .5)*(.42+.85*draw(n+2)) : 0.;
        const double x=p->X+dx*u-dy*v,y=p->Y+dy*u+dx*v;
        if (std::hypot(x,y)<=6.71+radius ||
            (x>=-radius && x<=68.+radius && std::abs(y)<=3.55+radius) ||
            (x>=43.-radius && x<=61.+radius && y>=-radius && y<=7.+radius) ||
            clear(x,y,radius)!=true)
        {
            if (!slot) return {};
            continue;
        }
        bool overlap=false;
        for (unsigned k=0;k<d.Count;++k)
        {
            const auto& b=d.Pieces[k];
            if (std::hypot(x-b.Pose.Origin.X,y-b.Pose.Origin.Y)<=radius+b.RadiusM) overlap=true;
        }
        if (overlap) continue;
        const auto s=w.At(x,y);
        if (!s || !Woods::Usable(*s) || s->Soil<.20 || s->Bedrock>.78 ||
            s->ChannelM<13.+radius || s->CoastM<5.+radius)
        {
            if (!slot) return {};
            continue;
        }
        const double angle=yaw+(draw(n+3)-.5)*(slot ? 3.4 : .9);
        const Woods::Bud bud{id,p->Id,code,0,x,y,angle,size,radius,support,a.MaxGrade,size*a.ReliefM};
        const auto g=Woods::DryContact(w,bud,s->ElevationM,true);
        if (!g)
        {
            if (!slot) return {};
            continue;
        }
        const auto pose=Tangent({x,y,g->Z},std::cos(angle),std::sin(angle),*g);
        d.Pieces[d.Count++]={id,slot,code,pose,size,radius};
    }
    if (d.Count<2) return {};
    return d;
}
}
