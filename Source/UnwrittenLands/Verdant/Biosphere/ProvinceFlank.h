#pragma once
#include "ProvinceIndividuals.h"
#include "ProvinceThickets.h"

// Fresh provinces, opt-in lower revision. Stable one-way dependency:
// accepted adult plans, then sealed events, then the original family
// contest. Never read an active view, pending neighbour or live weather.
namespace Verdant::Biosphere::ForestTiles::Flanks
{
namespace U=Thickets;
namespace A=Individuals;
using Margin=U::Pocket::Margin;
inline constexpr unsigned Revision=1;
inline constexpr double RadiusM=9.;
static_assert(U::Revision==1 && A::Revision==1 && A::Model::Revision==55);
static_assert(RadiusM>LargestSweepM+U::Pocket::Reach);

// Supply complete signed batches, including explicitly empty owners.
// Bind the two spans together once after Individuals::Verify on the
// accepted immutable surface. The reader returns stable storage.
template<class Batches>
struct Adults
{
    const Batches& Read;
    std::optional<std::span<const Row>> operator()(const Ticket& k,int i,int j) const
    {
        const auto batch=Read(k,i,j);
        if (!batch || batch->Key!=k || batch->X!=i || batch->Y!=j ||
            batch->Rows.size()!=batch->Models.size() || batch->Rows.size()>MaxRows) return {};
        return batch->Rows;
    }
    const A::Model::Plan* Description(const Ticket& k,const Row& r) const
    {
        const int i=int(std::floor(r.Tree.X/TileM)),j=int(std::floor(r.Tree.Y/TileM));
        const auto b=Read(k,i,j);
        if (!b || b->Key!=k || b->X!=i || b->Y!=j || b->Rows.size()>MaxRows ||
            b->Rows.size()!=b->Models.size()) return nullptr;
        const auto it=std::lower_bound(b->Rows.begin(),b->Rows.end(),r.Tree.Id,
            [](const Row& a,std::uint64_t id){return a.Tree.Id<id;});
        if (it==b->Rows.end() || &*it!=&r) return nullptr;
        const auto index=std::size_t(it-b->Rows.begin());
        const auto* m=[&]() -> const A::Model::Plan*
        {
            if constexpr (requires {b->SpruceAt(index);}) return b->SpruceAt(index);
            else return b->Models[index] ? &*b->Models[index] : nullptr;
        }();
        if (!m || !b->Matches(k,index,r.Tree.Id,m->Key) ||
            m->Traits[2]!=std::llround(r.Growth.Exposure*10000.) ||
            m->Traits[3]!=std::llround(r.Growth.Maturity*10000.)) return nullptr;
        return m;
    }
};

namespace Detail
{
using ForestTiles::Detail::Unit;
using Coast::Ramp;
struct Rim
{
    double Mass{},X{},Y{},Release{},Distance=RadiusM;
    // Crown angle falls off continuously at the sample edge. A lone
    // distant tree is weak. A balanced ring cancels its own direction.
    void Add(double dx,double dy,double sweep,double strength,double young)
    {
        const double d=std::hypot(dx,dy);
        Distance=std::min(Distance,d-sweep);
        const double w=strength*(1.-Ramp(4.,RadiusM,d))*std::min(1.,sweep/std::max(.01,d));
        Mass+=w;
        Release+=w*young;
        if (d>.01) {X+=w*dx/d;Y+=w*dy/d;}
    }

