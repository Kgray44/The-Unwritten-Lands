#pragma once
#include "DeliveryRecord.h"
namespace Quartermaster {
// Resolve against canonical ordered names only. A missing explicit selection
// never becomes a request for the newest item.
template<class Range,class Name,class Equal>
const Name* SelectPracticeReceipt(const Range& Names,const Name& Selected,bool Explicit,Equal Same)
{
    for(const auto& NameValue:Names)if(!Explicit||Same(NameValue,Selected))return &NameValue;
    return nullptr;
}
// Practice-only resume validates the existing custody record and continues the
// original id sequence. No inventory grant or production world save.
struct PracticeRecovery { bool Accepted=false; std::uint64_t LastCommand=0; };
inline PracticeRecovery RecoverPractice(std::span<const std::uint8_t> Bytes,State& Out)
{
    State Candidate{};
    if(Decode(Bytes,Candidate)!=Result::Applied)return {};
    const auto Cursor=Candidate.Revision?Candidate.Receipts[(Candidate.Revision-1)%State::ReceiptCount].Id:0;
    if(Cursor==std::numeric_limits<std::uint64_t>::max())return {};
    Out=Candidate;return {true,Cursor};
}
}
