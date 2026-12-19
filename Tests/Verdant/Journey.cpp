// Standalone regression for eight released journeys and the alternate ridge. No editor needed.
#include "Verdant/Journey.h"
#include <cstdio>

namespace V=Terra::Valley;
namespace J=Verdant::CoveSelection;
struct Destination { unsigned Seed,Digest,Producer; int Bodies; };
constexpr Destination Routes[]={
    {1166,0x13780f7c,0x54530103,23},{31,0xd18624af,0x54530103,41},{109,0x0aeba0a3,0x54530103,24},
    {205,0x1d843395,0x54530104,48},{207,0xbf9257ba,0x54530104,31},{222,0x88e632a1,0x54530104,62},
    {204,0xcdc194a5,0x54530116,0},
    {204,0x845b1ddb,0x54530107,0},{232,0x996ef6ce,0x54530110,0} // Direct forest owns its physical population.
};
constexpr bool Check()
{
    for (auto a:Routes)
    {
        const Coast::Field f{a.Seed,512.,84.};
        if (J::ForestSeed(a.Seed)!=(a.Bodies==0) || !J::ForSeed(a.Seed) || J::PhysicalTrees(a.Digest)!=a.Bodies ||
            J::MatchesProducer(f,7,a.Producer,a.Digest) || J::MatchesProducer(f,8,0x54530105,a.Digest) ||
            J::MatchesProducer({a.Seed,512.,85.},8,a.Producer,a.Digest) ||
            J::MatchesProducer({a.Seed,256.,84.},8,a.Producer,a.Digest)) return false;
        for (auto b:Routes) for (auto c:Routes)
            if (J::MatchesProducer(f,8,b.Producer,c.Digest)!=(a.Seed==c.Seed && c.Producer==b.Producer))
                return false;
    }
    return !J::Matches(232,0x4a53f14e) && !J::ForSeed(-1) && !J::ForSeed(206) && !J::Matches(205,0x2d098083) && !J::PhysicalTrees(0);
}
static_assert(Check());
static_assert(J::ForSeed(204)==&J::Wildwood && J::ForMark(204,0x845b1ddb)==&J::Wildwood);
static_assert(J::ForMark(204,0xcdc194a5)==&J::Ridge && !J::ForMark(204,0));
static_assert(!J::ForMark(204,0x04c24188) && !J::ForMark(232,0xcdc194a5));
int main()
{
    if (J::ForestFor({204,512.,84.},0).Valid() || J::ForestFor({204,512.,84.},J::Corrie.Digest).Valid() ||
        J::ForestFor({232,512.,84.},J::Ridge.Digest).Valid() || J::ForestFor({204,512.,85.},J::Ridge.Digest).Valid()) return 2;
    for (auto row:Routes)
    {
        Coast::Field f{row.Seed,512.,84.};
        auto world=J::ForestSeed(row.Seed) ? J::ForestFor(f,row.Digest) :
            V::Uplands::Find(f,8) ? V::Uplands::Generate(f) : V::GenerateCove(f);
        if (!world.Valid() || row.Producer!=world.Producer || row.Digest!=world.Digest || !J::MatchesProducer(f,8,world.Producer,world.Digest)) return 1;
        std::printf("PASS %u %08x %08x %d\n",row.Seed,world.Producer,world.Digest,row.Bodies);
    }
}
