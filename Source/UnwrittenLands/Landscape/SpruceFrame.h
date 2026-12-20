#pragma once
#include "../Verdant/Biosphere/ProvinceIndividuals.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <span>

namespace Living::SpruceFrame
{
namespace F=Verdant::Biosphere::ForestTiles;
namespace I=F::Individuals;
namespace M=Verdant::Arbor::TreeModel;
using Key=F::Ticket;
using U64=std::uint64_t;

struct View
{
    double X,Y,Z; // Eye in island metres, never a generator input.
    double FocalPixels; // Width / (2*tan(horizontal FOV/2)).
};

// Projected full-height proxy, deliberately conservative near the root.
// Every view gets a vote, including off-axis stems. Coarser graphics tiers
// affect detail only. A far tree still uses its own plan and pose.
enum class Quality { Full, Balanced, Light };
inline std::optional<unsigned> Detail(const F::Row& r,U64 key,std::span<const View> views,
                                      Quality quality,std::optional<unsigned> previous={})
{
    if (!key || views.empty() || (previous && *previous>3) || !(r.HeightM>0.)) return {};
    double pixels=0.;
    for (const auto& v:views)
    {
        if (!(v.FocalPixels>0. && v.FocalPixels<=1.e6 && std::abs(v.X)<=1.e6 &&
              std::abs(v.Y)<=1.e6 && std::abs(v.Z)<=1.e6)) return {};
        const auto& t=r.Tree;
        const double dz=v.Z-std::clamp(v.Z,t.Z,t.Z+r.HeightM);
        const double d=std::hypot(v.X-t.X,v.Y-t.Y,dz);
        if (!(d>=0. && d<=4.e6)) return {};
        pixels=std::max(pixels,r.HeightM*v.FocalPixels/std::max(.1,d));
    }
    const double weight=quality==Quality::Full ? 1. : quality==Quality::Balanced ? .76 :
        quality==Quality::Light ? .54 : 0.;
    if (weight==0.) return {};
    // Phase the thresholds by stem, never by tile, group order or camera.
    pixels*=weight*(.94+.12*double(key&1023u)/1023.);
    constexpr double thresholds[]={490.,185.,84.};
    unsigned lod=previous.value_or(3);
    while (lod && pixels>=thresholds[lod-1]*(previous ? 1.08 : 1.)) --lod;
    while (lod<3 && pixels<thresholds[lod]*(previous ? .92 : 1.)) ++lod;
    return lod;
}

struct Item { unsigned Index,Lod; };

class Snapshot
{
    friend struct Change;
    Key Ticket{};
    int X{},Y{};
    unsigned Size=0,Used=0;
    std::array<F::Row,F::MaxRows> Rows{};
    std::array<I::Record,F::MaxRows> Models{};
    std::array<Item,F::MaxRows> Items{};
public:
    I::Batch Read() const
    {
        return {Ticket,X,Y,{Rows.data(),Size},{Models.data(),Size}};
    }
    std::span<const Item> Orders() const {return {Items.data(),Used};}

    // Called on a fresh, budgeted staging object, never the visible snapshot.
    // Copy both spans together. This does not acquire ownership of any actor.
    bool Capture(const Key& k,const I::Batch& batch,std::span<const View> views,
                 Quality quality,const Snapshot* prior=nullptr)
    {
        if (Ticket.Valid() || !k.Valid() || batch.Key!=k || !F::Inside(batch.X,batch.Y) ||
            batch.Rows.size()!=batch.Models.size() || batch.Rows.size()>F::MaxRows ||
            (prior && (prior->Ticket!=k || prior->X!=batch.X || prior->Y!=batch.Y ||
                       prior->Size!=batch.Rows.size()))) return false;
        unsigned count=0;
        U64 last=0;
        for (unsigned i=0;i<batch.Rows.size();++i)
        {
            const auto& r=batch.Rows[i];
            const auto& t=r.Tree;
            const auto& m=batch.Models[i];
            if (t.Id<=last || !(std::floor(t.X/F::TileM)==batch.X && std::floor(t.Y/F::TileM)==batch.Y &&
                std::abs(t.Z)<=512.) || t.Id!=F::Id(k.Seed,int(std::floor(t.X/F::Pitch)),int(std::floor(t.Y/F::Pitch))) ||
                bool(m)!=(r.Mount==F::Seat::Canopy101)) return false;
            if (prior)
            {
                const auto& p=prior->Rows[i];
                const auto& a=p.Tree;
                if (p.Mount!=r.Mount || a.Id!=t.Id || a.Form!=t.Form || a.X!=t.X || a.Y!=t.Y ||
                    a.Z!=t.Z || a.Scale!=t.Scale || a.Yaw!=t.Yaw || prior->Models[i]!=m) return false;
            }
            Rows[i]=r;
            Models[i]=m;
            last=t.Id;
            if (!m) continue;
            if (!batch.Matches(k,i,t.Id,m->Key) || !r.Solid || r.Slot>=3 ||
                !(r.Grade>=0. && r.Grade<=m->MaxGrade && r.RootM==m->RootM*t.Scale &&
                  r.CrownM==m->CrownM*t.Scale && std::abs(r.HeightM-m->HeightM*t.Scale)<=1.e-9)) return false;
            std::optional<unsigned> previous;
            if (prior)
            {
                if (count>=prior->Used || prior->Items[count].Index!=i) return false;
                previous=prior->Items[count].Lod;
            }
            auto lod=Detail(r,m->Key,views,quality,previous);
            if (!lod) return false;
            Items[count++]={i,*lod};
        }
        Ticket=k;
        X=batch.X; Y=batch.Y;
        Size=unsigned(batch.Rows.size());
        Used=count;
        return true;
    }
};

struct Basis
{
    double X,Y,Z,C,S,Scale,Radians,Phase;
    Basis(const F::Row& row,U64 key,int cellX,int cellY)
    {
        const auto& t=row.Tree;
        X=100.*(t.X-16.*cellX); Y=100.*(t.Y-16.*cellY); Z=100.*t.Z;
        Radians=std::remainder(t.Yaw,360.)*.017453292519943295;
        C=std::cos(Radians); S=std::sin(Radians);
        Scale=t.Scale;
        Phase=double((key>>32)&1023u)/1024.;
    }
    std::array<double,3> Rotate(double x,double y,double z) const
    {
        return {C*x-S*y,S*x+C*y,z};
    }
    std::array<double,3> Point(double x,double y,double z) const
    {
        const auto p=Rotate(x,y,z);
        return {X+p[0]*Scale,Y+p[1]*Scale,Z+p[2]*Scale};
    }
};
}
