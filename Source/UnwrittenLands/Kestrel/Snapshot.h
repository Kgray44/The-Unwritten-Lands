#pragma once
#include "MovementBoundary.h"
#include <bit>
#include <span>
#include <limits>
namespace Kestrel
{
// Fixed wire fields for the existing movement owner: do not copy compiler
// padding or native pointer state. Owner serialization uses little-endian
// words; checksum is accidental-corruption detection, not authentication.
static_assert(sizeof(double)==8&&std::numeric_limits<double>::is_iec559);
using SnapshotPacket=std::array<std::uint64_t,16>;
inline std::uint64_t SnapshotChecksum(std::span<const std::uint64_t> Data)
{
    std::uint64_t H=14695981039346656037ull;
    for(auto V:Data)for(unsigned I=0;I<8;++I){H^=(V>>(8*I))&255;H*=1099511628211ull;}
    return H;
}
inline SnapshotPacket EncodeSnapshot(const MovementState& S,std::uint64_t WeatherRevision)
{
    if(!ValidSession(S.Equipment)||!ValidAttitude(S.Wing)||!WeatherRevision||!std::isfinite(S.NextSeconds)||
       S.NextSeconds<0||S.NextSeconds>1e9||(!S.LastFrame&&S.NextSeconds!=0))return {};
    const auto& E=S.Equipment;const auto Bits=[](double D){return std::bit_cast<std::uint64_t>(D);};
    SnapshotPacket P{0x3153544b,E.World,E.RigId,E.RigRevision,WeatherRevision,static_cast<std::uint64_t>(E.Mode),
        Bits(E.Open),E.Last.Sequence,static_cast<std::uint64_t>(E.Last.Action),static_cast<std::uint64_t>(E.LastResult),
        Bits(S.Wing.Yaw),Bits(S.Wing.Pitch),Bits(S.Wing.Bank),S.LastFrame,Bits(S.NextSeconds),0};
    P.back()=SnapshotChecksum({P.data(),P.size()-1});return P;
}
inline bool DecodeSnapshot(const SnapshotPacket& P,std::uint64_t World,std::uint64_t RigId,std::uint64_t RigRevision,
    std::uint64_t WeatherRevision,MovementState& Out)
{
    if(!World||!RigId||!RigRevision||!WeatherRevision||P[0]!=0x3153544b||
       P[1]!=World||P[2]!=RigId||P[3]!=RigRevision||P[4]!=WeatherRevision||
       P[5]>static_cast<unsigned>(Phase::Folding)||P[8]>static_cast<unsigned>(Command::Fold)||
       P[9]>static_cast<unsigned>(IntentResult::Invalid)||P.back()!=SnapshotChecksum({P.data(),P.size()-1}))return false;
    const auto D=[](std::uint64_t X){return std::bit_cast<double>(X);};
    MovementState S;
    auto& E=S.Equipment;E.World=World;E.RigId=RigId;E.RigRevision=RigRevision;
    E.Mode=static_cast<Phase>(P[5]);E.Open=D(P[6]);
    if(P[7])E.Last={World,RigId,RigRevision,P[7],static_cast<Command>(P[8])};
    else if(P[8])return false;
    E.LastResult=static_cast<IntentResult>(P[9]);
    S.Wing={D(P[10]),D(P[11]),D(P[12])};S.LastFrame=P[13];S.NextSeconds=D(P[14]);
    if(!ValidSession(E)||!ValidAttitude(S.Wing)||!std::isfinite(S.NextSeconds)||S.NextSeconds<0||
       S.NextSeconds>1e9||(!S.LastFrame&&S.NextSeconds!=0))return false;
    Out=S;return true;
}
}
