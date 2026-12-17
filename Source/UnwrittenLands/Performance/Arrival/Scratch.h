#pragma once
#include <cstdint>

namespace Unwritten::Arrival
{
// An admitted diagnostic always uses the existing staged path. Never
// infer that an empty normal array works for a different mesh component.
enum class EArm : std::uint8_t { Off, Control, Normals, Points, Both };

struct FScratch
{
    EArm Arm=EArm::Off;
    int OceanVertices=0;
    std::uint64_t NormalBytes=0, BeforePoints=0, AfterPoints=0;

    template<class Array,class Vector>
    void PrepareOcean(Array& Normals,int Count,const Vector& Up)
    {
        OceanVertices=Count;
        const bool UseDefault=Arm==EArm::Normals || Arm==EArm::Both;
        // A non-empty input would carry ground data. Restore the stock
        // fill and invalidate this trial rather than pass it to the sea.
        if (UseDefault && Normals.Num()!=0) Arm=EArm::Off;
        if (!UseDefault || Arm==EArm::Off) Normals.Init(Up,Count);
        if (Arm!=EArm::Off) NormalBytes=Normals.GetAllocatedSize();
    }

    template<class Array>
    void AfterPopulate(Array& Terrain)
    {
        if (Arm==EArm::Off) return;
        BeforePoints=Terrain.GetAllocatedSize();
        if (Arm==EArm::Points || Arm==EArm::Both) Terrain.Empty();
        AfterPoints=Terrain.GetAllocatedSize();
    }
};
}
