#pragma once
#include <cstdint>
#include <algorithm>
// Timestamp prefixes must increase even when the clock has coarse resolution
// or moves backwards. Existing immutable receipts remain unchanged.
namespace MaterialJournal {
inline bool NextTick(std::int64_t Now,std::int64_t Last,std::int64_t Max,std::int64_t& Out)
{
    if(Now<0||Now>Max||Last < -1||Last>=Max)return false;
    Out=std::max(Now,Last+1);
    return true;
}
}
