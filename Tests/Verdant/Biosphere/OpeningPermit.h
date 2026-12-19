#pragma once
#include "Verdant/Biosphere/Arrival.h"
#include "Verdant/Terra/UplandsStudy.h"

// Portable qualification only. Core owns permission, destination parsing,
// the stand lifetime and all registrations. Never read a menu preference
// or a saved transform to choose which physical receipt counts as valid.
namespace Verdant::Biosphere::Regional::OpeningReview
{
struct Expected
{
    ArrivalStamp Stamp;
    int Held,Groups,Trees,Physical,Herbs;
    std::array<int,31> Prefix;
};

// Exact original precise references. Keep a single entry per geography,
// never accept either of two incompatible receipts for the same world.
inline constexpr Expected Openings[]={
    {{UplandProducer,0x1d843395u,0xa9003f56c38e9b49ull,0xa013381e8894b023ull,0x01d4c212a12331f8ull},
        1715,5,55,48,1010,{0,0,0,0,0,946,1155,192,962,1303,25,117,73,646,471,872,2623,77,107,575,370,0,0,5,1200,11,9,10,65,67,67}},
    {{UplandProducer,0xbf9257bau,0xdc5f0f852d7265f8ull,0x867af61d24268f53ull,0xa8b6ce1995114ac7ull},
        1376,6,45,31,700,{0,0,0,0,0,463,506,138,536,795,7,135,70,772,480,1224,2971,65,51,648,430,0,0,6,1200,5,7,11,74,73,67}},
    {{UplandProducer,0x88e632a1u,0x3769caf02939f0a5ull,0x531aeebca7c613aaull,0xd47448c031f37e0eull},
        2034,6,70,62,934,{0,0,0,0,0,898,928,172,827,1101,19,116,60,726,507,1053,3263,122,35,865,516,0,0,11,1200,3,9,10,103,83,76}}
};

// A waymark identifies a recipe and terrain. Its actual live producer
// must still be checked after reconstruction, before resolving a batch.
inline const Expected* Lookup(const Coast::Field& f,int recipe,Key digest)
{
    if (!UplandOpening(f,UplandProducer,digest) ||
        !Terra::Valley::Uplands::Matches(f,recipe,UplandProducer,std::uint32_t(digest))) return nullptr;
    for (const auto& e:Openings) if (e.Stamp.Terrain==digest) return &e;
    return nullptr;
}

struct Permission
{
    Ticket Input{};
    Key Build{},Footprints{};
    bool SoloAuthority{},OriginalWindward{},CompleteUnmodifiedStock{};
    bool operator==(const Permission&) const=default;

    const Expected* Match(const Terra::Valley::World& w,const std::array<std::uint32_t,4>& worldId) const
    {
        const auto& t=Input;
        if (!Build || !Footprints || !SoloAuthority || !OriginalWindward || !CompleteUnmodifiedStock ||
            t.Rules!=Revision || t.TerrainRevision!=UplandProducer || t.Edits!=1 ||
            !Arbor::Pilot::CurrentGrant(t,w,worldId,1)) return nullptr;
        return Lookup(t.Tile.Field,t.Tile.Recipe,t.Terrain);
    }
};

// The input is the current FPilot::Resolve result. The opening proof
// supplements all live checks and is insufficient by itself.
template<class Stand>
inline const Expected* Inspect(const Permission& frozen,const Permission& now,
    const Terra::Valley::World& w,const std::array<std::uint32_t,4>& worldId,const PilotBatch* b,
    int held,const Stand& s,int firs,int rockA,int rockB)
{
    if (!b || frozen!=now || b->Input!=now.Input) return nullptr;
    const auto* e=now.Match(w,worldId);
    const auto* stock=UplandOpening(w.Field,w.Producer,w.Digest);
    if (!e || !stock || !stock->Matches(firs,rockA,rockB,s.Course.Num()) ||
        held!=e->Held || b->Physical!=e->Physical || int(b->Groups().size())!=e->Groups ||
        int(b->Trees().size())!=e->Trees || int(b->Plants().size())!=e->Herbs ||
        !Arbor::Pilot::ValidBatch(*b,Arbor::Pilot::EStandArea::Opening)) return nullptr;
    for (int i=0;i<31;++i) if (s.Plants[i].Num()!=e->Prefix[i]) return nullptr;
    for (const auto& h:b->HabitatMix) if (h.Revision!=1) return nullptr;
    const PilotProof proof(*b);
    const auto& stamp=e->Stamp;
    return stamp.Producer==w.Producer && proof.Ids==stamp.Ids && proof.Trunks==stamp.Trunks &&
        proof.Full==stamp.Full ? e : nullptr;
}
}
