#pragma once
#include "ProvinceModels.h"
#include "../Arbor/BirchModel.h"

// Fresh planning comparison only. No renderer, split binding or authority.
// Keep the existing competition and the immutable A55/A56 preflight. A63
// is attached before ground and clearance, never inferred from a winner.
namespace Verdant::Biosphere::ForestTiles::BirchCohort
{
namespace B=Arbor::BirchModel;
namespace M=MixedModels;
inline constexpr unsigned Revision=1;
static_assert(B::Revision==63 && M::Revision==1 && GrowthLight::Revision==1);
constexpr bool SameBounds()
{
    const auto* tree=B::Find(302);
    const auto* bank=Hill::BankFor(302);
    const auto* mesh=Art::MeshFor(302);
    return tree && bank && mesh && tree->ExistingProxy && tree->HoldM==1.15 &&
        bank->Limits.Intent==Art::Collision::ExistingProxy &&
        bank->Limits.RootM==tree->RootM && bank->Limits.ReliefM==tree->ReliefM &&
        bank->Limits.MaxGrade==tree->MaxGrade && bank->Limits.CrownM==tree->CrownM &&
        bank->Limits.ClearanceM==tree->ClearanceM &&
        bank->Limits.TrunkHeightM==tree->TrunkHeightM && bank->Limits.TrunkRadiusM==tree->TrunkRadiusM &&
        tree->ProxyX==.04 && tree->ProxyY==-.02 && tree->ProxyZ==1.99 &&
        int(tree->HeightM*100.+.5)==mesh->MaxCm[2] && int(tree->DepthM*100.+.5)==-mesh->MinCm[2];
}
static_assert(SameBounds() && !B::Find(301));

inline bool Compatible(const Row& r,const B::Plan& plan)
{
    const auto& t=r.Tree;
    if (t.Form!=302) return plan==B::Plan{};
    const auto& a=B::Lantern;
    return r.Mount==Seat::Bankwood && r.Solid && t.Id && t.Id==plan.Id &&
        t.Form==plan.Form && B::Valid(plan) && r.Grade>=0. && r.Grade<=a.MaxGrade &&
        t.Scale>=.90 && t.Scale<=1.06 && t.Yaw>=0. && t.Yaw<360. &&
        r.Growth.Exposure>=0. && r.Growth.Exposure<=1. &&
        r.Growth.Maturity>=0. && r.Growth.Maturity<=1. &&
        plan.Traits[0]==std::llround(1000.*t.Scale) &&
        plan.Traits[1]==std::llround(10.*t.Yaw)%3600 &&
        plan.Traits[2]==std::llround(10000.*r.Growth.Exposure) &&
        plan.Traits[3]==std::llround(10000.*r.Growth.Maturity) &&
        double(plan.Traits[4])<=10000.*r.Grade+.5001 &&
        r.RootM==a.HoldM*t.Scale && r.CrownM==a.CrownM*t.Scale &&
        std::abs(r.HeightM-a.HeightM*t.Scale)<=1.e-9;
}
inline bool FullDisc(const Row& r)
{
    return r.Tree.Form==302 || M::FullDisc(r);
}

// A different type so no ordinary consumer can accept a partially
// modelled stand or issue the old A30 vertical certificate on these sites.
struct Study
{
    Ticket Key;
    int X,Y;
    std::span<const Row> Rows;
    std::span<const M::Record> Earlier;
    std::span<const B::Plan> Birches;
};

namespace Preflight
{
template<class Source>
std::optional<B::Plan> Describe(const Source& src,const Site& site,const Row& r,GrowthLight::Context& light)
{
    const auto& t=r.Tree;
    if (t.Form!=302) return {};
    auto input=Individuals::Preflight::Measure(src,site,r);
    if (!input) return {};
    const auto gap=light.At(src,t.X,t.Y,t.Z);
    if (!gap) return {};
    input->GapX=gap->X;input->GapY=gap->Y;
    return B::Resolve(*input);
}
struct Storage
{
    M::Preflight::Storage Base;
    std::array<B::Plan,MaxRows> Birches{};
    explicit Storage(int x,int y):Base(x,y){}
    template<class Source>
    bool Observe(const Source& src,const Site& site,const Row& r,int i,int j)
    {
        if (r.Tree.Form!=302) return Base.Observe(src,site,r,i,j);
        if (site.Grade>B::Lantern.MaxGrade) return true;
        const auto plan=Describe(src,site,r,Base.Light);
        if (!plan || !B::Valid(*plan)) return false;
        const int u=i-Base.X*Cells,v=j-Base.Y*Cells;
        if (u>=0 && u<Cells && v>=0 && v<Cells) Birches[v*Cells+u]=*plan;
        return true;
    }
    bool Keep(const Row& r,unsigned cell,unsigned index)
    {
        if (!Base.Keep(r,cell,index)) return false;
        // A pivot may have become a deep-root 101 at the full support
        // test. That row may never retain its discarded 302 plan.
        if (r.Tree.Form==302)
        {
            if (!Compatible(r,Birches[cell])) return false;
            if (cell!=index) Birches[index]=Birches[cell];
        }
        else Birches[index]={};
        return true;
    }
};
}

class Plan
{
    ForestTiles::Plan Adult;
    std::optional<Preflight::Storage> Workset;
public:
    bool Begin(const Ticket& k,const Ticket& control,int x,int y)
    {
        Ticket expected=control;
        expected.Ecology=k.Ecology;
        if (!control.Valid() || k.Ecology==control.Ecology || k!=expected || !Adult.Begin(k,x,y))
        {
            Adult.Cancel();return false;
        }
        Workset.emplace(x,y);
        return true;
    }
    bool Ready() const {return Adult.Ready();}
    void Cancel(){Adult.Cancel();}
    template<class Source>
    bool Step(const Ticket& k,const Source& src,unsigned budget)
    {
        return Workset && Adult.Advance(k,src,budget,&*Workset);
    }
    std::optional<Study> Resolve(const Ticket& k) const
    {
        const auto rows=Adult.Resolve(k);
        if (!rows || !Workset) return {};
        return Study{k,Adult.TileX(),Adult.TileY(),*rows,
            {Workset->Base.Plans.data(),rows->size()},{Workset->Birches.data(),rows->size()}};
    }
};
static_assert(sizeof(Plan)<=256*1024);

inline bool SameSeat(const Row& a,const Row& b)
{
    const auto& t=a.Tree;
    const auto& u=b.Tree;
    return t.Id==u.Id && t.Form==u.Form && t.X==u.X && t.Y==u.Y && t.Z==u.Z &&
        t.Scale==u.Scale && t.Yaw==u.Yaw && a.RootM==b.RootM && a.CrownM==b.CrownM &&
        a.HeightM==b.HeightM && a.Grade==b.Grade && a.Mount==b.Mount && a.Slot==b.Slot &&
        a.Solid==b.Solid && a.Bank==b.Bank && a.Growth.Exposure==b.Growth.Exposure &&
        a.Growth.Maturity==b.Growth.Maturity;
}

// Read the entire signed older owner independently. Comparing only the
// three new spans would accept a common missing suffix or an empty tile.
template<class Source,class Control>
bool Matches(const Ticket& k,const Source& src,const Study& sample,const Control& control)
{
    Ticket expected=k;
    expected.Ecology=control.Key.Ecology;
    if (sample.Key!=k || !control.Key.Valid() || control.Key!=expected || expected==k ||
        !Inside(sample.X,sample.Y) || sample.Birches.size()!=sample.Rows.size() ||
        sample.Rows.size()>MaxRows || !src.Current(k)) return false;
    const auto before=control(expected,sample.X,sample.Y);
    if (!before || before->size()!=sample.Rows.size() ||
        !M::Verify(k,src,M::Batch{k,sample.X,sample.Y,sample.Rows,sample.Earlier})) return false;
    GrowthLight::Context light(sample.X,sample.Y);
    for (std::size_t n=0;n<sample.Rows.size();++n)
    {
        const auto& r=sample.Rows[n];
        const auto& model=sample.Birches[n];
        if (!SameSeat(r,(*before)[n]) || !Compatible(r,model)) return false;
        if (r.Tree.Form!=302) continue;
        const auto s=src.Sample(r.Tree.X,r.Tree.Y);
        if (!s || !Detail::Valid(*s) || s->Z!=r.Tree.Z || s->Exposure!=r.Growth.Exposure ||
            Preflight::Describe(src,*s,r,light)!=model) return false;
    }
    return control.Key==expected && src.Current(k);
}
}
