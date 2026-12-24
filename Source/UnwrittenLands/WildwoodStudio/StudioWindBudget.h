#pragma once
#include <cstdint>
namespace WildwoodStudio::WindBudget
{
// UE5.9 SkinningDefinitions.h packs each of these offsets into 22 bits.
// Reserve half globally for the character, other scene owners, transient
// allocations and allocator fragmentation. Counts are entries, not bytes.
inline constexpr std::uint64_t PackedOffsetMax=(std::uint64_t(1)<<22)-2;
inline constexpr std::uint64_t StudioLimit=PackedOffsetMax/2;
inline constexpr std::uint32_t CardinalPoses=8;
struct Cost
{
    std::uint64_t Transforms=0,Hierarchy=0,ObjectSpace=0;
    std::uint32_t Sources=0;
    bool Add(std::uint32_t rawBones,std::uint32_t poses)
    {
        // Nanite direct storage uses uint16 raw bone count. Current/previous
        // pose slots are both allocated; object space conservatively permits
        // quaternion, translation and scale (10 floats per raw bone).
        if(!rawBones||rawBones>65535||poses!=CardinalPoses)return false;
        const std::uint64_t transform=2ull*rawBones*poses,object=10ull*rawBones;
        if(Transforms+transform>StudioLimit||Hierarchy+rawBones>StudioLimit||ObjectSpace+object>StudioLimit)return false;
        Transforms+=transform;Hierarchy+=rawBones;ObjectSpace+=object;++Sources;return true;
    }
};
}
