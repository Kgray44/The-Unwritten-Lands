#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWindBudget.h"
#include <array>
#include <cassert>
#include <cstdio>
namespace B=WildwoodStudio::WindBudget;
int main()
{
    static_assert(B::PackedOffsetMax==4194302&&B::StudioLimit==2097151&&B::CardinalPoses==8);
    // Actual a5fbb ReentrySettled primitive batch counts per exact eight
    // source variants; raw bone sizes below are a clearly labeled design
    // fixture until the new native admission log measures actual bones.
    const std::array<std::uint32_t,8> batches{185,123,83,26,93,82,186,26};
    const std::array<std::uint32_t,8> fixtureBones{470,350,260,140,720,690,390,240};
    B::Cost shared;std::uint64_t unshared=0;unsigned groups=0;
    for(unsigned i=0;i<batches.size();++i){assert(shared.Add(fixtureBones[i],8));groups+=batches[i];unshared+=2ull*fixtureBones[i]*8*batches[i];}
    assert(groups==804&&shared.Sources==8&&unshared>B::PackedOffsetMax&&shared.Transforms<B::StudioLimit);
    B::Cost cap;assert(cap.Add(65535,8));assert(cap.Add(65535,8));
    const auto prior=cap;assert(!cap.Add(1,9)&&!cap.Add(65536,8)&&!cap.Add(0,8));
    assert(cap.Add(1,8));const auto atLimit=cap;assert(!cap.Add(65535,8));
    assert(cap.Transforms==atLimit.Transforms&&cap.Hierarchy==atLimit.Hierarchy&&cap.ObjectSpace==atLimit.ObjectSpace&&cap.Sources==atLimit.Sources);
    assert(prior.Transforms==2097120&&atLimit.Transforms==2097136);
    assert(!cap.Add(1,8)); // one more would cross reserved limit by one entry
    std::printf("actual component groups=%u vs unique source keys=%u; design fixture transforms unshared=%llu shared=%llu (%.1fx), hierarchy=%llu object-space=%llu reserved limit=%llu\n",groups,shared.Sources,(unsigned long long)unshared,(unsigned long long)shared.Transforms,double(unshared)/shared.Transforms,(unsigned long long)shared.Hierarchy,(unsigned long long)shared.ObjectSpace,(unsigned long long)B::StudioLimit);
    std::puts("PASS bounded asset-keyed native wind allocation model and exact hard cap guard");
}
