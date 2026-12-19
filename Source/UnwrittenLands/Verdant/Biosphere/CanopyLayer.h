#pragma once
#include "Renewal.h"
#include "BeltMix.h"
#include "../Arbor/CrownBands.h"
#include "../Arbor/YoungBands.h"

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
    std::vector<Row> Pending;
    std::size_t NextContact=0;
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

    const Bands* Lookup(const Stem& held) const
    {
        const auto it=std::lower_bound(Stems.begin(),Stems.end(),held.Id,
            [](const Belt::Row& s,std::uint64_t id){return s.Tree.Id<id;});
        if (it==Stems.end() || it->Tree.Id!=held.Id) return nullptr;
        return Profile(*it);
    }
    std::optional<bool> Separated(const Row& row,double edge) const
    {
        const auto& p=row.Plant;
        const auto* young=Arbor::CrownBands::Find(p.Form,p.Id,0.,0.,false);
        if (!young || young->Code!=p.Form || young->Bands.empty() ||
            young->RadiusM*p.Scale>row.Crown || young->RootM*p.Scale>row.Root) return {};
        return Rights::Space(Trees,p.X,p.Y,edge,[&](const Stem& held)->std::optional<bool>{
            const auto* b=Lookup(held);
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
    bool Ready() const
    {
        return Plan.Token && !Plan.Failed && Verified==Stems.size() &&
               Plan.Cursor==Stems.size() && NextContact==Pending.size();
    }
    // Generate an ordered superset from a sealed late stand. Treat every
    // possible contact as closed on the worker so neither accepted siblings
    // nor the per-parent limit can suppress a later candidate. Stations use
    // independent draws. Only the owner can commit rows, in Step below.
    template<class Cancel>
    bool PrepareContacts(std::uint64_t token,const Cancel& cancelled)
    {
        if (!Retained || !Current(token) || Verified || Plan.Cursor) return Plan.Stop();
        constexpr std::size_t limit=16384;
        const auto collect=[&](const Row& row,double)
        {
            if (Pending.size()>=limit) return GapSaplings::Right::Unknown;
            Pending.push_back(row);
            return GapSaplings::Right::Closed;
        };
        while (Plan.Cursor<Stems.size())
            if (cancelled() || !Step(token,collect,16)) return Plan.Stop();
        Plan.Reject.Closed=0;
        return Current(token) && !cancelled();
    }
    std::size_t ContactCount() const {return Pending.size();}
    // Consume only the parent validation budget. This leaves a single
    // window before any dependent sapling is considered. The owner may
    // arbitrate whole V6 events in this window and lock the winning set in
    // the contact predicate, or keep an empty known set for this edition.
    bool Inspect(std::uint64_t token,unsigned budget)
    {
        if (!budget || !Current(token) || Plan.Cursor) return Plan.Stop();
        while (budget && Verified<Stems.size())
        {
            if (!SameParent(Verified)) return Plan.Stop();
            ++Verified;
            --budget;
        }
        return true;
    }
    bool Inspected(std::uint64_t token) const
    {
        return !Plan.Cursor && Current(token) && Verified==Stems.size();
    }
    bool BeforeGrowth(std::uint64_t token,const World& w,const Canopy& trees) const
    {
        return !Retained && &Land==&w && &Trees==&trees && Inspected(token);
    }
    // Whole circular prism. Endpoints include terrain pitch, wind, the
    // approach and spoil where applicable, in absolute island metres.
    // This only certifies canopy and plant rights, never live acceptance.
    std::optional<bool> ClearEvent(std::uint64_t token,double x,double y,double radius,double low,double high,
                                   bool ordinaryWhipAndSwitch=false) const
    {
        if (!Inspected(token) || !Rights::Inside(x,y) || !(low<=high) ||
            !std::isfinite(low+high) || !(radius>0. && radius<=Rights::Limit)) return {};
        if (!OpenFloor(x,y,radius)) return false;
        return Rights::Space(Trees,x,y,radius,[&](const Stem& held)->std::optional<bool>{
            const auto* shape=Lookup(held);
            // Only a caller with the exact admitted ordinary pair may
            // supply this flag. All other small tree holds stay solid.
            if (!shape && ordinaryWhipAndSwitch) shape=Arbor::YoungBands::Find(held.Form);
            if (!shape) return false;
            const double d=std::hypot(held.X-x,held.Y-y);
            for (const auto& band:shape->Bands)
                if (held.Z+band.HighM*held.Scale>=low-.02 && held.Z+band.LowM*held.Scale<=high+.02 &&
                    d<=radius+band.RadiusM*held.Scale) return false;
            return true;
        });
    }
    template<class Contact>
    bool Step(std::uint64_t token,const Contact& contact,unsigned budget)
    {
        if (!budget || !Current(token)) return Plan.Stop();
        if (Plan.Cursor==Stems.size() && NextContact<Pending.size())
        {
            // All offers for a parent are contiguous. Earlier admissions
            // and live terrain contacts have exactly the serial priority.
            for (;budget && NextContact<Pending.size();--budget,++NextContact)
            {
                const auto& row=Pending[NextContact];
                const auto size=Plan.Rows.size();
                if (size>=GapSaplings::PerParent &&
                    Plan.Rows[size-GapSaplings::PerParent].Parent==row.Parent) continue;
                const double edge=row.Crown+GapSaplings::Gap;
                if (!Plan.Free(row.Plant.X,row.Plant.Y,edge)) {++Plan.Reject.Sibling;continue;}
                const auto right=contact(row,edge);
                if (right==GapSaplings::Right::Closed) {++Plan.Reject.Closed;continue;}
                if (right!=GapSaplings::Right::Open) return Plan.Stop();
                Plan.Append(row);
            }
            return true;
        }
        if (Verified<Stems.size())
        {
            const auto start=Verified;
            if (!Inspect(token,budget)) return false;
            budget-=unsigned(Verified-start);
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
    std::size_t Bytes() const {return sizeof(*this)-sizeof(Plan)+Plan.Bytes()+Pending.capacity()*sizeof(Row);}
};
}
