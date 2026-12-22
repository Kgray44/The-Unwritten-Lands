#pragma once

#include "FirstDelivery.h"
#include <span>

namespace Quartermaster
{
constexpr std::size_t DeliveryRecordSize=26+17*State::ReceiptCount;
using DeliveryRecord=std::array<std::uint8_t,DeliveryRecordSize>;

// Only the optional First Delivery record. A host must pair it atomically with
// its world/fixture identity and save generation, not use a second save slot.
inline DeliveryRecord Encode(const State& S)
{
    DeliveryRecord Record{};
    std::size_t At=0;
    const auto Put=[&](std::uint64_t V, unsigned Bytes)
    {
        for (unsigned I=0; I<Bytes; ++I) Record[At++]=static_cast<std::uint8_t>(V>>(I*8));
    };
    Put(0x31444d51u,4); // QMD1.
    Put(S.Format,4);
    Put(S.Revision,8);
    Put(static_cast<unsigned>(S.Crate),1);
    Put(static_cast<unsigned>(S.Spare),1);
    Put(static_cast<unsigned>(S.Line),1);
    Put(static_cast<std::uint32_t>(S.LineMillimeters),4);
    Put(S.Sealed,1); Put(S.Inputs,1); Put(S.Rail,1);
    for (const auto& C : S.Receipts)
    {
        Put(C.Id,8); Put(C.Expected,8); Put(static_cast<unsigned>(C.Action),1);
    }
    return Record;
}

inline Result Decode(std::span<const std::uint8_t> Record, State& Out)
{
    if (Record.size()!=DeliveryRecordSize) return Result::Invalid;
    std::size_t At=0;
    const auto Get=[&](unsigned Bytes)
    {
        std::uint64_t V=0;
        for (unsigned I=0; I<Bytes; ++I) V|=std::uint64_t(Record[At++])<<(I*8);
        return V;
    };
    if (Get(4)!=0x31444d51u || Get(4)!=1) return Result::Invalid;
    State Next{};
    Next.Revision=Get(8);
    Next.Crate=static_cast<Support>(Get(1));
    Next.Spare=static_cast<Support>(Get(1));
    Next.Line=static_cast<Support>(Get(1));
    if (Get(4)!=12000) return Result::Invalid;
    const auto Sealed=Get(1), Inputs=Get(1), Rail=Get(1);
    if (Sealed>1 || Inputs>1 || Rail>1) return Result::Invalid;
    Next.Sealed=Sealed!=0; Next.Inputs=Inputs!=0; Next.Rail=Rail!=0;
    for (auto& C : Next.Receipts)
    {
        C.Id=Get(8); C.Expected=Get(8); C.Action=static_cast<Operation>(Get(1));
    }
    return Restore(Next,Out);
}
}
