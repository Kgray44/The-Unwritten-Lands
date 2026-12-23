#pragma once
#include "Workshop.h"
#include "../Quartermaster/QuartermasterRecords.h"
#include <bit>
namespace Artisan
{
constexpr std::size_t WorkshopRecordSize=4+19*8+2;
using WorkshopRecord=std::array<std::uint8_t,WorkshopRecordSize>;
inline WorkshopRecord EncodeWorkshop(const BatchJob& J)
{
    if(!ValidBatchJob(J))return {};
    Quartermaster::RecordDetail::Writer<WorkshopRecordSize> W;W.Put(0x31575441,4);
    W.Put(J.World);W.Put(J.Id);W.Put(J.Master);W.Put(J.MasterRevision);W.Put(J.Count);W.Put(J.Done);
    W.Put(J.LastSequence);W.Put(J.ProgressJ);W.Put(J.Active,1);W.Put(J.RequiredJ);
    const auto& G=J.Last;W.Put(G.World);W.Put(G.Job);W.Put(G.Sequence);W.Put(G.Master);W.Put(G.MasterRevision);W.Put(G.AllocatedJ);
    W.Put(G.Receipt.Valid,1);
    for(auto V:{G.Receipt.InputNm,G.Receipt.InputJ,G.Receipt.UsefulJ,G.Receipt.LossJ})W.Put(std::bit_cast<std::uint64_t>(V));
    return W.Finish();
}
inline bool DecodeWorkshop(std::span<const std::uint8_t> Bytes,std::uint64_t World,BatchJob& Out)
{
    if(!World||Bytes.size()!=WorkshopRecordSize)return false;
    Quartermaster::RecordDetail::Reader Q{Bytes};
    if(Q.Get(4)!=0x31575441)return false;
    BatchJob J;
    J.World=Q.Get();J.Id=Q.Get();J.Master=Q.Get();J.MasterRevision=Q.Get();J.Count=Q.Nonnegative<std::int32_t>();J.Done=Q.Nonnegative<std::int32_t>();
    J.LastSequence=Q.Get();J.ProgressJ=Q.Nonnegative<std::int64_t>();J.Active=Q.Bit();J.RequiredJ=Q.Nonnegative<std::int64_t>();
    auto& G=J.Last;G.World=Q.Get();G.Job=Q.Get();G.Sequence=Q.Get();G.Master=Q.Get();G.MasterRevision=Q.Get();G.AllocatedJ=Q.Nonnegative<std::int64_t>();
    G.Receipt.Valid=Q.Bit();
    G.Receipt.InputNm=std::bit_cast<double>(Q.Get());G.Receipt.InputJ=std::bit_cast<double>(Q.Get());
    G.Receipt.UsefulJ=std::bit_cast<double>(Q.Get());G.Receipt.LossJ=std::bit_cast<double>(Q.Get());
    if(!Q.Finish()||J.World!=World||!ValidBatchJob(J))return false;
    Out=J;return true;
}
}
