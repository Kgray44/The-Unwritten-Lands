#pragma once
#include "ForestSurface.h"
#include "../Arbor/TreeModel.h"

// A55, new province only. Arbor is the sole morphology and mesh provider.
// Keep the existing contest, tile rows, supports, terrain and body owner.
namespace Verdant::Biosphere::ForestTiles::Individuals
{
namespace Model=Verdant::Arbor::TreeModel;
using Record=std::optional<Model::Plan>;
inline constexpr unsigned Revision=1;

// Reject a future expansion of the model at compile time. All lengths
// below are multiplied by the existing uniform scale exactly once.
static_assert(Model::Revision==55 && Model::Plan::ExistingProxy &&
    Model::Plan::TrunkRadiusM==Hill::Spire.TrunkRadiusM && Model::Plan::TrunkHeightM==Hill::Spire.TrunkHeightM &&
    Model::Plan::ProxyX==.04 && Model::Plan::ProxyY==-.02 && Model::Plan::ProxyZ==1.99 &&
    Model::Plan::RootM==Hill::Spire.RootM && Model::Plan::MaxGrade==Hill::Spire.MaxGrade &&
    Model::Plan::ReliefM==Hill::Spire.ReliefM && Model::Plan::CrownM==Hill::Spire.CrownM &&
    Model::Plan::ClearanceM==Hill::Spire.ClearanceM && Model::Plan::HeightM==11.24 &&
    Model::Plan::DepthM==.85 && Art::CanopyMaxCm[2]==1124 && Art::CanopyMinCm[2]==-85);
inline bool Compatible(const Model::Plan& m,const Wildwood::Stem& t)
{
    return Model::Valid(m) && m.Id==t.Id && t.Form==101 &&
        t.Scale>=Hill::Spire.MinScale && t.Scale<=Hill::Spire.MaxScale &&
        t.Yaw>=0. && t.Yaw<360. && m.Traits[0]==std::llround(t.Scale*1000.) &&
        m.Traits[1]==std::llround(t.Yaw*10.)%3600;
}

struct Batch
{
    Ticket Key;
    int X,Y;
    std::span<const Row> Rows;
    std::span<const Record> Models;

    // Compare the geometry receipt to the matching ordered grant, not a
    // nearby stem or an index into a mesh pool. The host retains both spans
    // by copying their contents together before releasing the work item.
    bool Matches(const Ticket& k,std::size_t index,std::uint64_t id,std::uint64_t modelKey) const
    {
        if (k!=Key || !k.Valid() || Rows.size()!=Models.size() || index>=Rows.size()) return false;
        const auto& r=Rows[index];
        if (r.Tree.Id!=id || r.Mount!=Seat::Canopy101 || !Models[index]) return false;
        return Models[index]->Key==modelKey && Compatible(*Models[index],r.Tree);
    }
};

namespace Preflight
{
template<class Source>
std::optional<Model::Input> Measure(const Source& src,const Site& site,const Row& row)
{
    const auto& t=row.Tree;
    const auto face=src.Land.Face(t.X,t.Y);
    if (!face || (face->Step!=1 && face->Step!=-1) ||
        !(std::abs(face->Height(t.X,t.Y)-t.Z)<=.0001)) return {};
    const double east=face->Step*(face->B-face->A),north=face->Step*(face->C-face->A);
    if (!(std::abs(std::hypot(east,north)-site.Grade)<=1.e-8)) return {};
    // Gap and prevailing lee are neutral until a signed provider exists.
    // Winners, tile order, view and live weather cannot affect this input.
    const Model::Input input{t.Id,t.Form,t.Scale,t.Yaw,row.Growth.Exposure,row.Growth.Maturity,
        site.Grade,site.Solar,site.Enclosure,site.Moisture,0.,0.,0.,0.,east,north};
    return input;
}
template<class Source>
Record Describe(const Source& src,const Site& site,const Row& row)
{
    const auto input=Measure(src,site,row);
    if (!input) return {};
    return Model::Resolve(*input);
}

struct Storage
{
    int X{},Y{};
    std::array<Record,MaxRows> Plans{};

