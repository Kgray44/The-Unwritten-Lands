#pragma once

#include "Machine.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <limits>
#include <span>

namespace Ingenuity
{
using Identity = std::array<std::uint32_t,4>; // FGuid A,B,C,D in that order
using Payload = std::array<std::uint8_t,136>;

// Fixed v2 record, v3 for the board/controls, v4 for extended loads.
// All integers and binary64 values are little-endian.
// DecodeBytes checks length for variable-sized containers. World saves,
// anchors and migration stay with the host.
namespace RecordDetail
{
static_assert(std::numeric_limits<double>::is_iec559 && sizeof(double)==8);
static_assert(DefinitionVersion==1, "Review fixture save compatibility before changing the recipe");
inline constexpr std::size_t ChecksumAt=132;

// CRC-32/ISO-HDLC detects accidental damage. It cannot authenticate a sender.
inline std::uint32_t Checksum(const Payload& Bytes)
{
    std::uint32_t Crc=0xffffffffu;
    for (std::size_t I=0; I<ChecksumAt; ++I)
    {
        Crc^=Bytes[I];
        for (int Bit=0; Bit<8; ++Bit) Crc=(Crc>>1)^((Crc&1u) ? 0xedb88320u : 0u);
    }
    return ~Crc;
}

template<class UInt>
inline void Put(Payload& Bytes, std::size_t At, UInt Value)
{
    for (std::size_t I=0; I<sizeof(UInt); ++I)
        Bytes[At+I]=static_cast<std::uint8_t>(Value>>(8*I));
}

template<class UInt>
inline UInt Get(const Payload& Bytes, std::size_t At)
{
    UInt Value=0;
    for (std::size_t I=0; I<sizeof(UInt); ++I)
        Value|=UInt(Bytes[At+I])<<(8*I);
    return Value;
}

template<class State>
inline auto Scalars(State& M)
{
    return std::array{&M.Tanks.UpperM3,&M.Tanks.LowerM3,&M.Cell.StoredJ,&M.Speed,&M.Angle,
                      &M.Height,&M.LostJ,&M.LightJ,&M.WindJ,&M.Debt,&M.Tool.Angle};
}
}

inline bool Encode(const Machine& M, Identity World, Identity Structure, Payload& Out)
{
    using namespace RecordDetail;
    if (World==Identity{} || Structure==Identity{} || !M.Valid() || M.Settling()) return false;
    Payload Bytes{'I','G','E','N',2,DefinitionVersion};
    for (std::size_t I=0; I<4; ++I)
    {
        Put(Bytes,6+4*I,World[I]);
        Put(Bytes,22+4*I,Structure[I]);
    }
    Bytes[38]=static_cast<std::uint8_t>(M.Parts);
    Bytes[39]=static_cast<std::uint8_t>(M.Gate);
    Bytes[40]=static_cast<std::uint8_t>(M.Ratio);
    Bytes[41]=static_cast<std::uint8_t>(M.Mode);
    Bytes[42]=static_cast<std::uint8_t>(M.Wind);
    Bytes[43]=std::uint8_t(unsigned(M.Circuit) | (M.Unloaded ? 8u : 0u) | (M.FloatStop ? 16u : 0u));
    // Version 5 retains the exact footprint at a settled control position.
    // A live motor or moving switch requires the full session checkpoint.
    if (M.Motion.Enabled) Bytes[4]=5;
    else if (M.Mode>Saw) Bytes[4]=4;
    else if (Bytes[43]) Bytes[4]=3;
    const auto Fields=Scalars(M);
    static_assert(44+std::tuple_size_v<decltype(Fields)>*8==ChecksumAt);
    for (std::size_t I=0; I<Fields.size(); ++I)
        Put(Bytes,44+8*I,std::bit_cast<std::uint64_t>(*Fields[I]));
    Put(Bytes,ChecksumAt,Checksum(Bytes));
    Out=Bytes;
    return true;
}

inline bool Decode(const Payload& Bytes, Identity World, Identity Structure, Machine& Out)
{
    using namespace RecordDetail;
    if (World==Identity{} || Structure==Identity{} ||
        Bytes[0]!='I' || Bytes[1]!='G' || Bytes[2]!='E' || Bytes[3]!='N' ||
        (Bytes[4]!=5 && Bytes[4]!=(Bytes[41]>Saw ? 4 : Bytes[43]==0 ? 2 : 3)) ||
        Bytes[5]!=DefinitionVersion || Bytes[42]>1 || Bytes[43]>=32 ||
        Checksum(Bytes)!=Get<std::uint32_t>(Bytes,ChecksumAt)) return false;
    for (std::size_t I=0; I<4; ++I)
        if (Get<std::uint32_t>(Bytes,6+4*I)!=World[I] ||
            Get<std::uint32_t>(Bytes,22+4*I)!=Structure[I]) return false;

    Machine M{};
    M.Parts=Bytes[38];
    M.Gate=Bytes[39];
    M.Ratio=Bytes[40];
    M.Mode=Bytes[41];
    M.Wind=Bytes[42]!=0;
    M.Circuit=Wiring(Bytes[43]&7);
    M.Unloaded=(Bytes[43]&8)!=0;
    M.FloatStop=(Bytes[43]&16)!=0;
    M.Motion.Enabled=Bytes[4]==5;
    M.Motion.Gate.At=M.Gate*.25;
    M.Motion.Selector.At=int(M.Circuit);
    M.Motion.Coupler.At=M.Unloaded ? 1. : 0.;
    const auto Fields=Scalars(M);
    for (std::size_t I=0; I<Fields.size(); ++I)
        *Fields[I]=std::bit_cast<double>(Get<std::uint64_t>(Bytes,44+8*I));
    if (!M.Valid()) return false;
    Out=M;
    return true;
}

inline bool DecodeBytes(std::span<const std::uint8_t> Bytes, Identity World, Identity Structure, Machine& Out)
{
    Payload Record;
    if (Bytes.size()!=Record.size()) return false;
    std::copy(Bytes.begin(),Bytes.end(),Record.begin());
    return Decode(Record,World,Structure,Out);
}
}
