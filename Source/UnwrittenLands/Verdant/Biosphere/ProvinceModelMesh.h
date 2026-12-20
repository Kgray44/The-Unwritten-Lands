#pragma once
#include "ProvinceModels.h"
#include "ForestPacking.h"
#include "../Arbor/MapleGeometry.h"
#include "../Arbor/BirchGeometry.h"

// Optional consumer of already accepted immutable batches. The owner must
// retain the rows AND plans for this entire lifetime. No storage or grant
// is published here. Generate a single requested LOD per worker call.
namespace Verdant::Biosphere::ForestTiles::MixedModels
{
enum class Tissue { Spruce=0, SugarMaple=1, Birch=2 };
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
    static std::optional<Certified> Bind(const Ticket& k,const Source& src,const Batch& b,
                                         Palette expected=Palette::Pair)
    {
        if (!Verify(k,src,b,expected)) return {};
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
        const auto serial=Serial(model);
        const auto binding=Bound.Binding(index);
        if (!binding) return {};
        bool emitted=false;
        Output offer{Tissue::Spruce,double((serial>>32)&1023ull)/1024.};
        if (const auto* spruce=std::get_if<Spruce::Plan>(&model))
            emitted=Spruce::Build(*spruce,level,out);
        else if (const auto* maple=std::get_if<Maple::Plan>(&model))
        {
            emitted=Maple::Build(*maple,level,out);
            offer.Material=Tissue::SugarMaple;
        }
        else if (const auto* birch=std::get_if<Birch::Plan>(&model))
        {
            emitted=Birch::Build(*birch,level,out);
            offer.Material=Tissue::Birch;
        }
        if (!emitted || unsigned(offer.Material)!=*binding || !Bound.Matches(k,index,out.Id,out.Key) || out.Lod!=level ||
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

    // One physical body, two measured render poses. A successful fit to
    // the original row still permits a small pivot displacement. Re-read
    // the complete contact, high-water and prior masks at both pivots.
    // The host retains both grip observations from the same section and
    // generation until this call returns. Neither is a proposed pose.
    template<class Source>
    bool RegisteredBoth(const Ticket& k,const Source& src,std::size_t index,
        std::uint64_t meshKey,const Registered::Measurement& actual,
        const Registered::Frame& packed) const
    {
        if (!actual.Body) return false;
        const auto& body=*actual.Body;
        // Same unit-axis assumption as the closed capsule walk sweep.
        if (!(body.RadiusM>0. && body.HeightM>=2.*body.RadiusM &&
              std::abs(Registered::Distance(body.Axis,{})-1.)<=1.e-6)) return false;
        if (!RegisteredAt(k,src,index,meshKey,actual)) return false;
        auto uploaded=actual;
        uploaded.Visual=packed;
        return RegisteredAt(k,src,index,meshKey,uploaded);
    }
};
}
