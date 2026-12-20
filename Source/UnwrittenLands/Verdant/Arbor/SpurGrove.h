#pragma once
#include "BirchSkirt.h"
#include "RiverSpruce.h"
#include "../Biosphere/SurveyGrove.h"

// SurveySpur. One existing LL cell order, one caller-owned scratch mesh.
// No placement, new roster, engine types, component or alternate body.
// The roster owns BOTH arrays and its Certified reader until retirement.
namespace Verdant::Arbor::SpurGrove
{
namespace L=Living::MixedFrame;
namespace F=Verdant::Biosphere::ForestTiles;
namespace A=F::MixedModels;
namespace T=TreeModel;
namespace V=F::SurveyGrove;
enum class Art : unsigned { Reference=6301, History=6801, Full=6901, River=RiverSpruce::Revision };
static_assert(GrowthHistory::Revision==6801 && BirchSkirt::Revision==6901 &&
              A::TrioRevision==1 && L::Capacity==25 && V::Tiles==4 &&
              V::Ecology==0x6356534700030001ull && V::Version==0x53540201u);

// V3 signs the population once. The drawing revision is an additional
// dependency of every front, page and upload, never a replacement ticket.
struct Key
{
    F::Ticket Population;
    std::uint64_t Signature,Generation;
    Art Revision;
    bool operator==(const Key&) const=default;
};

template<class Gate>
std::optional<Key> Bind(const V::Window& area,const Gate& gate,Art art)
{
    if (art!=Art::Reference && art!=Art::History && art!=Art::Full && art!=Art::River) return {};
    const auto* r=area.Read(gate);
    if (!r || r->Key.Ecology!=V::Ecology || r->Key.Water!=V::StaticWater) return {};
    return Key{r->Key,r->Signature,r->Generation,art};
}

namespace Detail
{
inline std::optional<A::Output> Reject(T::Mesh& mesh)
{
    mesh.Id=mesh.Key=0;
    mesh.Lod=4;
    mesh.Vertices.clear();
    mesh.Indices.clear();
    return {};
}
template<class P>
inline bool Matches(const F::Row& row,const P& p)
{
    const auto& g=row.Growth;
    return p.Form==row.Tree.Form && p.Id==row.Tree.Id &&
        g.Maturity>=0. && g.Maturity<=1. && g.Exposure>=0. && g.Exposure<=1. &&
        p.Traits[3]==std::llround(g.Maturity*10000.) &&
        p.Traits[2]==std::llround(g.Exposure*10000.);
}
}

// Call in place of Reader().Emit in the dedicated Spur arm of Cell::Pack.
// Pass the unchanged gate of this worker call. No references escape.
template<class Gate>
std::optional<A::Output> Emit(const V::Window& area,const Gate& gate,const Key& key,const L::Roster& owner,
                              std::size_t i,unsigned lod,T::Mesh& mesh)
{
    const auto lost=[&](){ return Detail::Reject(mesh); };
    if (lod>=4 || Bind(area,gate,key.Revision)!=key) return lost();
    const auto& k=key.Population;
    const auto* reader=owner.Reader();
    if (!reader) return lost();
    const auto b=owner.Read();
    if (b.Key!=k || b.Set!=A::Palette::Trio) return lost();
    const auto* receipt=area.Read(gate);
    if (!receipt) return lost();
    const int dx=b.X-receipt->X,dy=b.Y-receipt->Y;
    if (dx<0 || dy<0 || dx>=2 || dy>=2 || area.Tile(gate,unsigned(2*dy+dx))!=&owner) return lost();
    const auto binding=b.Binding(i); // checks index, serial, mount, scale and full profile
    if (!binding || *binding>2) return lost();
    const auto& row=b.Rows[i];
    const auto& model=b.Models[i];
    const auto serial=A::Serial(model);
    if (!row.Solid || !A::FullDisc(row,b.Set) || !L::Species(row.Tree.Form,*binding)) return lost();
    if (key.Revision==Art::Reference)
    {
        if (auto result=reader->Emit(k,gate.Source(),i,lod,mesh)) return result;
        return lost();
    }
    bool ok=false;
    if (const auto* p=b.SpruceAt(i))
        ok=Detail::Matches(row,*p) && (key.Revision==Art::River && row.Bank ?
            RiverSpruce::Build(*p,gate.Land,row.Tree.X,row.Tree.Y,lod,mesh) :
            GrowthHistory::Build(*p,lod,mesh));
    else if (const auto* m=std::get_if<MapleModel::Plan>(&model))
        ok=Detail::Matches(row,*m) && GrowthHistory::Build(*m,lod,mesh);
    else if (const auto* birch=b.BirchAt(i))
        ok=Detail::Matches(row,*birch) && (key.Revision==Art::History ?
            GrowthHistory::Build(*birch,lod,mesh) :
            BirchSkirt::Build(*birch,lod,mesh,BirchSkirt::Revision));

    if (!ok || !b.Matches(k,i,mesh.Id,mesh.Key) || mesh.Lod!=lod ||
        mesh.Vertices.empty() || mesh.Vertices.size()>T::MaxVertices[lod] ||
        mesh.Indices.empty() || mesh.Indices.size()%3 || mesh.Indices.size()>T::MaxIndices[lod] ||
        !gate.Source().Current(k)) return lost();
    return A::Output{static_cast<A::Tissue>(*binding),double((serial>>32)&1023ull)/1024.};
}

// Pass only to detached Pack. No new solve, roster copy or render cache.
// Keep the window and gate alive for this call. Use the original surface
// (with Clear and Footprint) for registration, never this narrower view.
template<class Gate>
struct Packing
{
    const V::Window& Area;
    const Gate& Access;
    Key Stamp;
    bool Current(const F::Ticket& k) const
    {
        return k==Stamp.Population && Bind(Area,Access,Stamp.Revision)==Stamp;
    }
};

// One overload point in LL's Pack. Retain the original reader for other
// worlds. A bare SurveyGrove surface cannot select an implicit recipe.
template<class Source>
std::optional<A::Output> Section(const L::Roster& owner,const F::Ticket& k,const Source& src,
                                 std::size_t i,unsigned lod,T::Mesh& mesh)
{
    if (k.Ecology!=V::Ecology && owner.Reader()) return owner.Reader()->Emit(k,src,i,lod,mesh);
    return Detail::Reject(mesh);
}
template<class Gate>
std::optional<A::Output> Section(const L::Roster& owner,const F::Ticket& k,const Packing<Gate>& src,
                                 std::size_t i,unsigned lod,T::Mesh& mesh)
{
    if (k==src.Stamp.Population) return Emit(src.Area,src.Access,src.Stamp,owner,i,lod,mesh);
    return Detail::Reject(mesh);
}
}
