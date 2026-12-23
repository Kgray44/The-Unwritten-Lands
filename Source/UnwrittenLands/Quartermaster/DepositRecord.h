#pragma once
#include "AutoDeposit.h"
#include "QuartermasterRecords.h"
namespace Quartermaster
{
// Bounded snapshot proof for reversible existing custody. It is not an
// independent graph owner: compare to the canonical live graph before undo.
constexpr std::size_t DepositRecordSize=4+PackGraphRecordSize+3*8+MaxPackNodes*17;
using DepositRecord=std::array<std::uint8_t,DepositRecordSize>;
inline DepositRecord EncodeDeposit(const DepositPlan& S)
{
    if(!ValidDepositReceipt(S))return {};
    RecordDetail::Writer<DepositRecordSize> W;W.Put(0x31445051,4);
    for(auto V:EncodePackGraph(S.Graph))W.Put(V,1);
    W.Put(S.Source);W.Put(S.Moved);W.Put(S.Skipped);
    for(const auto& R:S.Results){W.Put(R.Item);W.Put(R.Destination);W.Put(static_cast<unsigned>(R.Status),1);}
    return W.Finish();
}
inline bool DecodeDeposit(std::span<const std::uint8_t> Bytes,std::uint64_t World,DepositPlan& Out)
{
    if(!World||Bytes.size()!=DepositRecordSize)return false;
    RecordDetail::Reader Q{Bytes};if(Q.Get(4)!=0x31445051)return false;
    DepositPlan P;P.Status=PackResult::Ready;
    if(!DecodePackGraph(Bytes.subspan(Q.At,PackGraphRecordSize),World,P.Graph))return false;
    Q.At+=PackGraphRecordSize;
    P.Source=Q.Get();const auto M=Q.Get(),S=Q.Get();if(M>MaxPackNodes||S>MaxPackNodes)return false;P.Moved=static_cast<std::size_t>(M);P.Skipped=static_cast<std::size_t>(S);
    for(auto& R:P.Results){R.Item=Q.Get();R.Destination=Q.Get();R.Status=static_cast<PackResult>(Q.Get(1));}
    if(!Q.Finish()||!ValidDepositReceipt(P))return false;
    Out=P;return true;
}
}
