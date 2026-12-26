#pragma once
#include "Presets.h"
namespace Compass::Presets {
inline std::optional<std::string> EncodeJournal(const Registry& registry,const Library& library,std::uint64_t generation){
    if(!generation)return {};
    auto data=EncodeLocal(registry,library);if(!data)return {};
    std::string header="COMPASS-PRESET-JOURNAL1\n"+std::to_string(generation)+"\n";
    const auto content=header+*data;
    std::string out=content+"J\t"+std::to_string(Storage::Checksum(content))+"\n";
    if(out.size()>Storage::MaxBytes)return {};
    return out;
}
struct JournalRecord { std::uint64_t Generation=0; Library Data; };
inline std::optional<JournalRecord> DecodeJournal(const Registry& registry,std::string_view blob){
    constexpr std::string_view head="COMPASS-PRESET-JOURNAL1\n";
    if(blob.size()>Storage::MaxBytes||!blob.starts_with(head)||blob.back()!='\n')return {};
    auto end=blob.find('\n',head.size()),tail=blob.rfind("\nJ\t");
    if(end==std::string_view::npos||tail==std::string_view::npos||tail<=end)return {};
    auto gen=Storage::Integer<std::uint64_t>(blob.substr(head.size(),end-head.size()));
    auto checksum=Storage::Integer<std::uint64_t>(blob.substr(tail+3,blob.size()-tail-4));
    if(!gen||!*gen||!checksum||*checksum!=Storage::Checksum(blob.substr(0,tail+1)))return {};
    auto library=DecodeLocal(registry,blob.substr(end+1,tail-end));
    if(!library)return {};
    return JournalRecord{*gen,std::move(*library)};
}
struct JournalRecovery {
    std::optional<JournalRecord> Latest;unsigned Slot=0;
    bool Invalid=false,Ambiguous=false;
};
inline JournalRecovery RecoverJournal(const Registry& registry,const Storage::Slots& slots){
    JournalRecovery r;if(!slots.Read){r.Invalid=true;return r;}
    std::optional<std::string> prior;
    for(unsigned i=0;i<2;++i){
        auto raw=slots.Read(i);if(!raw)continue;
        auto record=DecodeJournal(registry,*raw);
        if(!record){r.Invalid=true;continue;}
        if(!r.Latest||record->Generation>r.Latest->Generation){r.Latest.emplace(std::move(*record));r.Slot=i;prior=std::move(raw);}
        else if(record->Generation==r.Latest->Generation&&prior!=raw)r.Ambiguous=true;
    }
    return r;
}
inline Result SaveJournal(const Registry& registry,const Library& library,const Storage::Slots& slots,std::uint64_t expected){
    // Recheck slots on every write; stale panels cannot clobber a newer library.
    auto old=RecoverJournal(registry,slots);
    if(old.Invalid||old.Ambiguous||!slots.WriteDurable)return Result::Reject("Library slot needs recovery; originals preserved");
    const auto generation=old.Latest?old.Latest->Generation:0;
    if(generation!=expected||generation==std::numeric_limits<std::uint64_t>::max())return Result::Reject("Library revision changed; reopen Compass");
    auto data=EncodeJournal(registry,library,generation+1);
    if(!data)return Result::Reject("Library reached local storage limit");
    const unsigned target=old.Latest?1-old.Slot:0;
    if(!slots.WriteDurable(target,*data)||slots.Read(target)!=data)return Result::Reject("Library save did not confirm; previous slot preserved");
    return Result::Success();
}
}