    template<class Source>
    bool Observe(const Source& src,const Site& site,const Row& proposal,int i,int j)
    {
        // Pivot grades over the limit can only be tried by Escarpment.
        // A gentle pivot can still fail full-disc grade or switch to A51.
        if (proposal.Tree.Form!=101 || site.Grade>Hill::Spire.MaxGrade) return true;
        auto model=Describe(src,site,proposal);
        if (!model || !Compatible(*model,proposal.Tree)) return false;
        const int u=i-X*Cells,v=j-Y*Cells;
        if (u>=0 && u<Cells && v>=0 && v<Cells) Plans[v*Cells+u]=*model;
        return true;
    }
    bool Keep(const Row& row,unsigned cell,unsigned index)
    {
        // The existing decision pass visits owned cells in increasing
        // order. Compact in place, never overwrite an unvisited proposal.
        if (cell>=MaxRows || index>cell) return false;
        if (row.Mount!=Seat::Canopy101)
        {
            Plans[index].reset();
            return true;
        }
        const auto& m=Plans[cell];
        const auto& t=row.Tree;
        if (!m || !Compatible(*m,t) || !row.Solid ||
            !(row.Grade>=0. && row.Grade<=m->MaxGrade) ||
            row.RootM!=m->RootM*t.Scale || row.CrownM!=m->CrownM*t.Scale ||
            std::abs(row.HeightM-m->HeightM*t.Scale)>1.e-9) return false;
        if (index!=cell) Plans[index]=*m;
        return true;
    }
};
}

class Plan
{
    ForestTiles::Plan Base;
    Preflight::Storage Workset;
    bool Stop(){Base.Cancel();return false;}
public:
    // The current claims must already be bound to the new key. Never
    // mutate an existing world or fabricate a second occupancy provider.
    bool Begin(const Ticket& key,const Ticket& control,int x,int y)
    {
        Ticket expected=control;
        expected.Ecology=key.Ecology;
        if (!control.Valid() || key!=expected || key.Ecology==control.Ecology ||
            !Base.Begin(key,x,y)) return Stop();
        Workset.X=x;Workset.Y=y;
        return true;
    }
    bool Ready() const {return Base.Ready();}
    unsigned Work() const {return Base.Work();}
    const Counts& Stats() const {return Base.Stats();}
    int TileX() const {return Base.TileX();}
    int TileY() const {return Base.TileY();}
    void Cancel(){Base.Cancel();}
    template<class Source>
    bool Step(const Ticket& key,const Source& src,unsigned budget)
    {
        return Base.Advance(key,src,budget,&Workset);
    }
    std::optional<Batch> Resolve(const Ticket& key) const
    {
        const auto rows=Base.Resolve(key);
        if (!rows) return {};
        return Batch{key,TileX(),TileY(),*rows,std::span<const Record>(Workset.Plans.data(),rows->size())};
    }
};
static_assert(sizeof(Plan)<=224*1024);

// For a copied batch, compare the full recorded plan with a fresh Arbor
// resolution from the same immutable source before mesh registration.
// A mesh key alone cannot prove that it belongs at this growth site.
template<class Source>
bool Verify(const Ticket& key,const Source& src,const Batch& batch,std::size_t index,
            std::uint64_t meshId,std::uint64_t meshKey)
{
    if (!batch.Matches(key,index,meshId,meshKey) || !src.Current(key) || !Inside(batch.X,batch.Y)) return false;
    const auto& r=batch.Rows[index];
    const auto& t=r.Tree;
    if (!(std::floor(t.X/TileM)==batch.X && std::floor(t.Y/TileM)==batch.Y &&
          r.Solid && r.Grade>=0. && r.Grade<=Model::Plan::MaxGrade &&
          r.RootM==Model::Plan::RootM*t.Scale && r.CrownM==Model::Plan::CrownM*t.Scale &&
          std::abs(r.HeightM-Model::Plan::HeightM*t.Scale)<=1.e-9)) return false;
    const int i=int(std::floor(t.X/Pitch)),j=int(std::floor(t.Y/Pitch));
    if (t.Id!=Id(key.Seed,i,j)) return false;
    const auto site=src.Sample(t.X,t.Y);
    if (!site || !Detail::Valid(*site) || site->Z!=t.Z || site->Exposure!=r.Growth.Exposure) return false;
    return Preflight::Describe(src,*site,r)==batch.Models[index] && src.Current(key);
}
}
