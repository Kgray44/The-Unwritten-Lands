#include "Verdant/CanopyWind.h"
#include "Verdant/Journey.h"
// The engine reserves this assertion macro. Probe the same include environment.
#define check(expr) static_assert(false,"engine macro in slope query")
#include "Verdant/Biosphere/BeltMix.h"
#include "Verdant/Arbor/Bankwood.h"
#include "Verdant/Arbor/Hillwood.h"
#undef check
#include "Verdant/Biosphere/Brakes.h"
#include "Verdant/Arbor/Hillside.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Verdant::CoveSelection;
    using Verdant::Wildwood::CrownGain;
    namespace W=Verdant::Biosphere::Woodland;
    static_assert(W::Belt::MaxRows<=W::Colonies::MaxParents);
    static_assert(W::Belt::SlopeLimit==Verdant::Arbor::Hillside::Spire.MaxGrade);
    for (const auto& e:{Wildwood,Corrie,Ridge})
    {
        assert(ForestMark(1,0,8,e.Seed,e.Digest));
        assert(ForestMark(2,1,8,e.Seed,e.Digest));
        assert(!ForestMark(1,1,8,e.Seed,e.Digest));
        assert(!ForestMark(2,0,8,e.Seed,e.Digest));
        assert(!ForestMark(2,2,8,e.Seed,e.Digest));
        assert(ForestMark(3,2,8,e.Seed,e.Digest));
        assert(ForestMark(4,2,8,e.Seed,e.Digest,1)==(e.Digest==Wildwood.Digest));
        assert(!ForestMark(4,2,8,e.Seed,e.Digest));
        assert(!ForestMark(3,2,8,e.Seed,e.Digest,1));
        assert(!ForestMark(4,2,8,e.Seed,e.Digest,2));
        assert(!ForestMark(4,1,8,e.Seed,e.Digest,1));
        assert(!ForestMark(3,1,8,e.Seed,e.Digest));
        assert(!ForestMark(3,2,8,e.Seed,e.Digest^1));
        assert(!ForestMark(2,1,7,e.Seed,e.Digest));
        assert(!ForestMark(2,1,8,e.Seed,e.Digest^1));
    }
    assert(!ForestMark(2,1,8,Shelf.Seed,Shelf.Digest));
    for (double flex:{0.,.25,.5,.75,1.})
    {
        double last=0.;
        for (int i=0;i<=25000;++i)
        {
            const double v=i*.001;
            const double gain=CrownGain(v,flex);
            const double drive=v*gain;
            assert(drive>=last-1.e-10 && drive>=v && drive<=std::max(16.,v)+1.e-10);
            if (flex==0. || i==0 || i>=16000) assert(gain==1.);
            last=drive;
        }
    }
    const double ratio=CrownGain(std::sqrt(40.),1.);
    assert(ratio>1.96 && ratio<1.98);
    std::printf("Forest schema, capacities and 125005 wind cases PASS, default gain %.5f\n",ratio);
}
