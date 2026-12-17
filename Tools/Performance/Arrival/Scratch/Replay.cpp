// Portable value and lifetime checks. No simulation of engine timing or rendering.
#include "Performance/Arrival/Scratch.h"
#include <array>
#include <bit>
#include <cassert>
#include <cstdio>
#include <vector>

#ifdef NDEBUG
#error The experiment requires assertions
#endif

namespace
{
using namespace Unwritten::Arrival;
using Vector=std::array<double,3>;
constexpr Vector Up={0.,0.,1.};
static_assert(sizeof(Vector)==24);

struct Array
{
    std::vector<Vector> Items;
    int Fills=0;
    void Init(const Vector& Item,int Count) { ++Fills; Items.assign(Count,Item); }
    int Num() const { return int(Items.size()); }
    void Empty() { std::vector<Vector>().swap(Items); }
    std::size_t GetAllocatedSize() const { return Items.capacity()*sizeof(Vector); }
};

std::uint64_t Exercise(EArm Arm,int Count)
{
    const bool Omit=Arm==EArm::Normals || Arm==EArm::Both;
    const bool Release=Arm==EArm::Points || Arm==EArm::Both;
    FScratch Trial;
    Trial.Arm=Arm;
    Array Normals,Points;
    Points.Init({1.,2.,3.},66049);
    Trial.PrepareOcean(Normals,Count,Up);
    assert(Trial.OceanVertices==Count && Trial.Arm==Arm);
    assert(Normals.Fills==int(!Omit) && Normals.Num()==(Omit ? 0 : Count));
    if (Arm!=EArm::Off) assert(Trial.NormalBytes==Normals.GetAllocatedSize());

    // The engine dependency is verified separately by Trial.py. Compare
    // the explicit stream against the reviewed missing-stream default.
    std::vector<Vector> section;
    section.reserve(Count);
    for (int i=0;i<Count;++i)
        section.push_back(Normals.Num()==Count ? Normals.Items[i] : Vector{0.f,0.f,1.f});
    Normals.Empty();
    assert(Points.Num()==66049 && Points.Items.back()[2]==3.);
    const auto Bytes=Points.GetAllocatedSize();
    Trial.AfterPopulate(Points);
    assert(Points.Num()==(Release ? 0 : 66049));
    if (Arm==EArm::Off) assert(!Trial.BeforePoints && !Trial.AfterPoints);
    else
    {
        assert(Trial.BeforePoints==Bytes);
        assert(Trial.AfterPoints==(Release ? 0 : Bytes));
    }
    for (const auto& normal:section)
        for (int i=0;i<3;++i)
            assert(std::bit_cast<std::uint64_t>(normal[i])==std::bit_cast<std::uint64_t>(Up[i]));
    return section.size();
}
}

int main()
{
    using namespace Unwritten::Arrival;
    std::uint64_t total=0;
    for (const auto Arm:{EArm::Off,EArm::Control,EArm::Normals,EArm::Points,EArm::Both})
        for (int count:{1,66049,81192,131072}) total+=Exercise(Arm,count);
    for (const auto Arm:{EArm::Normals,EArm::Both})
    {
        FScratch Trial;
        Trial.Arm=Arm;
        Array Normals,Points;
        Normals.Init({.25,.75,-1.},3);
        Points.Init({1.,2.,3.},17);
        Trial.PrepareOcean(Normals,3,Up);
        Trial.AfterPopulate(Points);
        assert(Trial.Arm==EArm::Off && Normals.Items[0]==Up && Points.Num()==17);
    }
    std::printf("PASS 20 modeled allocations, %llu copied normals, two unexpected-input fallbacks\n",
                static_cast<unsigned long long>(total));
}
