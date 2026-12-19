#pragma once
#include "Renewal.h"
#include "BeltMix.h"
#include "../Arbor/CrownBands.h"

namespace Verdant::Biosphere::Woodland
{
// A separate fresh recipe. Borrow the actual accepted, sorted mixed
// rows, their derived canopy and the immutable forestry ticket. The owner
// pins the exact A31/A30/A6/A5 and A32 display set and all V6 grants to
// this ticket. Missing geometry invalidates that entire optional cohort.
class CanopyLayer
{
    using Row=GapSaplings::Row;
    using Bands=Arbor::CrownBands::Profile;
    const Canopy& Trees;
    const World& Land;
    const Regeneration& Prior;
    const Rights* Retained;
    GapSaplings Plan;
    std::span<const Belt::Row> Stems;
    std::size_t Verified=0;
    friend class GapSaplings;

    std::optional<Rights::Neighbours> Nearby(double x,double y) const
    {
        return Rights::Stand(Trees,x,y);
    }
    bool OpenFloor(double x,double y,double edge) const
    {
        if (Retained) return Retained->OpenFloor(x,y,edge);
        return !Thicket::Corridor(x,y,edge) && Thicket::PriorFree(Prior,x,y,edge);
    }

    static const Bands* Profile(const Belt::Row& parent)
    {
        const auto& p=parent.Tree;
        return Arbor::CrownBands::Find(p.Form,p.Id,parent.Growth.Exposure,parent.Growth.Maturity,parent.Slope);
    }
    bool SameParent(std::size_t i) const
    {
        const auto original=Trees.Parent(i);
        const auto& src=Stems[i];
        const auto& p=src.Tree;
        if (!original || original->Id!=p.Id || original->Form!=p.Form || original->X!=p.X ||
            original->Y!=p.Y || original->Z!=p.Z || original->Yaw!=p.Yaw || original->Scale!=p.Scale ||
            (i && Stems[i-1].Tree.Id>=p.Id)) return false;
        const auto& a=*TreeArt::Find(p.Form);
        const auto* b=Profile(src);
        if (!b) return a.Class==TreeArt::Age::Sapling;
        return b->Code==p.Form && !b->Bands.empty() && b->RootM<=a.RootM && b->RadiusM<=a.CrownM;
    }

    std::optional<bool> Separated(const Row& row,double edge) const
    {
        const auto& p=row.Plant;
        const auto* young=Arbor::CrownBands::Find(p.Form,p.Id,0.,0.,false);
        if (!young || young->Code!=p.Form || young->Bands.empty() ||
            young->RadiusM*p.Scale>row.Crown || young->RootM*p.Scale>row.Root) return {};
        return Rights::Space(Trees,p.X,p.Y,edge,[&](const Stem& held)->std::optional<bool>{
            const auto it=std::lower_bound(Stems.begin(),Stems.end(),held.Id,
                [](const Belt::Row& s,std::uint64_t id){return s.Tree.Id<id;});
            if (it==Stems.end() || it->Tree.Id!=held.Id) return {};
            const auto* b=Profile(*it);
            // No envelope for a Whip or Switch. Its entire padded disc wins.
            if (!b) return false;
            const double dx=p.X-held.X,dy=p.Y-held.Y;
            return Disjoint(*b,held.Z,held.Scale,*young,p.Z,p.Scale,std::hypot(dx,dy));
        });
    }
public:
    // Compare closed vertical slabs in island metres. The horizontal
    // buffer is in addition to full motion. Keep a 2 cm vertical seam.
    static bool Disjoint(const Bands& a,double z,double scale,const Bands& b,double h,double size,double d)
    {
        if (!(scale>0. && size>0. && d>=0. && std::isfinite(z+h+scale+size+d)) ||
            a.Bands.empty() || b.Bands.empty()) return false;
        for (const auto& q:b.Bands)
        {
            const double lo=h+size*q.LowM-.02,hi=h+size*q.HighM+.02;
            for (const auto& p:a.Bands)
            {
                if (z+scale*p.LowM>hi) break;
                if (z+scale*p.HighM<lo) continue;
                if (d<=scale*p.RadiusM+size*q.RadiusM+GapSaplings::Gap) return false;
            }
        }
        return true;
    }

    // Late overlay preserves all completed floor passes. Early reservation
    // is only for fresh coupled worlds, with the ordinary prior inventory
    // complete and no derived plants started. Feed its reserved discs into
    // a fresh Regeneration before Step, then generate every later pass.
    explicit CanopyLayer(const Rights& r):
        Trees(r.Trees),Land(r.Land),Prior(r.Prior),Retained(&r){}
    CanopyLayer(const Canopy& c,const World& w,const Regeneration& inventory):
        Trees(c),Land(w),Prior(inventory),Retained(nullptr){}
    CanopyLayer(const CanopyLayer&)=delete;
    CanopyLayer& operator=(const CanopyLayer&)=delete;

    bool Current(std::uint64_t token) const
    {
        if (!token || Plan.Failed || Plan.Token!=token || Stems.size()!=Trees.Count()) return false;
        return Retained ? Retained->Token==token && Retained->Current() :
            Prior.Current(Trees,Land,token) && Thicket::CompletePrefix(Prior);
    }
    bool Begin(const BeltMix& mixed,std::uint64_t token,bool matchingDisplay)
    {
        if (Plan.Token || Plan.Failed || !token || !matchingDisplay || !Belt::Control(Land)) return Plan.Stop();
        Plan.Token=token;
        Stems=mixed.Rows();
        if (!Current(token) || Stems.empty() || Stems.size()>BeltMix::MaxRows) return Plan.Stop();
        Plan.Recipe=Renewal;
        Plan.Allocate(Stems.size());
        return true;
    }
    bool Ready() const {return Plan.Token && !Plan.Failed && Verified==Stems.size() && Plan.Cursor==Stems.size();}
    template<class Contact>
    bool Step(std::uint64_t token,const Contact& contact,unsigned budget)
    {
        if (!budget || !Current(token)) return Plan.Stop();
        while (budget && Verified<Stems.size())
        {
            if (!SameParent(Verified)) return Plan.Stop();
            ++Verified;
            --budget;
        }
        for (;budget && Plan.Cursor<Stems.size();--budget,++Plan.Cursor)
            if (!Plan.Family(*this,Stems[Plan.Cursor].Tree,contact)) return Plan.Stop();
        return true;
    }
    std::optional<std::span<const Row>> Resolve(std::uint64_t token) const
    {
        if (!Ready() || !Current(token)) return {};
        return std::span<const Row>(Plan.Rows);
    }
    const auto& Stats() const {return Plan.Stats();}
    std::size_t Bytes() const {return sizeof(*this)-sizeof(Plan)+Plan.Bytes();}
};
}