    Margin Influence(double room,double soil,double rock,double grade,double moisture,
                     double sun,double breakage,double exposure,double renewal,
                     double opening,double nurse) const
    {
        const double length=std::hypot(X,Y),age=Mass>0. ? Release/Mass : 0.;
        const double asymmetry=Mass>0. ? length/Mass : 0.;
        const double rim=Ramp(.10,.82,Mass)*Ramp(.22,.80,asymmetry);
        const double patch=Ramp(.29,.64,soil)*(1.-Ramp(.32,.61,rock))*
            (1.-Ramp(.39,.52,grade))*(1.-Ramp(.46,.78,opening));
        const double lee=(1.-.64*exposure)*Ramp(.12,.49,moisture)*(1.-Ramp(.84,.99,moisture));
        const double pulse=Unit(.18+.35*renewal+.24*age+.42*breakage+.45*nurse);
        const double strength=patch*lee*(.36+.64*sun)*pulse;
        const double edge=Unit(rim*strength);
        const double site=std::max(edge,.78*nurse*strength);
        // Bias offers into sheltered margins. A sparse upland with no
        // surrounding sources loses offers. A clearing stays a clearing.
        const double use=room*(.54+.46*Ramp(.10,.68,Mass));
        const double bias=use+(1.-use)*site;
        const bool directed=edge>.075 && length>.0001;
        return {Unit(bias),directed ? edge : 0.,directed ? X/length : 0.,
                directed ? Y/length : 0.,Distance,nurse};
    }
};
}

// Prior owns all existing predicates and a complete, signed 451/452
// nurse field. An explicit empty event ledger returns known zero only.
// A positive nurse value is a preference outside the wood, never a permit.
template<class Prior,class Batches>
struct Rights
{
    U::Key Trial;
    U::Key Control;
    const Prior& Masks;
    const Adults<Batches>& Parents;
    bool Current(const U::Key& k) const
    {
        return k==Trial && k.Valid() && k.Flank && !Control.Flank && Control.Valid() &&
            k.Lower!=Control.Lower && k.Forest==Control.Forest && k.Events==Control.Events &&
            k.Fringe==Control.Fringe && Masks.Current(k);
    }
    bool Paired(const U::Key& k,const Adults<Batches>& read) const
    {
        return &read==&Parents && Current(k);
    }
    std::optional<bool> Clear(const U::Key& k,const U::Shoot& shoot) const
    {
        if (!Current(k)) return {};
        return Masks.Clear(k,shoot);
    }
    std::optional<bool> Bands(const U::Key& k,const Row& p,
                              const Arbor::CrownBands::Profile& profile) const
    {
        if (!Current(k)) return {};
        if (p.Mount==Seat::Escarpment || p.Mount==Seat::Canopy101) return false;
        if constexpr (requires {Parents.Read(k.Forest,0,0)->SpruceAt(0);})
            if (p.Tree.Form==202 || p.Tree.Form==203) return false;
        // An old Bankwood crown profile describes only the stock birch.
        // Keep the complete 302 disc when the signed owner uses A63.
        if constexpr (requires {Parents.Read(k.Forest,0,0)->BirchAt(0);})
        {
            if (p.Tree.Form==302)
            {
                const int i=int(std::floor(p.Tree.X/TileM)),j=int(std::floor(p.Tree.Y/TileM));
                const auto b=Parents.Read(k.Forest,i,j);
                if (!b || b->Key!=k.Forest || b->X!=i || b->Y!=j ||
                    b->Rows.size()!=b->Models.size() || b->Rows.size()>MaxRows) return {};
                const auto it=std::lower_bound(b->Rows.begin(),b->Rows.end(),p.Tree.Id,
                    [](const Row& a,std::uint64_t id){return a.Tree.Id<id;});
                if (it==b->Rows.end() || &*it!=&p) return {};
                const auto n=std::size_t(it-b->Rows.begin());
                // Use the palette's actual compatibility and full-disc
                // rules even if the mesh is absent on the display side.
                if (!Compatible(p,b->Models[n],b->Set)) return {};
                if (FullDisc(p,b->Set)) return false;
            }
        }
        return Masks.Bands(k,p,profile);
    }
    template<class Sample,class Plants>
    std::optional<Margin> Flank(const U::Key& k,const Sample& p,const Woodland::Floor& f,
        const Plants& herbs,double room,double gap,const Adults<Batches>& read) const
    {
        if (!Paired(k,read)) return {};
        Detail::Rim rim;
        bool missing=false;
        if (!Nearby(k.Forest,p.X,p.Y,RadiusM,read,[&](const Row& row)
        {
            const auto& tree=row.Tree;
            double age=row.Growth.Maturity;
            double strength=row.Solid ? 1. : .26;
            if (row.Mount==Seat::Canopy101)
            {
                const auto* model=read.Description(k.Forest,row);
                if (!model) {missing=true;return;}
                const auto& v=model->Traits;
                // Older trees in enclosed, moist shelter exert more
                // lateral influence. This cannot change model or rights.
                age=.0001*v[3];
                strength=.49+.23*age+.000014*v[6]+.000014*v[7]-.000016*v[2];
            }
            rim.Add(tree.X-p.X,tree.Y-p.Y,row.SweepM(),strength,
                tree.Form==103 ? 1. : 1.-age);
        }) || missing) return {};
        const std::optional<double> nurse=Masks.Nurse(k,p.X,p.Y);
        if (!nurse || !(*nurse>=0. && *nurse<=1.) || !Current(k)) return {};
        return rim.Influence(room,p.Soil,p.Bedrock,p.Grade,p.Moisture,f.Sun,
            f.Breakage,p.Exposure,herbs.Regrowth,gap,*nurse);
    }
};
}
