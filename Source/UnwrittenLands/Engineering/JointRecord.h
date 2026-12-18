#pragma once

#include "Record.h"

namespace Ingenuity
{
// Durable identity only. A new installation gets a fresh inspection token.
// Left and Right are ordered along the mount's local +Y axis.
struct JointKey
{
    Identity World{}, Device{}, Left{}, Right{};
    std::uint32_t Digest=0, Recipe=0, Authored=0, BayHash=0;

    bool operator==(const JointKey&) const = default;
};

// v1, little endian. IGJ + version, four GUIDs, four metadata words,
// complete v2 device record, CRC-32/ISO-HDLC over all preceding bytes.
using JointPayload = std::array<std::uint8_t,224>;

namespace JointDetail
{
inline constexpr std::size_t DeviceAt=84, ChecksumAt=220;
static_assert(DeviceAt+Payload{}.size()==ChecksumAt && ChecksumAt+4==JointPayload{}.size());

inline bool Valid(const JointKey& K)
{
    const Identity Ids[]={K.World,K.Device,K.Left,K.Right};
    for (int I=0; I<4; ++I)
    {
        if (Ids[I]==Identity{}) return false;
        for (int J=0; J<I; ++J)
            if (Ids[I]==Ids[J]) return false;
    }
    // AIsland::AuthoredRevision is a positive int32. Checksums may be zero.
    return K.Authored>=1 && K.Authored<=0x7fffffffu;
}

inline void Put(JointPayload& Out, std::size_t At, std::uint32_t Word)
{
    for (int I=0; I<4; ++I) Out[At+I]=static_cast<std::uint8_t>(Word>>(8*I));
}

inline std::uint32_t Get(std::span<const std::uint8_t> In, std::size_t At)
{
    std::uint32_t Word=0;
    for (int I=0; I<4; ++I) Word|=std::uint32_t(In[At+I])<<(8*I);
    return Word;
}

inline std::uint32_t Checksum(std::span<const std::uint8_t> Body)
{
    std::uint32_t Crc=0xffffffffu;
    for (const std::uint8_t Byte : Body)
    {
        Crc^=Byte;
        for (int Bit=0; Bit<8; ++Bit) Crc=(Crc>>1)^((Crc&1u) ? 0xedb88320u : 0u);
    }
    return ~Crc;
}
}

inline bool EncodeJoint(const JointKey& Key, const Machine& State, JointPayload& Out)
{
    using namespace JointDetail;
    Payload Inner;
    if (!Valid(Key) || !Encode(State,Key.World,Key.Device,Inner)) return false;
    JointPayload Bytes{'I','G','J',1};
    std::size_t At=4;
    for (const Identity* Id : {&Key.World,&Key.Device,&Key.Left,&Key.Right})
        for (auto Word : *Id) { Put(Bytes,At,Word); At+=4; }
    for (auto Word : {Key.Digest,Key.Recipe,Key.Authored,Key.BayHash})
    {
        Put(Bytes,At,Word);
        At+=4;
    }
    std::copy(Inner.begin(),Inner.end(),Bytes.begin()+DeviceAt);
    Put(Bytes,ChecksumAt,Checksum(std::span(Bytes).first(ChecksumAt)));
    Out=Bytes;
    return true;
}

// Only decode a candidate. The host must match the recipe, authored revision,
// ordered supports and their local frame against the destination before binding.
inline bool DecodeJoint(std::span<const std::uint8_t> Bytes, Identity World, std::uint32_t Digest,
                        JointKey& Out, Machine& State)
{
    using namespace JointDetail;
    if (Bytes.size()!=JointPayload{}.size() || Bytes[0]!='I' || Bytes[1]!='G' ||
        Bytes[2]!='J' || Bytes[3]!=1 || Checksum(Bytes.first(ChecksumAt))!=Get(Bytes,ChecksumAt))
        return false;
    JointKey Key;
    std::size_t At=4;
    for (Identity* Id : {&Key.World,&Key.Device,&Key.Left,&Key.Right})
        for (auto& Word : *Id) { Word=Get(Bytes,At); At+=4; }
    for (auto* Word : {&Key.Digest,&Key.Recipe,&Key.Authored,&Key.BayHash})
    {
        *Word=Get(Bytes,At);
        At+=4;
    }
    Machine Candidate;
    if (Key.World!=World || Key.Digest!=Digest || !Valid(Key) ||
        !DecodeBytes(Bytes.subspan(DeviceAt,ChecksumAt-DeviceAt),Key.World,Key.Device,Candidate)) return false;
    Out=Key;
    State=Candidate;
    return true;
}
}
