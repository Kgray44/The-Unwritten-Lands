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
struct PracticeTimeline
{
    bool Valid=false;
    std::size_t Count=0;
    std::uint64_t Omitted=0;
    std::array<Command,State::ReceiptCount> Events{};
};
inline PracticeTimeline PracticeReceiptTimeline(const State& Saved)
{
    State Checked;
    if(Restore(Saved,Checked)!=Result::Applied)return {};
    PracticeTimeline Out;Out.Valid=true;
    Out.Count=static_cast<std::size_t>(Saved.Revision<State::ReceiptCount?Saved.Revision:State::ReceiptCount);
    Out.Omitted=Saved.Revision-Out.Count;
    for(std::size_t I=0;I<Out.Count;++I)Out.Events[I]=Saved.Receipts[(Out.Omitted+I)%State::ReceiptCount];
    return Out;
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
