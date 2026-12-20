#pragma once
#include "ProvinceModels.h"
#include "ForestPacking.h"
#include "../Arbor/MapleGeometry.h"

// Optional consumer of already accepted immutable batches. The owner must
// retain the rows AND plans for this entire lifetime. No storage or grant
// is published here. Generate a single requested LOD per worker call.
namespace Verdant::Biosphere::ForestTiles::MixedModels
{
enum class Tissue { Spruce, SugarMaple };
struct Output
{
    Tissue Material;
    double Phase; // per-tree wind and surface variation, fixed at all levels
};
class Certified
{
    Batch Bound;
    explicit Certified(const Batch& b):Bound(b){}
public:
    template<class Source>
    static std::optional<Certified> Bind(const Ticket& k,const Source& src,const Batch& b)
    {
        if (!Verify(k,src,b)) return {};
        return Certified(b);
    }
    template<class Source>
    std::optional<Output> Emit(const Ticket& k,const Source& src,std::size_t index,
                              unsigned level,Spruce::Mesh& out) const
    {
        const auto discard=[&]()
        {
            out.Id=out.Key=0;
            out.Vertices.clear();
            out.Indices.clear();
        };
        discard();
        if (level>=4 || k!=Bound.Key || !src.Current(k) || index>=Bound.Rows.size()) return {};
        const auto& model=Bound.Models[index];
        const auto id=Bound.Rows[index].Tree.Id,serial=Serial(model);
        if (!Bound.Matches(k,index,id,serial)) return {};
        bool emitted=false;
        Output offer{Tissue::Spruce,double((serial>>32)&1023ull)/1024.};
        if (const auto* spruce=std::get_if<Spruce::Plan>(&model))
            emitted=Spruce::Build(*spruce,level,out);
        else if (const auto* maple=std::get_if<Maple::Plan>(&model))
        {
            emitted=Maple::Build(*maple,level,out);
            offer.Material=Tissue::SugarMaple;
        }
        if (!emitted || !Bound.Matches(k,index,out.Id,out.Key) || out.Lod!=level ||
            out.Vertices.empty() || out.Indices.empty() || out.Indices.size()%3 ||
            out.Vertices.size()>Spruce::MaxVertices[level] || out.Indices.size()>Spruce::MaxIndices[level] ||
            !src.Current(k))
        {
            discard();
            return {};
        }
        return offer;
    }

    // Independent readback of actual registered geometry and capsule,
    // including the packed, yaw-rotated proxy offset and axis. Core keeps
    // the row hidden until its complete registration succeeds.
    template<class Source>
    bool RegisteredAt(const Ticket& k,const Source& src,std::size_t index,
        std::uint64_t meshKey,const Registered::Measurement& actual) const
    {
        return Bound.Matches(k,index,actual.Id,meshKey) &&
            Registered::Validate(k,src,Bound.Rows[index],actual) && src.Current(k);
    }
};
}
