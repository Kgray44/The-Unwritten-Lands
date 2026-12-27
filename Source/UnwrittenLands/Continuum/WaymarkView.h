#pragma once

#include "../Homestead/HomePhysics.h"
#include "../Verdant/Journey.h"
#include <bit>
#include <span>
#include <string>
#include <vector>

namespace Continuum
{
using Byte = std::uint8_t;
using Word = std::uint32_t;
using Key = std::uint64_t;
using Guid = std::array<Word,4>;
using Bytes = std::span<const Byte>;
using Buffer = std::vector<Byte>;

enum class Result { Ready, Replay, Stale, Denied, Conflict, Damaged, DifferentWorld, Future, MissingContent, Full };

inline const char* Explain(Result Reason)
{
    switch (Reason)
    {
    case Result::Future: return "This save needs a newer version. Open it there or choose an earlier save. The original is safe.";
    case Result::DifferentWorld: return "This is a different island or terrain revision. Return to the matching world.";
    case Result::Damaged: return "This save is damaged. Try the previous complete save. Both copies have been kept.";
    case Result::MissingContent: return "Required parts are unavailable. Restore them before continuing. The save is unchanged.";
    case Result::Full: return "The save could not be completed. Free space and try again. The previous save is safe.";
    case Result::Stale: case Result::Conflict: return "The bay or supplies changed. Check them again before fitting the beam.";
    case Result::Denied: return "The host could not confirm access to this repair.";
    case Result::Replay: return "The beam is already in place.";
    default: return "Ready";
    }
}

// Only damage detection. The trusted host supplies the expected identity and controls admission.
inline Word Checksum(Bytes Data)
{
    Word C = ~Word{};
    for (Byte B : Data)
    {
        C ^= B;
        for (int I=0; I<8; ++I) C = (C>>1) ^ ((C&1) ? 0xedb88320u : 0u);
    }
    return ~C;
}

struct Reader
{
    Bytes Left;
    bool Good = true;
    Bytes Take(std::size_t N)
    {
        if (N>Left.size()) { Good=false; return {}; }
        auto Part=Left.first(N);
        Left=Left.subspan(N);
        return Part;
    }
    Key Get(unsigned Width=8)
    {
        Key Value=0;
        unsigned Shift=0;
        for (Byte B : Take(Width)) { Value |= Key(B)<<Shift; Shift+=8; }
        return Value;
    }
    Word U32() { return static_cast<Word>(Get(4)); }
    Guid Id() { return {U32(),U32(),U32(),U32()}; }
    bool End() const { return Good && Left.empty(); }
};

struct Writer
{
    Buffer Data;
    void Put(Key Value,unsigned Width=8)
    {
        for (unsigned I=0; I<Width; ++I) Data.push_back(static_cast<Byte>(Value>>(8*I)));
    }
    void Id(Guid Value) { for (Word V : Value) Put(V,4); }
    void Add(Bytes Block) { Data.insert(Data.end(),Block.begin(),Block.end()); }
};

// Project the already deserialized UWaymark. Map is Core's canonical region name.
// Never mint a world key from the seed or truncate an FGuid into a stock ID.
struct Identity
{
    Guid World{};
    std::string Region;
    std::int32_t Schema=0, Authored=0, Seed=0, Version=0, Forest=0, Bank=0;
    float Radius=0, Relief=0;
    Word Terrain=0;
    bool operator==(const Identity&) const = default;
};

struct Mark
{
    Identity Land;
    Buffer Homes;
};

template<class Waymark>
Mark Project(const Waymark& Source,const std::string& Map)
{
    const auto& G=Source.WorldId;
    const auto& R=Source.Recipe;
    Mark View{{{G.A,G.B,G.C,G.D},Map,Source.Schema,Source.AuthoredRevision,R.Seed,R.Version,
               R.ForestVersion,R.BankEdition,R.Radius,R.Relief,Source.TerrainDigest},{}};
    for (Byte B : Source.HomeData) View.Homes.push_back(B);
    return View;
}

inline Result CheckLand(const Identity& Land,const Identity& Expected)
{
    if (Land.Schema>4 || Land.Version>Terra::Valley::Recipe) return Result::Future;
    if (Land.World==Guid{} || Land.Region.empty() || Land.Authored<1 || Land.Version<1 ||
        !(Land.Radius>=256 && Land.Radius<=1024 && Land.Relief>=10 && Land.Relief<=150) ||
        !Verdant::CoveSelection::ForestMark(Land.Schema,Land.Forest,Land.Version,Land.Seed,Land.Terrain,Land.Bank))
        return Result::Damaged;
    // Core resolves legacy zero-digest arrivals and verifies the actual terrain before use.
    if (Land!=Expected || !Land.Terrain) return Result::DifferentWorld;
    return Result::Ready;
}

struct Piece
{
    Guid Id{},Builder{},Base{};
    std::array<double,3> At{};
    Byte Kind=0,Turn=0,Socket=0,Active=0,Finish=0;
    bool operator==(const Piece&) const = default;
};

// Read the existing HomeSave v1 projection only. Fit, support, permissions,
// occupancy, collision and activation remain with UHomestead and Core.
inline Result ReadHomes(const Mark& Source,std::vector<Piece>& Out)
{
    const Bytes Data=Source.Homes;
    if (Data.empty()) { Out.clear(); return Result::Ready; }
    if (Data.size()<25 || Data.size()>8192) return Result::Damaged;
    Reader R{Data};
    if (R.U32()!=0x01014d48u) return Result::Future;
    if (R.Id()!=Source.Land.World) return Result::DifferentWorld;
    const int Count=static_cast<int>(R.Get(1));
    if (!HomePhysics::ValidLength(Count,static_cast<int>(Data.size()))) return Result::Damaged;
    std::vector<Piece> Next;
    for (int I=0; I<Count; ++I)
    {
        Piece P;
        P.Id=R.Id(); P.Builder=R.Id(); P.Base=R.Id();
        for (double& X : P.At)
        {
            X=std::bit_cast<double>(R.Get());
            if (!std::isfinite(X) || std::abs(X)>110000.) return Result::Damaged;
        }
        P.Kind=Byte(R.Get(1)); P.Turn=Byte(R.Get(1)); P.Socket=Byte(R.Get(1));
        P.Active=Byte(R.Get(1)); P.Finish=Byte(R.Get(1));
        if (P.Kind>=27) return Result::MissingContent;
        if (P.Id==Guid{} || P.Builder==Guid{} || P.Turn>=24 || P.Socket>=4 || P.Active>1 || P.Finish>2 ||
            std::any_of(Next.begin(),Next.end(),[&](const Piece& Q){ return Q.Id==P.Id; })) return Result::Damaged;
        Next.push_back(P);
    }
    if (R.U32()!=Checksum(Data.first(Data.size()-4)) || !R.End()) return Result::Damaged;
    Out=std::move(Next);
    return Result::Ready;
}
}
