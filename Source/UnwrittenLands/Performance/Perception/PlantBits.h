#pragma once

#include <array>
#include <bit>
#include <cstdint>

namespace Unwritten::Perception
{
// Ordered translation XYZ, quaternion XYZW and scale XYZ. Read the ten
// components explicitly. Neither FTransform padding nor HISM matrices qualify.
using FPlantValues=std::array<double,10>;
using FPlantBits=std::array<std::uint64_t,10>;

inline bool ReadPlantBits(const FPlantValues& Values, FPlantBits& Out)
{
    for (unsigned I=0; I<Values.size(); ++I)
    {
        const auto Bits=std::bit_cast<std::uint64_t>(Values[I]);
        if (((Bits>>52)&2047u)==2047u) return false;
        Out[I]=Bits;
    }
    return true;
}
}
