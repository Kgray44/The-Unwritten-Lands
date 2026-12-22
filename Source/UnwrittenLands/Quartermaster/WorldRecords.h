#pragma once
#include "QuartermasterRecords.h"
#include "ShipmentTransaction.h"
#include "MaterialMoisture.h"

namespace Quartermaster
{
// A single optional image lets the Core world save validate the entire
// shipment, not mix independent revisions after a crash. It remains a
// bounded one-shipment record, not a new world-file or registry owner.
constexpr std::size_t ShipmentRecordSize=4+3*8+PackGraphRecordSize+CargoRecordSize+SupplyRecordSize+ClaimRecordSize;
using ShipmentRecord=std::array<std::uint8_t,ShipmentRecordSize>;
inline ShipmentRecord EncodeShipment(const ShipmentState& S)
{
    if(!ValidShipment(S))return {};
    RecordDetail::Writer<ShipmentRecordSize> B;
    B.Put(0x31534851,4); // QHS1
    B.Put(S.Bound.Project);B.Put(S.Bound.Claim);B.Put(S.Bound.Piece);
    for(auto V:EncodePackGraph(S.Graph))B.Put(V,1);
    for(auto V:EncodeCargoJourney(S.Cargo,S.Graph))B.Put(V,1);
    for(auto V:EncodeSupplyOrder(S.Supply))B.Put(V,1);
    for(auto V:EncodeClaims(S.Claims))B.Put(V,1);
    return B.Finish();
}
inline bool DecodeShipment(std::span<const std::uint8_t> Bytes,std::uint64_t World,ShipmentState& Out)
{
    if(Bytes.size()!=ShipmentRecordSize||!World)return false;
    RecordDetail::Reader B{Bytes};
    if(B.Get(4)!=0x31534851)return false;
    ShipmentState S;S.Bound.Project=B.Get();S.Bound.Claim=B.Get();S.Bound.Piece=B.Get();
    if(!DecodePackGraph(Bytes.subspan(B.At,PackGraphRecordSize),World,S.Graph))return false;
    B.At+=PackGraphRecordSize;
    if(!DecodeCargoJourney(Bytes.subspan(B.At,CargoRecordSize),S.Graph,S.Cargo))return false;
    B.At+=CargoRecordSize;
    if(!DecodeSupplyOrder(Bytes.subspan(B.At,SupplyRecordSize),World,S.Supply))return false;
    B.At+=SupplyRecordSize;
    if(!DecodeClaims(Bytes.subspan(B.At,ClaimRecordSize),World,S.Claims))return false;
    B.At+=ClaimRecordSize;
    if(!B.Finish()||!ValidShipment(S))return false;
    Out=S;return true;
}
constexpr std::size_t MoistureRecordSize=4+19*8+1;
using MoistureRecord=std::array<std::uint8_t,MoistureRecordSize>;
inline MoistureRecord EncodeMoisture(const MoistureState& S)
{
    if(!ValidMoisture(S))return {};
    RecordDetail::Writer<MoistureRecordSize> B;B.Put(0x314d5751,4); // QWM1
    B.Put(S.World);B.Put(S.Item);B.Put(S.Revision);B.Put(S.Time);
    B.Put(static_cast<std::uint64_t>(S.DryGrams));B.Put(static_cast<std::uint64_t>(S.Ppm));
    const auto& I=S.Last;
    B.Put(I.World);B.Put(I.Item);B.Put(I.Revision);B.Put(I.Start);B.Put(I.End);
    B.Put(static_cast<std::uint64_t>(I.PassivePpm));B.Put(static_cast<std::uint64_t>(I.PassiveTau));
    B.Put(static_cast<std::uint64_t>(I.KilnPpm));B.Put(static_cast<std::uint64_t>(I.KilnTau));
    B.Put(static_cast<std::uint64_t>(I.KilnWatts));B.Put(static_cast<std::uint64_t>(I.EnergyBudgetJ));
    B.Put(I.ControlSafe,1);
    B.Put(static_cast<std::uint64_t>(S.LastEnergyJ));B.Put(static_cast<std::uint64_t>(S.LastStartPpm));
    return B.Finish();
}
inline bool DecodeMoisture(std::span<const std::uint8_t> Bytes,std::uint64_t World,std::uint64_t Item,MoistureState& Out)
{
    if(Bytes.size()!=MoistureRecordSize||!World||!Item)return false;
    RecordDetail::Reader B{Bytes};if(B.Get(4)!=0x314d5751||B.Get()!=World||B.Get()!=Item)return false;
    MoistureState S;S.World=World;S.Item=Item;S.Revision=B.Get();S.Time=B.Get();
    S.DryGrams=B.Nonnegative<std::int64_t>();S.Ppm=B.Nonnegative<std::int64_t>();
    auto& I=S.Last;
    I.World=B.Get();I.Item=B.Get();I.Revision=B.Get();I.Start=B.Get();I.End=B.Get();
    I.PassivePpm=B.Nonnegative<std::int64_t>();I.PassiveTau=B.Nonnegative<std::int64_t>();
    I.KilnPpm=B.Nonnegative<std::int64_t>();I.KilnTau=B.Nonnegative<std::int64_t>();
    I.KilnWatts=B.Nonnegative<std::int64_t>();I.EnergyBudgetJ=B.Nonnegative<std::int64_t>();
    I.ControlSafe=B.Bit();S.LastEnergyJ=B.Nonnegative<std::int64_t>();S.LastStartPpm=B.Nonnegative<std::int64_t>();
    if(!B.Finish()||!ValidMoisture(S))return false;
    Out=S;return true;
}
}
