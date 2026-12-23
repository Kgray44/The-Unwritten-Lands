#pragma once

#include "CargoJourney.h"
#include "SupplyOrder.h"
#include <span>

namespace Quartermaster
{
// Optional records inside the Core world transaction, not independent saves.
// Fixed bounded little-endian formats. All decoders build a temporary and
// publish only after structural/world validation. Outer save owns integrity,
// authentication, migration, atomic writes and cross-record consistency.
namespace RecordDetail
{
template<std::size_t N> struct Writer
{
    std::array<std::uint8_t,N> Bytes{};
    std::size_t At=0;
    bool Valid=true;
    void Put(std::uint64_t V,unsigned Count=8)
    {
        if(Count>8 || Count>N-At){Valid=false;return;}
        for(unsigned I=0;I<Count;++I)Bytes[At++]=static_cast<std::uint8_t>(V>>(I*8));
    }
    std::array<std::uint8_t,N> Finish() const {return Valid?Bytes:std::array<std::uint8_t,N>{};}
};
struct Reader
{
    std::span<const std::uint8_t> Bytes;
    std::size_t At=0;
    bool Valid=true;
    std::uint64_t Get(unsigned Count=8)
    {
        if(Count>8||Count>Bytes.size()-At){Valid=false;return 0;}
        std::uint64_t V=0;
        for(unsigned I=0;I<Count;++I)V|=std::uint64_t(Bytes[At++])<<(8*I);
        return V;
    }
    template<class T> T Nonnegative()
    {
        const auto V=Get();
        if(V>static_cast<std::uint64_t>(std::numeric_limits<T>::max())) {Valid=false;return 0;}
        return static_cast<T>(V);
    }
    bool Bit()
    {
        const auto B=Get(1);
        if(B>1)Valid=false;
        return B==1;
    }
    bool Finish() const
    {
        if(!Valid)return false;
        for(std::size_t I=At;I<Bytes.size();++I)if(Bytes[I])return false;
        return true;
    }
};
template<class W> void PutExtents(W& Bytes,const Extents& E)
{
    for(auto V:E)Bytes.Put(static_cast<std::uint64_t>(V));
}
inline Extents GetExtents(Reader& Bytes)
{
    Extents Out{};
    for(auto& V:Out)V=Bytes.Nonnegative<std::int32_t>();
    return Out;
}
template<class W> void PutNode(W& B,const PackNode& N)
{
    B.Put(N.Id);B.Put(N.Parent);B.Put(static_cast<std::uint64_t>(N.Shell.MassGrams));
    B.Put(static_cast<std::uint64_t>(N.Shell.VolumeCm3));PutExtents(B,N.Shell.EnvelopeMm);
    B.Put(static_cast<std::uint64_t>(N.Limits.MassGrams));B.Put(static_cast<std::uint64_t>(N.Limits.VolumeCm3));
    PutExtents(B,N.Limits.OpeningMm);PutExtents(B,N.Limits.BayMm);
    B.Put(N.Container,1);B.Put(N.Pinned,1);B.Put(N.Sealed,1);
}
inline PackNode GetNode(Reader& B)
{
    PackNode N;
    N.Id=B.Get();N.Parent=B.Get();N.Shell.MassGrams=B.Nonnegative<std::int64_t>();
    N.Shell.VolumeCm3=B.Nonnegative<std::int64_t>();N.Shell.EnvelopeMm=GetExtents(B);
    N.Limits.MassGrams=B.Nonnegative<std::int64_t>();N.Limits.VolumeCm3=B.Nonnegative<std::int64_t>();
    N.Limits.OpeningMm=GetExtents(B);N.Limits.BayMm=GetExtents(B);
    N.Container=B.Bit();N.Pinned=B.Bit();N.Sealed=B.Bit();
    return N;
}
constexpr std::size_t NodeBytes=15*8+3;
}
constexpr std::size_t PackGraphRecordSize=4+3*8+MaxPackNodes*RecordDetail::NodeBytes;
using PackGraphRecord=std::array<std::uint8_t,PackGraphRecordSize>;
inline PackGraphRecord EncodePackGraph(const PackGraph& G)
{
    if(ValidateGraph(G)!=PackResult::Ready)return {};
    RecordDetail::Writer<PackGraphRecordSize> B;
    B.Put(0x31475051,4); // QPG1
    B.Put(G.World);B.Put(G.Revision);B.Put(G.Count);
    for(std::size_t I=0;I<G.Count;++I)RecordDetail::PutNode(B,G.Nodes[I]);
    return B.Finish();
}
inline bool DecodePackGraph(std::span<const std::uint8_t> Bytes,std::uint64_t World,PackGraph& Out)
{
    if(Bytes.size()!=PackGraphRecordSize || !World)return false;
    RecordDetail::Reader B{Bytes};
    if(B.Get(4)!=0x31475051 || B.Get()!=World)return false;
    PackGraph G;
    G.World=World;G.Revision=B.Get();
    const auto Count=B.Get();
    if(Count>MaxPackNodes)return false;
    G.Count=static_cast<std::size_t>(Count);
    for(std::size_t I=0;I<G.Count;++I)G.Nodes[I]=RecordDetail::GetNode(B);
    if(!B.Finish()||ValidateGraph(G)!=PackResult::Ready)return false;
    Out=G;return true;
}
constexpr std::size_t CargoRecordSize=4+7*8+1+5*8+1+8+MaxPackNodes*RecordDetail::NodeBytes;
using CargoRecord=std::array<std::uint8_t,CargoRecordSize>;
inline CargoRecord EncodeCargoJourney(const CargoJourney& J,const PackGraph& G)
{
    if(!ValidCargo(J,G))return {};
    RecordDetail::Writer<CargoRecordSize> B;
    B.Put(0x314a4351,4); // QCJ1
    B.Put(J.World);B.Put(J.Id);B.Put(J.Revision);B.Put(J.Item);B.Put(J.Source);B.Put(J.Rig);B.Put(J.Destination);
    B.Put(static_cast<unsigned>(J.Phase),1);
    const auto& L=J.Last;
    B.Put(L.World);B.Put(L.Journey);B.Put(L.Sequence);B.Put(L.Revision);B.Put(L.GraphRevision);
    B.Put(static_cast<unsigned>(L.Step),1);B.Put(J.Manifest.Count);
    for(std::size_t I=0;I<J.Manifest.Count;++I)RecordDetail::PutNode(B,J.Manifest.Items[I]);
    return B.Finish();
}
inline bool DecodeCargoJourney(std::span<const std::uint8_t> Bytes,const PackGraph& G,CargoJourney& Out)
{
    if(Bytes.size()!=CargoRecordSize || !G.World)return false;
    RecordDetail::Reader B{Bytes};
    if(B.Get(4)!=0x314a4351 || B.Get()!=G.World)return false;
    CargoJourney J;J.World=G.World;
    J.Id=B.Get();J.Revision=B.Get();J.Item=B.Get();J.Source=B.Get();J.Rig=B.Get();J.Destination=B.Get();
    J.Phase=static_cast<CargoPhase>(B.Get(1));
    auto& L=J.Last;L.World=B.Get();L.Journey=B.Get();L.Sequence=B.Get();L.Revision=B.Get();
    L.GraphRevision=B.Get();L.Step=static_cast<CargoStep>(B.Get(1));
    const auto Count=B.Get();
    if(Count>MaxPackNodes)return false;
    J.Manifest.Count=static_cast<std::size_t>(Count);
    for(std::size_t I=0;I<J.Manifest.Count;++I)J.Manifest.Items[I]=RecordDetail::GetNode(B);
    if(!B.Finish()||!ValidCargo(J,G))return false;
    Out=J;return true;
}
constexpr std::size_t SupplyRecordSize=4+10*8+6*8+1+5*8+1;
using SupplyRecord=std::array<std::uint8_t,SupplyRecordSize>;
inline SupplyRecord EncodeSupplyOrder(const SupplyOrder& O)
{
    if(!ValidSupply(O))return {};
    RecordDetail::Writer<SupplyRecordSize> B;
    B.Put(0x31515351,4); // QSQ1
    const auto& I=O.Intent;
    B.Put(I.World);B.Put(I.Id);B.Put(I.Source);B.Put(I.Destination);B.Put(I.Material);B.Put(I.Route);
    B.Put(static_cast<std::uint64_t>(I.Low));B.Put(static_cast<std::uint64_t>(I.Target));
    B.Put(static_cast<std::uint64_t>(I.Bundle));B.Put(static_cast<std::uint64_t>(I.MinimumContinuous));
    B.Put(O.Snapshot);B.Put(O.Revision);B.Put(O.Cargo);B.Put(static_cast<std::uint64_t>(O.Amount));
    B.Put(static_cast<std::uint64_t>(O.Remaining));B.Put(static_cast<std::uint64_t>(O.Projected));
    B.Put(static_cast<unsigned>(O.Phase),1);
    const auto& L=O.Last;
    B.Put(L.World);B.Put(L.Order);B.Put(L.Sequence);B.Put(L.Revision);
    B.Put(L.Cargo);B.Put(static_cast<unsigned>(L.Step),1);
    return B.Finish();
}
inline bool DecodeSupplyOrder(std::span<const std::uint8_t> Bytes,std::uint64_t World,SupplyOrder& Out)
{
    if(Bytes.size()!=SupplyRecordSize || !World)return false;
    RecordDetail::Reader B{Bytes};
    if(B.Get(4)!=0x31515351 || B.Get()!=World)return false;
    SupplyOrder O;auto& I=O.Intent;I.World=World;
    I.Id=B.Get();I.Source=B.Get();I.Destination=B.Get();I.Material=B.Get();I.Route=B.Get();
    I.Low=B.Nonnegative<std::int64_t>();I.Target=B.Nonnegative<std::int64_t>();I.Bundle=B.Nonnegative<std::int64_t>();
    I.MinimumContinuous=B.Nonnegative<std::int64_t>();
    O.Snapshot=B.Get();O.Revision=B.Get();O.Cargo=B.Get();O.Amount=B.Nonnegative<std::int64_t>();
    O.Remaining=B.Nonnegative<std::int64_t>();O.Projected=B.Nonnegative<std::int64_t>();
    O.Phase=static_cast<SupplyPhase>(B.Get(1));
    auto& L=O.Last;L.World=B.Get();L.Order=B.Get();L.Sequence=B.Get();L.Revision=B.Get();L.Cargo=B.Get();
    L.Step=static_cast<SupplyStep>(B.Get(1));
    if(!B.Finish()||!ValidSupply(O))return false;
    Out=O;return true;
}
}
