#pragma once
#include "Bodies.h"
#include "Drift.h"

namespace Verdant::Relics::Afterstorm
{
// Late, nonblocking micro-litter only. Addresses retain the original
// ordinal gaps. Refit all pieces from their signed parent on each load.
struct Source {std::uint64_t Id;unsigned Mask;};
inline constexpr Source Wildwood[]={
    {9537249464001185952ull,27}
};
inline constexpr Source Corrie[]={
    {11056045501542640702ull,27},
    {11056045501542680663ull,9},
    {11056045501542743144ull,25},
    {11056045501542763637ull,29},
    {11056045501542771822ull,31},
    {11056045501542837382ull,13},
    {11056045501543809114ull,31},
    {11056045501543820381ull,5},
    {11056045501544763519ull,23},
    {11056045501544827098ull,5},
    {11056045501544844416ull,15},
    {11056045501546845366ull,29},
    {11056045501547992184ull,31}
};
inline constexpr Source Ridge[]={
    {14826294886348723294ull,5},
    {14826294886348732514ull,31},
    {14826294886349776014ull,11},
    {14826294886349860972ull,31},
    {14826294886350941225ull,7},
    {14826294886350960704ull,5},
    {14826294886351947934ull,13},
    {14826294886352968806ull,13},
    {14826294886353025239ull,21},
    {14826294886354038895ull,29}
};
struct Edition
{
    std::uint64_t Wood,Receipt;
    std::span<const Source> Sites;
    unsigned Pieces;
};
inline constexpr Edition Editions[]={
    {0x935b84b7db428fe9ull,0x90e176bcbd593058ull,Wildwood,4},
    {0xfba3cc9e3a8e10b2ull,0x056c77952897fd09ull,Corrie,47},
    {Bodies::RidgeReceipt,0xed7f7ead12ea718dull,Ridge,33}
};
struct ContactMask
{
    Fragment Piece;
    double LowM,HighM,SupportM;
};
struct Litter
{
    std::uint64_t Token,Wood,Receipt;
    std::vector<ContactMask> Pieces;
};

// DryContact in Shed handles the entire support disc. Final must include
// the complete V3 prior, vetoed floor, A32/A35 grants and closed crowns.
// Confirm handles live water, oversized rocks, wildlife, edits, routes,
// and omitted obstacles on the same current final generation.
template<class Floor,class Confirm>
std::optional<Litter> FitAll(const World& w,const Canopy& trees,std::uint64_t token,
                             const FirstGrowth::Candidates& sites,const Floor& final,const Confirm& confirm)
{
    if (token<=sites.Token || !Bodies::Exact(sites) || !trees.Current(w) ||
        sites.Frame.Digest!=w.Digest || sites.Frame.Producer!=w.Producer ||
        sites.Frame.Snapshot!=trees.Snapshot()) return {};
    const Edition* recipe=nullptr;
    for (const auto& r:Editions) if (r.Wood==sites.Frame.Expected) recipe=&r;
    if (!recipe) return {};
    Litter out{token,recipe->Wood,recipe->Receipt,{}};
    out.Pieces.reserve(recipe->Pieces);
    FirstGrowth::ER::Receipt stamp;
    const auto open=[&](double x,double y,double radius){
        for (const auto& p:sites.Parts)
            if (std::hypot(x-p.X,y-p.Y)<=radius+p.RadiusM) return false;
        for (const auto& row:out.Pieces)
        {
            const auto& p=row.Piece;
            if (std::hypot(x-p.Pose.Origin.X,y-p.Pose.Origin.Y)<=radius+p.RadiusM) return false;
        }
        return final(x,y,radius)==true;
    };
    for (const auto& item:recipe->Sites)
    {
        const auto parent=(std::uint64_t(w.Field.Seed)<<32) |
                          (((item.Id>>10)&1023u)<<16) | (item.Id&1023u);
        const auto index=ParentIndex(trees,parent);
        if (!index) return {};
        const auto group=Shed(w,trees,token,*index,unsigned(item.Id>>20)&15u,open,item.Mask);
        if (!group || group->Id!=item.Id || group->Neighbour!=parent) return {};
        unsigned selected=0;
        for (unsigned i=0;i<group->Count;++i)
        {
            const auto& f=group->Pieces[i];
            const auto& q=f.Pose.Origin;
            const auto& art=*Arbor::Litter::Find(f.Code);
            const double tilt=f.RadiusM*art.MaxGrade;
            const ContactMask m{f,q.Z-tilt-f.Scale*art.DepthM,q.Z+tilt+f.Scale*art.HeightM,f.Scale*art.RadiusM};
            if (confirm(m,token)!=true) return {};
            selected|=1u<<f.Ordinal;
            stamp.Word(f.EventId);stamp.Word(f.Code);stamp.Word(f.Ordinal);
            stamp.Disc(q.X,q.Y,f.RadiusM);stamp.Scalar(m.LowM);stamp.Scalar(m.HighM);
            out.Pieces.push_back(m);
        }
        if (selected!=item.Mask) return {};
    }
    if (out.Pieces.size()!=recipe->Pieces || stamp.Value!=recipe->Receipt) return {};
    return out;
}

template<class Confirm>
std::optional<Litter> Resolve(const Woods::Rights& current,const FirstGrowth::Candidates& sites,
                              const Confirm& confirm)
{
    if (!current.Current()) return {};
    const auto free=[&](double x,double y,double radius){return current.Clear(x,y,radius);};
    auto result=FitAll(current.Land,current.Trees,current.Token,sites,free,confirm);
    if (!current.Current()) return {};
    return result;
}
}
