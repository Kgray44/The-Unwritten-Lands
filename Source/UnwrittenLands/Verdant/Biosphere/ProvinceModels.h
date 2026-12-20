#pragma once
#include "ProvinceIndividuals.h"
#include "ProvinceGrowthLight.h"
#include "../Arbor/MapleModel.h"
#include "../Arbor/BirchModel.h"
#include <variant>

namespace Verdant::Biosphere::ForestTiles::MixedModels
{
namespace Spruce=Arbor::TreeModel;
namespace Maple=Arbor::MapleModel;
namespace Birch=Arbor::BirchModel;
using Record=std::variant<std::monostate,Spruce::Plan,Maple::Plan,Birch::Plan>;
// The host pins the palette and all material revisions to Ecology once.
// Never select a palette from the species encountered in a single tile.
enum class Palette : unsigned char { Pair, Trio };
inline constexpr unsigned TrioRevision=1;
constexpr bool Known(Palette set){return set==Palette::Pair || set==Palette::Trio;}
inline constexpr unsigned Revision=1;
static_assert(Spruce::Revision==55 && Maple::Revision==56 && GrowthLight::Revision==1);
static_assert(sizeof(Record)<=56 && Birch::Revision==63);
template<class Profile>
constexpr bool SameBounds(unsigned code,const Profile* tree)
{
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
constexpr bool SameBounds(unsigned code){return SameBounds(code,Maple::Find(code));}
static_assert(SameBounds(202) && SameBounds(203) && SameBounds(302,Birch::Find(302)) && !Birch::Find(301));

inline bool Required(const Row& row,Palette set=Palette::Pair)
{
    return row.Mount==Seat::Canopy101 || (row.Mount==Seat::Bankwood &&
        (Maple::Find(row.Tree.Form) || (set==Palette::Trio && Birch::Find(row.Tree.Form))));
}
inline std::uint64_t Serial(const Record& r)
{
    if (const auto* tree=std::get_if<Spruce::Plan>(&r)) return tree->Key;
    if (const auto* tree=std::get_if<Maple::Plan>(&r)) return tree->Key;
    if (const auto* tree=std::get_if<Birch::Plan>(&r)) return tree->Key;
    return 0;
}
inline bool Compatible(const Row& r,const Record& record,Palette set=Palette::Pair)
{
    if (!Known(set)) return false;
    const auto& t=r.Tree;
    if (t.Form==101 && r.Mount!=Seat::Canopy101 && r.Mount!=Seat::Escarpment) return false;
    if ((Maple::Find(t.Form) || Birch::Find(t.Form)) && r.Mount!=Seat::Bankwood) return false;
    if (r.Mount==Seat::Escarpment && (t.Form!=101 || r.Grade<=.52)) return false;
    if (!Required(r,set)) return std::holds_alternative<std::monostate>(record);
    if (!(r.Solid && r.Grade>=0. && r.Grade<=.52 && r.RootM==1.15*t.Scale &&
          t.Scale>=.90 && t.Scale<=1.06 && t.Yaw>=0. && t.Yaw<360.)) return false;
    if (r.Mount==Seat::Canopy101)
    {
        const auto* m=std::get_if<Spruce::Plan>(&record);
        return m && Individuals::Compatible(*m,t) && r.CrownM==m->CrownM*t.Scale &&
               std::abs(r.HeightM-m->HeightM*t.Scale)<=1.e-9;
    }
    if (const auto* a=Birch::Find(t.Form))
    {
        const auto* m=std::get_if<Birch::Plan>(&record);
        return m && t.Id && r.Slot==0 && m->Form==t.Form && m->Id==t.Id && Birch::Valid(*m) &&
            r.Growth.Exposure>=0. && r.Growth.Exposure<=1. &&
            r.Growth.Maturity>=0. && r.Growth.Maturity<=1. &&
            m->Traits[0]==std::llround(1000.*t.Scale) && m->Traits[1]==std::llround(10.*t.Yaw)%3600 &&
            m->Traits[2]==std::llround(10000.*r.Growth.Exposure) &&
            m->Traits[3]==std::llround(10000.*r.Growth.Maturity) &&
            double(m->Traits[4])<=10000.*r.Grade+.5001 &&
            r.CrownM==a->CrownM*t.Scale && std::abs(r.HeightM-a->HeightM*t.Scale)<=1.e-9;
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
    Palette Set=Palette::Pair;
    bool Matches(const Ticket& k,std::size_t index,std::uint64_t id,std::uint64_t meshKey) const
    {
        if (k!=Key || !k.Valid() || Rows.size()!=Models.size() || index>=Rows.size() ||
            !meshKey || Rows[index].Tree.Id!=id || Serial(Models[index])!=meshKey) return false;
        return Required(Rows[index],Set) && Compatible(Rows[index],Models[index],Set);
    }
    std::optional<unsigned> Binding(std::size_t i) const
    {
        if (i>=Models.size() || i>=Rows.size() || !Matches(Key,i,Rows[i].Tree.Id,Serial(Models[i]))) return {};
        if (std::holds_alternative<Spruce::Plan>(Models[i])) return 0u;
        if (std::holds_alternative<Maple::Plan>(Models[i])) return 1u;
        if (std::holds_alternative<Birch::Plan>(Models[i])) return 2u;
        return {};
    }
    const Birch::Plan* BirchAt(std::size_t i) const
    {
        return Set==Palette::Trio && i<Models.size() ? std::get_if<Birch::Plan>(&Models[i]) : nullptr;
    }
    const Spruce::Plan* SpruceAt(std::size_t i) const
    {
        return i<Models.size() ? std::get_if<Spruce::Plan>(&Models[i]) : nullptr;
    }
};
namespace Preflight
{
template<class Source>
Record Describe(const Source& src,const Site& site,const Row& row,GrowthLight::Context& context,Palette set=Palette::Pair)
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
    else if (set==Palette::Trio && Birch::Find(t.Form))
    {
        if (const auto m=Birch::Resolve(*input)) return *m;
    }
    else if (const auto m=Maple::Resolve(*input)) return *m;
    return {};
}

struct Storage
{
    int X,Y;
    GrowthLight::Context Light;
    std::array<Record,MaxRows> Plans{};
    Palette Set;
    explicit Storage(int x,int y,Palette set=Palette::Pair):X(x),Y(y),Light(x,y),Set(set){}
    template<class Source>
    bool Observe(const Source& src,const Site& site,const Row& proposal,int i,int j)
    {
        // Whole-root contact can still change even a gentle offer to
        // A51. Keep() drops its unused plan and leaves a blank slot.
        const unsigned form=proposal.Tree.Form;
        if (site.Grade>.52 || (form!=101 && !Maple::Find(form) &&
            !(Set==Palette::Trio && Birch::Find(form)))) return true;
        const auto model=Describe(src,site,proposal,Light,Set);
        if (!Serial(model)) return false;
        const int u=i-X*Cells,v=j-Y*Cells;
        if (u>=0 && u<Cells && v>=0 && v<Cells) Plans[v*Cells+u]=model;
        return true;
    }
    bool Keep(const Row& row,unsigned cell,unsigned index)
    {
        if (cell>=MaxRows || index>cell) return false;
        if (!Required(row,Set))
        {
            if (Set==Palette::Trio && Birch::Find(row.Tree.Form)) return false;
            Plans[index]=std::monostate{};
        }
        else
        {
            if (!Compatible(row,Plans[cell],Set)) return false;
            if (index!=cell) Plans[index]=Plans[cell];
        }
        return true;
    }
};
}

// Bind once to every dependent layer, including event rights, art
// readers and ground herbs. Never borrow A31 or A30 vertical bands.
inline bool FullDisc(const Row& r,Palette set=Palette::Pair)
{
    return !Known(set) || r.Mount==Seat::Escarpment || Required(r,set);
}

// Same adult owner and conflict test. The new ticket must supersede the
// actual control, whether A31 or A55. Includes selected model revisions and
// the light revision. A missed dependency cannot downgrade a single row.
class Plan
{
    ForestTiles::Plan Base;
    std::optional<Preflight::Storage> Workset;
    bool Stop(){Base.Cancel();return false;}
public:
    bool Begin(const Ticket& k,const Ticket& control,int x,int y,Palette set=Palette::Pair)
    {
        Ticket expected=control;
        expected.Ecology=k.Ecology;
        if (!Known(set) || !control.Valid() || control.Ecology==k.Ecology || expected!=k || !Base.Begin(k,x,y)) return Stop();
        Workset.emplace(x,y,set);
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
        return Batch{k,TileX(),TileY(),*rows,std::span<const Record>(Workset->Plans.data(),rows->size()),Workset->Set};
    }
};
static_assert(sizeof(Plan)<=224*1024);

// Call once per owner before handing any models to native registration.
// Reuse the bounded light stencil throughout a copied batch. Later mesh
// handoffs also require Batch::Matches and registered transform checks.
template<class Source>
bool Verify(const Ticket& k,const Source& src,const Batch& batch,Palette expected=Palette::Pair)
{
    if (!Known(expected) || batch.Set!=expected) return false;
    if (batch.Key!=k || !src.Current(k) || !Inside(batch.X,batch.Y) ||
        batch.Rows.size()>MaxRows || batch.Rows.size()!=batch.Models.size()) return false;
    GrowthLight::Context light(batch.X,batch.Y);
    std::uint64_t prior=0;
    for (std::size_t i=0;i<batch.Rows.size();++i)
    {
        const auto& r=batch.Rows[i];
        const auto& t=r.Tree;
        if (!Compatible(r,batch.Models[i],expected) || t.Id<=prior ||
            !(std::floor(t.X/TileM)==batch.X && std::floor(t.Y/TileM)==batch.Y)) return false;
        if (t.Id!=Id(k.Seed,int(std::floor(t.X/Pitch)),int(std::floor(t.Y/Pitch)))) return false;
        prior=t.Id;
        if (!Required(r,expected)) continue;
        const auto s=src.Sample(t.X,t.Y);
        if (!s || !Detail::Valid(*s) || s->Z!=t.Z || s->Exposure!=r.Growth.Exposure ||
            Preflight::Describe(src,*s,r,light,expected)!=batch.Models[i]) return false;
    }
    return src.Current(k);
}
}
