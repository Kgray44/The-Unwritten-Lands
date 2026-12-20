#pragma once
#include "BankStand.h"
#include "../Arbor/Bankwood.h"
#include "../Arbor/Broadleaf.h"
#include "../Terra/ContactDisc.h"

// A read of an existing stem after Tether identifies a physical hit.
// No new grant, load model, collision writer, or bark contact inference.
namespace Verdant::Biosphere::Woodland::Yoke
{
using Id=std::uint64_t;
struct Roots
{
    double RadiusM{},HoldM{},CrownM{},FoliageBaseM{};
    double Limit{},ReliefM{},Grade{},RiseM{},DropM{};
    double ChannelM{},CoastM{},Soil{},Bedrock{},Moisture{};
    unsigned Faces{};
    bool operator==(const Roots&) const=default;
};

struct Witness
{
    Stem Tree{};
    bool Slope{};
    unsigned Parent{},Body{},Visual{},VisualCount{},Slot{};
    Roots Ground{};
};

constexpr bool Mature(unsigned code)
{
    const auto* a=TreeArt::Find(code);
    return (code==102 || code==202 || code==203 || code==302) && a &&
        a->Class==TreeArt::Age::Mature && a->Intent==TreeArt::Collision::ExistingProxy &&
        a->TrunkRadiusM==.16 && a->TrunkHeightM==4.67;
}

inline bool Identical(const Stem& p,const Stem& q)
{
    return p.Id==q.Id && p.Form==q.Form && p.X==q.X && p.Y==q.Y && p.Z==q.Z &&
           p.Scale==q.Scale && p.Yaw==q.Yaw;
}

// Replay the physical subsequence and the *separate* display ordinal.
// Incl. 101 and damaged 103 in the count, never in the eligible set.
// No cached item number survives a change in the authoritative sorted rows.
template<class Frozen>
std::optional<Witness> Join(std::span<const BeltMix::Row> rows,const Frozen& canopy,
                            unsigned bodies,Id id,Id snapshot,int item)
{
    if (!snapshot || !id || item<0 || unsigned(item)>=bodies || rows.empty() ||
        rows.size()>BeltMix::MaxRows || rows.size()!=canopy.Count() ||
        snapshot!=canopy.Snapshot()) return {};
    const auto selected=std::find_if(rows.begin(),rows.end(),
        [id](const auto& a){return a.Tree.Id==id;});
    if (selected==rows.end() || selected->Tree.Id!=id || !Mature(selected->Tree.Form) ||
        (selected->Original && selected->Slope)) return {};
    const auto& p=selected->Tree;
    const auto slot=[](const Stem& t){
        const auto* c=TreeArt::CrownFor(t.Form,t.Id);
        return c ? c->Slot : 0u;
    };
    Witness w{};
    w.Tree=p;
    w.Slope=selected->Slope;
    w.Slot=w.Slope ? 0u : slot(p);
    Id prior=0;
    unsigned physical=0;
    for (unsigned i=0;i<rows.size();++i)
    {
        const auto& row=rows[i];
        const auto& q=row.Tree;
        const auto* a=TreeArt::Find(q.Form);
        const auto accepted=canopy.Parent(i);
        if (!a || q.Id<=prior || !accepted || !Identical(*accepted,q) ||
            a->Intent==TreeArt::Collision::RequiresAuthority) return {};
        prior=q.Id;
        if (a->Intent!=TreeArt::Collision::ExistingProxy) continue;
        if (q.Id==id)
        {
            if (physical!=unsigned(item)) return {};
            w.Parent=i;
            w.Body=physical;
            w.Visual=w.VisualCount;
        }
        ++physical;
        if (q.Form==p.Form && row.Slope==w.Slope && (w.Slope || slot(q)==w.Slot)) ++w.VisualCount;
    }
    if (physical!=bodies || w.Visual>=w.VisualCount || w.Tree.Id!=rows[w.Parent].Tree.Id ||
        snapshot!=canopy.Snapshot()) return {};
    return w;
}

template<class Height>
std::optional<Roots> Measure(const Stem& p,bool slope,const Site& s,const Height& cm)
{
    if (!Mature(p.Form) || !p.Id || !Usable(s) || !PlantContact::Valid({p.X,p.Y,p.Z}) ||
        !PlantContact::Valid({p.Yaw,p.Scale,s.ElevationM}) ||
        std::abs(s.ElevationM-p.Z)>.00001 || p.Z<2.9) return {};
    const auto* bank=Arbor::Hillside::BankFor(p.Form);
    if (slope && !bank) return {};
    const auto& a=slope ? bank->Limits : *TreeArt::Find(p.Form);
    if (p.Scale<a.MinScale || p.Scale>a.MaxScale) return {};
    Roots g{};
    g.RadiusM=a.RootM*p.Scale;
    // Sloped broadleaf kept the original 101 exclusion when promoted.
    g.HoldM=slope ? 1.15*p.Scale : g.RadiusM;
    g.CrownM=a.CrownM*p.Scale;
    g.FoliageBaseM=a.ClearanceM*p.Scale;
    g.Limit=std::min(a.MaxGrade,a.ReliefM/a.RootM);
    g.ReliefM=a.ReliefM*p.Scale;
    g.ChannelM=s.ChannelM;
    g.CoastM=s.CoastM;
    g.Soil=s.Soil;
    g.Bedrock=s.Bedrock;
    g.Moisture=s.Moisture;
    if (!(g.ChannelM>13.+g.HoldM && g.CoastM>5.+g.HoldM)) return {};
    // Only the original metre heights on 4 m faces. Caller separately
    // verifies the registered terrain, unedited cells and fitted corridor.
    const auto read=[&](int i,int j){return .01*cm(Terra::Valley::Index(i+128,j+128));};
    const auto sample=[&](int i,int j,int d,const Terra::Contacts::Clip& clip)
    {
        const double a0=read(i,j),b=read(i+d,j),c=read(i,j+d);
        if (!PlantContact::Valid({a0,b,c})) return false;
        const auto range=clip.Range(a0,b,c);
        if (!(range.Hi>=range.Lo)) return false;
        const double grade=.25*std::hypot(b-a0,c-a0);
        g.Grade=std::max(g.Grade,grade);
        g.RiseM=std::max(g.RiseM,range.Hi-p.Z);
        g.DropM=std::max(g.DropM,p.Z-range.Lo);
        ++g.Faces;
        return g.Grade<=g.Limit && std::max(g.RiseM,g.DropM)<=g.ReliefM;
    };
    if (!Terra::Contacts::UnitDisc(128,p.X*.25,p.Y*.25,g.RadiusM*.25,sample) || !g.Faces) return {};
    return g;
}

inline std::optional<Witness> Resolve(const World& land,const Canopy& canopy,const BeltMix& mixed,
                                     unsigned bodies,Id id,Id snapshot,int item,Site* sample=nullptr)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (land.TrialFloor) return {};
#endif
    if (!canopy.Current(land) || !CoveSelection::ForestSeed(land.Field.Seed) ||
        !CoveSelection::MatchesProducer(land.Field,Terra::Valley::Recipe,land.Producer,land.Digest) ||
        (id>>32)!=land.Field.Seed ||
        bodies!=mixed.Stats().Physical) return {};
    auto w=Join(mixed.Rows(),canopy,bodies,id,snapshot,item);
    if (!w) return {};
    const auto s=land.At(w->Tree.X,w->Tree.Y);
    if (!s) return {};
    const auto roots=Measure(w->Tree,w->Slope,*s,[&](int i){return land.HeightCm(i);});
    if (!roots || !canopy.Current(land) || canopy.Snapshot()!=snapshot) return {};
    w->Ground=*roots;
    if (sample) *sample=*s;
    return w;
}

// Only brackets a possible axis-aligned test on the straight side.
// A pad clearance, friction or strength check cannot be inferred from this.
inline bool Straight(const Witness& w,const BankStand::Mounted& m,double heightM)
{
    if (!Mature(w.Tree.Form) || !BankStand::Aligned(w.Tree,m) || !PlantContact::Finite(heightM) ||
        m.Radius<.14 || m.Radius>.175) return false;
    const double half=.5*m.Height-m.Radius;
    const double fromCentre=w.Tree.Z+heightM-m.Center[2];
    return heightM>.15 && std::abs(fromCentre)+.15+.001<half;
}
}
