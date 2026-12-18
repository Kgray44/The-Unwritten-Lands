// MSVC x64 C++20. No Unreal or game assets.
#include "../../../Source/UnwrittenLands/Performance/Perception/TurnProof.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <memory>

using namespace Unwritten::Perception;
using EResult=FTurnProof::EResult;

static FPlantValues Sample(unsigned I)
{
    return {double(I),2.,3.,0.,0.,0.,1.,.3,.9,1.};
}

int main()
{
    auto P=std::make_unique<FTurnProof>();
    const auto Empty=[](unsigned){ assert(false); return FPlantValues{}; };
    assert(P->Observe(1,0,0,Empty)==EResult::First);
    assert(P->Observe(1,0,0,Empty)==EResult::Exact);
    assert(P->Observe(10201,1440,9,Sample)==EResult::First);
    for (unsigned I=2; I<202; ++I)
        assert(P->Observe(I,153,11,Sample)==EResult::First);
    for (int I=0; I<3; ++I)
        assert(P->Observe(10201,1440,9,Sample)==EResult::Exact);
    assert(P->Observe(1,1,1,Sample)==EResult::Changed);
    assert(P->Observe(2,153,11,Sample)==EResult::Invalid);

    for (unsigned K=0; K<10; ++K)
    {
        P=std::make_unique<FTurnProof>();
        assert(P->Observe(3,3,1,Sample)==EResult::First);
        assert(P->Observe(3,3,1,[K](unsigned I)
        {
            auto V=Sample(I);
            if (I==2) V[K]=-V[K]; // includes signed zero
            return V;
        })==EResult::Changed);
    }

    P=std::make_unique<FTurnProof>();
    assert(P->Observe(2,153,1,Sample)==EResult::First);
    assert(P->Observe(2,153,1,[](unsigned I){ return Sample(152-I); })==EResult::Changed);
    P=std::make_unique<FTurnProof>();
    assert(P->Observe(2,2,1,Sample)==EResult::First);
    assert(P->Observe(2,2,2,Sample)==EResult::Changed);
    P=std::make_unique<FTurnProof>();
    assert(P->Observe(2,2,1,Sample)==EResult::First);
    assert(P->Observe(2,1,1,Sample)==EResult::Changed);
    for (unsigned I=0; I<6; ++I)
    {
        P=std::make_unique<FTurnProof>();
        if (I==0) assert(P->Observe(0,1,1,Sample)==EResult::Invalid);
        if (I==1) assert(P->Observe(10202,1,1,Sample)==EResult::Invalid);
        if (I==2) assert(P->Observe(2,1441,1,Sample)==EResult::Invalid);
        if (I==3) assert(P->Observe(2,1,0,Sample)==EResult::Invalid);
        if (I==4) assert(P->Observe(2,0,1,Empty)==EResult::Invalid);
        if (I==5) assert(P->Observe(2,1,1,[](unsigned)
        {
            return FPlantValues{std::numeric_limits<double>::infinity()};
        })==EResult::Invalid);
    }
    P=std::make_unique<FTurnProof>();
    for (unsigned I=1; I<=64; ++I)
        assert(P->Observe(I,1024,1,Sample)==EResult::First);
    assert(P->Observe(3,1024,1,Sample)==EResult::Exact);
    assert(P->Observe(65,0,0,Empty)==EResult::First);
    assert(P->Observe(66,1,1,Sample)==EResult::Full);
    assert(P->Observe(3,1024,1,Sample)==EResult::Invalid);
    std::printf("PASS ordered first-submission comparison, capacity=%u bytes=%zu\n",
                FTurnProof::MaxPlants,sizeof(FTurnProof));
}
