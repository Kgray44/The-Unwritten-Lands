// C++20, include Source/UnwrittenLands. No renderer or live footstep claim.
#include "Landscape/BrushYield.h"
#include <cassert>
#include <cstdio>
#include <limits>
int main()
{
    namespace J=Verdant::CoveSelection;
    using namespace Living;
    unsigned Seen=0;
    for (const auto& Entry:{J::Wildwood,J::Corrie,J::Ridge})
    {
        auto W=J::ForestFor({Entry.Seed,512.,84.},Entry.Digest);
        assert(W.Valid() && W.Digest==Entry.Digest);
        const auto Terrain=W.Nodes;
        const auto Signature=W.Digest;
        unsigned Feet=0;
        Yield Lo{2.f,2.f,2.f},Hi{};
        for (int X=-355;X<=355;X+=10)
        for (int Y=-355;Y<=355;Y+=10)
        {
            const auto P=W.At(X,Y);
            if (!P || P->ElevationM<=0. || P->NormalZ<.82) continue;
            const double Z=P->ElevationM;
            const auto Dry=YieldAt(W,X,Y,Z,0.f);
            const auto Wet=YieldAt(W,X,Y,Z,1.f);
            if (Dry==Yield{} && Wet==Yield{}) continue;
            assert(Wet==YieldAt(W,X,Y,Z,1.f));
            assert(Dry.Stem==Wet.Stem && Dry.Blade==Wet.Blade && Dry.Frond<=Wet.Frond);
            assert(Dry.Stem>=.45f && Dry.Blade>=.70f && Dry.Frond>=.8f);
            assert(Wet.Stem<=1.30f && Wet.Blade<=1.45f && Wet.Frond<=1.50f);
            assert(YieldAt(W,X,Y,Z+.33,1.f)==Yield{});
            Lo={std::min(Lo.Stem,Dry.Stem),std::min(Lo.Blade,Dry.Blade),std::min(Lo.Frond,Dry.Frond)};
            Hi={std::max(Hi.Stem,Wet.Stem),std::max(Hi.Blade,Wet.Blade),std::max(Hi.Frond,Wet.Frond)};
            ++Feet;
        }
        assert(Feet>100 && Hi.Stem-Lo.Stem>.2f && Hi.Blade-Lo.Blade>.2f && Hi.Frond-Lo.Frond>.2f);
        assert(Terrain==W.Nodes && Signature==W.Digest);
        std::printf("PASS %08x n=%u shrub %.4f..%.4f sward %.4f..%.4f fern %.4f..%.4f\n",
            Signature,Feet,Lo.Stem,Hi.Stem,Lo.Blade,Hi.Blade,Lo.Frond,Hi.Frond);
        const double Z=W.At(0.,0.)->ElevationM;
        assert(YieldAt(W,0.,0.,Z,.4f)!=Yield{});
        assert(YieldAt(W,513.,0.,Z,.4f)==Yield{});
        assert(YieldAt(W,0.,0.,Z,std::numeric_limits<float>::quiet_NaN())==Yield{});
        W.Digest^=1;
        assert(YieldAt(W,0.,0.,Z,.4f)==Yield{});
        Seen+=Feet;
    }
    std::printf("PASS %u dry/wet sites\n",Seen);
}
