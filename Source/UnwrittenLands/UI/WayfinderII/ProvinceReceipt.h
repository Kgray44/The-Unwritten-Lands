#pragma once
#include <cstdint>
#include <limits>

namespace WayfinderII
{
// Session-only proof of which draft was displayed. Host still verifies
// its own world, profile, generation, landing and ticket before travel.
struct ProvinceReceipt
{
    std::uint32_t Seed=0,Version=0,ChartRevision=0;
    std::uint64_t Layout=0,Ground=0;
    constexpr bool Valid() const {return Version && ChartRevision && Layout && Ground;}
    constexpr bool operator==(const ProvinceReceipt&) const=default;
};

struct ProvinceDigits
{
    std::uint32_t Value=0;
    int Count=0;
    constexpr bool Add(unsigned Digit)
    {
        if (Digit>9 || Count>=10 || Value>((std::numeric_limits<std::uint32_t>::max)()-Digit)/10u)
            return false;
        Value=Value*10u+Digit;
        ++Count;
        return true;
    }
    constexpr void Erase() {if (Count) {--Count; Value/=10u;}}
};
}
