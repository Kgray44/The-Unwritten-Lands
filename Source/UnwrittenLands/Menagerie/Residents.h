#pragma once

#include "Wildlife/WildEcology.h"
#include "Quartermaster/QuartermasterRecords.h"

namespace Menagerie
{
using Word = std::uint32_t;
using Key = std::uint64_t;
using Byte = std::uint8_t;
using Guid = std::array<Word,4>;

template<class EngineGuid>
Guid FullId(const EngineGuid& Id) { return {Id.A,Id.B,Id.C,Id.D}; }

// Pin these against the loaded Waymark and the admitted mill. The site key
// belongs to Living Wilds. Neither the observer nor a mesh generates an ID.
struct Home
{
    Guid World{};
    Word Terrain{};
    Key Mill{};
    Word Site{};
    bool operator==(const Home&) const = default;
};

template<class Waymark>
Home ProjectHome(const Waymark& Mark,Key Mill,Word Site)
{
    return {FullId(Mark.WorldId),Mark.TerrainDigest,Mill,Site};
}

enum class Place : Byte { None, DoorSide, Hearth, Quiet };
struct Familiar
{
    Guid Player{}; // host-resolved Identity::FProfile::Player
    Key Visit{};   // most recent credited encounter, not a connection ID
    Byte Trust{};
    bool operator==(const Familiar&) const = default;
};

struct Individual
{
    Word Id{};
    Byte Confidence{},Playfulness{};
    Place Favorite{};
    std::array<Familiar,16> Friends{};
    bool operator==(const Individual&) const = default;

    int Knows(Guid Player) const
    {
        for (const auto& F : Friends)
            if (F.Player==Player) return F.Trust;
        return 0;
    }

    // The host supplies a monotone visit, stable across reconnects, seating
    // changes and stream boundaries. No interaction button grants progress.
    bool Remember(Guid Player,Key Visit)
    {
        if (Player==Guid{} || !Visit) return false;
        for (auto& F : Friends)
        {
            if (F.Player!=Player && F.Player!=Guid{}) continue;
            if (F.Visit>=Visit || F.Trust==4) return false;
            F={Player,Visit,Byte(F.Trust+1)};
            return true;
        }
        return false; // no eviction to accommodate a transient guest
    }
};

// Domestic extensions only. No caretaker, ownership mutation, clock catch-up,
// hunger, item grants or activation tickets in this record.
struct Residents
{
    Home At;
    std::array<Individual,2> Dogs;
    bool operator==(const Residents&) const = default;
};

inline bool Valid(const Residents& R)
{
    const auto& H=R.At;
    if (H.World==Guid{} || !H.Terrain || !H.Mill || !H.Site || R.Dogs[0].Id==R.Dogs[1].Id)
        return false;
    for (int I=0; I<2; ++I)
    {
        const auto& D=R.Dogs[I];
        if (!D.Id || D.Id!=Wilds::Member(H.Site,I) || D.Confidence>100 ||
            D.Playfulness>100 || D.Favorite>Place::Quiet) return false;
        for (std::size_t J=0; J<D.Friends.size(); ++J)
        {
            const auto& F=D.Friends[J];
            if (F.Player==Guid{})
            {
                if (F.Visit || F.Trust) return false;
                continue;
            }
            if (!F.Visit || !F.Trust || F.Trust>4) return false;
            for (std::size_t K=0; K<J; ++K)
                if (D.Friends[K].Player==Guid{} || D.Friends[K].Player==F.Player) return false;
        }
    }
    return true;
}

// For initial site admission only. Missing/corrupt records must never take
// this path on restore. These are tuning values for the two proxy subjects.
inline Residents FirstMeeting(Home H)
{
    return {H,{{{Wilds::Member(H.Site,0),82,84},{Wilds::Member(H.Site,1),26,48}}}};
}

// Bounded little-endian extension for the existing atomic world generation.
// Core owns integrity, publication and recovery. Never serialize native layout.
constexpr std::size_t RecordSize=4+16+4+8+4+2*(4+3+16*(16+8+1));
using Record=std::array<Byte,RecordSize>;
inline bool Encode(const Residents& R,Record& Out)
{
    if (!Valid(R)) return false;
    Quartermaster::RecordDetail::Writer<RecordSize> W;
    W.Put(0x31304e4d,4); // MN01
    for (Word V : R.At.World) W.Put(V,4);
    W.Put(R.At.Terrain,4); W.Put(R.At.Mill); W.Put(R.At.Site,4);
    for (const auto& D : R.Dogs)
    {
        W.Put(D.Id,4); W.Put(D.Confidence,1); W.Put(D.Playfulness,1); W.Put(Byte(D.Favorite),1);
        for (const auto& F : D.Friends)
        {
            for (Word V : F.Player) W.Put(V,4);
            W.Put(F.Visit); W.Put(F.Trust,1);
        }
    }
    if (!W.Valid || W.At!=RecordSize) return false;
    Out=W.Finish();
    return true;
}

inline bool Decode(std::span<const Byte> Data,Home Expected,Residents& Out)
{
    if (Data.size()!=RecordSize) return false;
    Quartermaster::RecordDetail::Reader R{Data};
    if (R.Get(4)!=0x31304e4d) return false;
    Residents Next{};
    for (auto& V : Next.At.World) V=Word(R.Get(4));
    Next.At.Terrain=Word(R.Get(4)); Next.At.Mill=R.Get(); Next.At.Site=Word(R.Get(4));
    if (Next.At!=Expected) return false;
    for (auto& D : Next.Dogs)
    {
        D.Id=Word(R.Get(4)); D.Confidence=Byte(R.Get(1)); D.Playfulness=Byte(R.Get(1));
        D.Favorite=Place(R.Get(1));
        for (auto& F : D.Friends)
        {
            for (auto& V : F.Player) V=Word(R.Get(4));
            F.Visit=R.Get(); F.Trust=Byte(R.Get(1));
        }
    }
    if (!R.Finish() || !Valid(Next)) return false;
    Out=Next;
    return true;
}
}
