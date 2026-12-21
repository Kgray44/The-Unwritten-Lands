#pragma once
#include "Forest.h"
#include <set>

namespace Odyssey
{
// Preflight simultaneous old + incoming requests against the full fixed
// trail, both end groves and every pre-existing dense cell. No live mesh
// edits. Only Core can register, keep and retire overlapping sections.
struct Band
{
    int Begin{},End{},TotalFine{};
    std::vector<std::pair<int,int>> Owners;
    int Missing=0;
    bool Fits() const {return !Missing && !Owners.empty() && TotalFine*289+33400<=420000;}
};
inline std::optional<std::vector<Band>> Bands(const Route& r,const Grid& base,const Forest& forest,
                                             const std::atomic_bool& cancel)
{
    if(!r.Ready() || r.Id.Forest!=forest.Signature() || base.Fine!=r.NewFine) return {};
    std::vector<Band> list;
    // Blocks of 32 edges. Include two preceding and two following
    // blocks, plus the next handover in both directions. A native host
    // still needs radial requests for players leaving this route.
    for(int i=0;i<int(r.Feet.size())-1;i+=32)
    {
        if(cancel) return {};
        Band band{};
        band.Begin=std::max(0,i-96);
        band.End=std::min(int(r.Feet.size())-1,i+128);
        auto mask=std::make_unique<Grid>(base);
        std::set<std::pair<int,int>> cells;
        for(int j=band.Begin;j<band.End;++j)
        {
            if(!Bank::Each(r.Feet[j],r.Feet[j+1],0.,[&](int x,int y,Bank::Radius){
                if(!cells.emplace(x,y).second) return true;
                const int u=Land::Half+x*64,v=Land::Half+y*64;
                if(u<Bank::HaloM || v<Bank::HaloM || u+64+Bank::HaloM>=2*Land::Half ||
                   v+64+Bank::HaloM>=2*Land::Half) return false;
                for(int a=(u-Bank::HaloM)/Grid::B;a<=(u+64+Bank::HaloM)/Grid::B;++a)
                    for(int b=(v-Bank::HaloM)/Grid::B;b<=(v+64+Bank::HaloM)/Grid::B;++b)
                        if(!mask->Dense(a,b)){mask->Base[b*Grid::N+a]=0;++mask->Fine;}
                return true;
            })) return {};
        }
        band.Owners.assign(cells.begin(),cells.end());
        for(const auto& [x,y]:band.Owners)
            if(!forest.Known({64.*x+32.,64.*y+32.},0.)) ++band.Missing;
        band.TotalFine=mask->Fine;
        list.push_back(std::move(band));
    }
    return list;
}
}
