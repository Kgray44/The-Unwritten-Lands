#pragma once
#include "ProvinceIndividuals.h"
#include "ProvinceGrowthLight.h"
#include "../Arbor/MapleModel.h"
#include <variant>

namespace Verdant::Biosphere::ForestTiles::MixedModels
{
namespace Spruce=Arbor::TreeModel;
namespace Maple=Arbor::MapleModel;
using Record=std::variant<std::monostate,Spruce::Plan,Maple::Plan>;
inline constexpr unsigned Revision=1;
static_assert(Spruce::Revision==55 && Maple::Revision==56 && GrowthLight::Revision==1);
static_assert(sizeof(Record)<=56);
constexpr bool SameBounds(unsigned code)
{
    const auto* tree=Maple::Find(code);
    const auto* bank=Hill::BankFor(code);
    const auto* mesh=Art::MeshFor(code);
    return tree && bank && mesh && tree->ExistingProxy && tree->HoldM==1.15 &&
        bank->Limits.Intent==Art::Collision::ExistingProxy &&
        bank->Limits.RootM==tree->RootM && bank->Limits.ReliefM==tree->ReliefM &&
        bank->Limits.MaxGrade==tree->MaxGrade && bank->Limits.CrownM==tree->CrownM &&
        bank->Limits.ClearanceM==tree->ClearanceM &&
        bank->Limits.TrunkHeightM==tree->TrunkHeightM && bank->Limits.TrunkRadiusM==tree->TrunkRadiusM &&
        tree->ProxyX==.04 && tree->ProxyY==-.02 && tree->ProxyZ==1.99 &&
        int(tree->HeightM*100.+.5)==mesh->MaxCm[2] && int(tree->DepthM*100.+.5)==-mesh->MinCm[2];
}
static_assert(SameBounds(202) && SameBounds(203));

inline bool Required(const Row& row)
{
    return row.Mount==Seat::Canopy101 || (row.Mount==Seat::Bankwood && Maple::Find(row.Tree.Form));
}
inline std::uint64_t Serial(const Record& r)
{
    if (const auto* tree=std::get_if<Spruce::Plan>(&r)) return tree->Key;
    if (const auto* tree=std::get_if<Maple::Plan>(&r)) return tree->Key;
    return 0;
}
inline bool Compatible(const Row& r,const Record& record)
{
    const auto& t=r.Tree;
    if (t.Form==101 && r.Mount!=Seat::Canopy101 && r.Mount!=Seat::Escarpment) return false;
    if (Maple::Find(t.Form) && r.Mount!=Seat::Bankwood) return false;
    if (r.Mount==Seat::Escarpment && (t.Form!=101 || r.Grade<=.52)) return false;
    if (!Required(r)) return std::holds_alternative<std::monostate>(record);
    if (!(r.Solid && r.Grade>=0. && r.Grade<=.52 && r.RootM==1.15*t.Scale &&
          t.Scale>=.90 && t.Scale<=1.06 && t.Yaw>=0. && t.Yaw<360.)) return false;
    if (r.Mount==Seat::Canopy101)
    {
        const auto* m=std::get_if<Spruce::Plan>(&record);
        return m && Individuals::Compatible(*m,t) && r.CrownM==m->CrownM*t.Scale &&
               std::abs(r.HeightM-m->HeightM*t.Scale)<=1.e-9;
    }
    const auto* m=std::get_if<Maple::Plan>(&record);
    const auto* a=Maple::Find(t.Form);
    return m && a && m->Form==t.Form && m->Id==t.Id && Maple::Valid(*m) &&
        m->Traits[0]==std::llround(1000.*t.Scale) && m->Traits[1]==std::llround(10.*t.Yaw)%3600 &&
        r.CrownM==a->CrownM*t.Scale && std::abs(r.HeightM-a->HeightM*t.Scale)<=1.e-9;
}
struct Batch
{
    Ticket Key;
    int X,Y;
    std::span<const Row> Rows;
    std::span<const Record> Models;
    bool Matches(const Ticket& k,std::size_t index,std::uint64_t id,std::uint64_t meshKey) const
    {
        if (k!=Key || !k.Valid() || Rows.size()!=Models.size() || index>=Rows.size() ||
            !meshKey || Rows[index].Tree.Id!=id || Serial(Models[index])!=meshKey) return false;
        return Required(Rows[index]) && Compatible(Rows[index],Models[index]);
    }
    const Spruce::Plan* SpruceAt(std::size_t i) const
    {
        return i<Models.size() ? std::get_if<Spruce::Plan>(&Models[i]) : nullptr;
    }
};
namespace Preflight
{
template<class Source>
Record Describe(const Source& src,const Site& site,const Row& row,GrowthLight::Context& context)
{
    const auto& t=row.Tree;
    auto input=Individuals::Preflight::Measure(src,site,row);
    const auto gap=context.At(src,t.X,t.Y,t.Z);
    if (!input || !gap) return {};
    input->GapX=gap->X;input->GapY=gap->Y;
    if (t.Form==101)
    {
        if (const auto m=Spruce::Resolve(*input)) return *m;
    }
    else if (const auto m=Maple::Resolve(*input)) return *m;
    return {};
}

struct Storage
{
    int X,Y;
    GrowthLight::Context Light;
    std::array<Record,MaxRows> Plans{};
    explicit Storage(int x,int y):X(x),Y(y),Light(x,y){}
    template<class Source>
    bool Observe(const Source& src,const Site& site,const Row& proposal,int i,int j)
    {
        // Whole-root contact can still change even a gentle offer to
        // A51. Keep() drops its unused plan. It never sees a maple slot.
        if ((proposal.Tree.Form!=101 && !Maple::Find(proposal.Tree.Form)) ||
            site.Grade>.52) return true;
        const auto model=Describe(src,site,proposal,Light);
        if (!Serial(model)) return false;
        const int u=i-X*Cells,v=j-Y*Cells;
        if (u>=0 && u<Cells && v>=0 && v<Cells) Plans[v*Cells+u]=model;
        return true;
    }
    bool Keep(const Row& row,unsigned cell,unsigned index)
    {
        if (cell>=MaxRows || index>cell) return false;
        if (!Required(row)) Plans[index]=std::monostate{};
        else
        {
            if (!Compatible(row,Plans[cell])) return false;
            if (index!=cell) Plans[index]=Plans[cell];
        }
        return true;
    }
};
}

// Bind once to every dependent layer, including event rights, art
// readers and ground herbs. Never borrow A31 or A30 vertical bands.
inline bool FullDisc(const Row& r)
{
    return r.Mount==Seat::Escarpment || Required(r);
}

// Same adult owner and conflict test. The new ticket must supersede the
// actual control, whether A31 or A55. Includes both model revisions and
// the light revision. A missed dependency cannot downgrade a single row.
class Plan
{
    ForestTiles::Plan Base;
    std::optional<Preflight::Storage> Workset;
    bool Stop(){Base.Cancel();return false;}
public:
    bool Begin(const Ticket& k,const Ticket& control,int x,int y)
    {
        Ticket expected=control;
        expected.Ecology=k.Ecology;
        if (!control.Valid() || control.Ecology==k.Ecology || expected!=k || !Base.Begin(k,x,y)) return Stop();
        Workset.emplace(x,y);
        return true;
    }
    bool Ready() const {return Base.Ready();}
    unsigned Work() const {return Base.Work();}
    unsigned LightSamples() const {return Workset ? Workset->Light.Samples() : 0;}
    int TileX() const {return Base.TileX();}
    int TileY() const {return Base.TileY();}
    const Counts& Stats() const {return Base.Stats();}
    void Cancel(){Base.Cancel();}
    template<class Source>
    bool Step(const Ticket& k,const Source& src,unsigned budget)
    {
        if (!Workset) return Stop();
        return Base.Advance(k,src,budget,&*Workset);
    }
    std::optional<Batch> Resolve(const Ticket& k) const
    {
        const auto rows=Base.Resolve(k);
        if (!rows || !Workset) return {};
        return Batch{k,TileX(),TileY(),*rows,std::span<const Record>(Workset->Plans.data(),rows->size())};
    }
};
static_assert(sizeof(Plan)<=224*1024);

// Call once per owner before handing any models to native registration.
// Reuse the bounded light stencil throughout a copied batch. Later mesh
// handoffs also require Batch::Matches and registered transform checks.
template<class Source>
bool Verify(const Ticket& k,const Source& src,const Batch& batch)
{
    if (batch.Key!=k || !src.Current(k) || !Inside(batch.X,batch.Y) ||
        batch.Rows.size()>MaxRows || batch.Rows.size()!=batch.Models.size()) return false;
    GrowthLight::Context light(batch.X,batch.Y);
    std::uint64_t prior=0;
    for (std::size_t i=0;i<batch.Rows.size();++i)
    {
        const auto& r=batch.Rows[i];
        const auto& t=r.Tree;
        if (!Compatible(r,batch.Models[i]) || t.Id<=prior ||
            !(std::floor(t.X/TileM)==batch.X && std::floor(t.Y/TileM)==batch.Y)) return false;
        if (t.Id!=Id(k.Seed,int(std::floor(t.X/Pitch)),int(std::floor(t.Y/Pitch)))) return false;
        prior=t.Id;
        if (!Required(r)) continue;
        const auto s=src.Sample(t.X,t.Y);
        if (!s || !Detail::Valid(*s) || s->Z!=t.Z || s->Exposure!=r.Growth.Exposure ||
            Preflight::Describe(src,*s,r,light)!=batch.Models[i]) return false;
    }
    return src.Current(k);
}
}
