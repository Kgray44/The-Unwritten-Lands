#pragma once
#include "Drift.h"
#include "../Ecoregions/Community.h"

namespace Verdant::Zephyr
{
// One optional, weakly owned lookup per ambient opportunity. Collisions
// thin the display sample. No query ever invents a flower or moves a bud.
struct Bud
{
    V P{};
    unsigned Token{};
};

template<class Owner>
struct Lupines
{
    struct Entry { Bud Flower; Owner Patch; };
    static constexpr unsigned Count=2048;
    std::array<Entry,Count> Bins{};
    unsigned Sequence{};

    static unsigned Bin(int x,int y)
    {
        return Coast::Scramble(unsigned(x)*0x2dc81e91u^unsigned(y)*0x91d6c259u)%(Count/2)*2;
    }
    static int Cell(double x){return int(std::floor(x/5.));}

    void Add(V p,Owner patch)
    {
        if (!(std::abs(p.X)<512. && std::abs(p.Y)<512. && std::abs(p.Z)<512.)) return;
        const unsigned first=Bin(Cell(p.X),Cell(p.Y));
        const unsigned slot=first+(Bins[first].Flower.Token>Bins[first+1].Flower.Token);
        Sequence=Sequence%(0xffffffffu/Count-1)+1;
        Bins[slot]={{p,Sequence*Count+slot},patch};
    }

    template<class Registered>
    bool Valid(unsigned token,Registered&& registered) const
    {
        const auto& e=Bins[token%Count];
        return token && token==e.Flower.Token && registered(e.Patch);
    }

    template<class Registered>
    Bud Nearest(V eye,Registered&& registered) const
    {
        Bud out;
        if (!(std::abs(eye.X)<518. && std::abs(eye.Y)<518.)) return out;
        double best=4.2*4.2;
        for (int y=Cell(eye.Y)-1;y<=Cell(eye.Y)+1;++y)
        for (int x=Cell(eye.X)-1;x<=Cell(eye.X)+1;++x)
        {
            const unsigned first=Bin(x,y);
            for (unsigned i=first;i<first+2;++i)
            {
                const auto& e=Bins[i];
                const double d=(eye-e.Flower.P).Squared();
                if (d>=best || !e.Flower.Token || !registered(e.Patch)) continue;
                out=e.Flower;
                best=d;
            }
        }
        return out;
    }
};

inline Flake Visitor(Bud bud,double shelter,double insects,double temperature,double sun,
                     Breeze air,bool daylight,unsigned key)
{
    const double lee=1.-.73*shelter;
    if (!bud.Token || !daylight || sun<.24 || insects<.08 || temperature<10. ||
        air.Wet>.46 || air.Rain>.01 || air.Wind.Squared()*lee*lee>36.) return {};
    Flake bee;
    bee.Type=Kind::Bee;
    bee.Bloom=bud.Token;
    bee.Anchor=bud.P;
    bee.PhaseRad=Tau*Draw(key,46);
    bee.Tint=Draw(key,47);
    bee.Length=.014+.005*bee.Tint;
    bee.Shelter=shelter;
    bee.Life=4.6+.82*bee.Tint;
    bee.Angle=bee.PhaseRad+Tau*.5;
    bee.P=bud.P+V{.68*std::cos(bee.PhaseRad),.68*std::sin(bee.PhaseRad),.42};
    return bee;
}

template<class Contact>
inline Flake Visit(const Terra::Valley::World& world,const Biosphere::Woodland::Canopy& stand,
                   Bud flower,Breeze air,bool daylight,unsigned key,Contact& sample,
                   Frame& result,const Ecoregions::Profiles& regions)
{
    const auto p=flower.P;
    const auto floor=stand.At(world,p.X,p.Y);
    if (!floor) return {};
    const auto region=Ecoregions::Sample(world,p.X,p.Y,floor->Shade,regions);
    if (!region) return {};
    ++result.Queries;
    const auto ground=sample(p);
    if (!ground || ground->Water || p.Z-ground->Height<.1 || p.Z-ground->Height>2.5) return {};
    if (ground->Rain>=0.) air.Rain=ground->Rain;
    return Visitor(flower,region->Shelter,region->Insects,region->TemperatureC,floor->Sun,air,daylight,key);
}
}
