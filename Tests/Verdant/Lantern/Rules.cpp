#include "../../../Source/UnwrittenLands/Verdant/LanternRules.h"
#include <array>
#include <cassert>
#include <cstdio>
using namespace Verdant::Lantern::Rules;
static_assert(Control(204,0x845b1ddb,2,0));
static_assert(!Control(204,0xcdc194a5,2,0)); // Ridge same seed
static_assert(!Control(204,0x845b1ddb,2,0,0x54530103u)); // wrong terrain producer
static_assert(!Control(204,0x845b1ddb,2,1)); // Riverbank same digest
static_assert(!Control(204,0x845b1ddb,1,0)); // older stand
static_assert(!Control(232,0x996ef6ce,2,0));
static_assert(!CanSave(true) && CanSave(false));
static_assert(Key(-100,100,101)!=Key(100,-100,101));
static_assert(UniformCover(1.1,0.8,1.3)==0.8);
static_assert(RockAspect(1.,1.2,1.7));
static_assert(!RockAspect(1.,1.2,2.1));
static_assert(FernChance(.8,.1,.1,.1,10.,10.)>FernChance(.2,.7,.6,.1,10.,10.));
static_assert(FernChance(.9,.1,.1,.41,10.,10.)==0.);
static_assert(FernChance(.9,.1,.1,.1,1.,10.)==0.);
static_assert(FernChance(.9,.1,.1,.1,10.,.1)==0.);
static_assert(FernChance(.9,.1,.8,.1,10.,10.)==0.);
static_assert(FernPatchSize(22)>=3 && FernPatchSize(22)<=6);
static_assert(LivingFernChance(.8,.1,.1,.1,10.,10.)>FernChance(.8,.1,.1,.1,10.,10.));
static_assert(LivingFernChance(.9,.1,.1,.53,10.,10.)==0.);
static_assert(LivingFernChance(.9,.1,.1,.1,1.,10.)==0.);
static_assert(LivingFernChance(.9,.1,.1,.1,10.,.1)==0.);
static_assert(LivingFernPatchSize(22)>=9 && LivingFernPatchSize(22)<=16);
static_assert(BloomChance(.8,.7,.1,.1,10.,10.)>BloomChance(.8,.1,.1,.1,10.,10.));
static_assert(CoverChance(.8,.1,.1,.2,10.,10.,.8,.8)>CoverChance(.2,.8,.6,.2,10.,10.,.2,.8));
static_assert(CoverChance(.8,.1,.1,.2,10.,10.,.8,.9)>CoverChance(.8,.1,.1,.2,10.,10.,.8,.1));
static_assert(CoverChance(.8,.1,.1,.49,10.,10.,.8,.9)==0.);
static_assert(CoverChance(.8,.1,.1,.2,2.7,10.,.8,.9)==0. && CoverChance(.8,.1,.1,.2,10.,2.7,.8,.9)==0.);
static_assert(CoverChance(.8,.1,.72,.2,10.,10.,.8,.9)==0.);
static_assert(CoverSpecies(.8,.1,.9,.2)==CoverRole::Fern);
static_assert(CoverSpecies(.8,.9,.1,.01)==CoverRole::Bloom);
static_assert(CoverSpecies(.4,.8,.2,.8)==CoverRole::Grass);
static_assert(CoverJitter(CoverKey(-5,-17,204))>=.18 && CoverJitter(CoverKey(-5,-17,204))<.82);
static_assert(CoverKey(-1,4,204)!=CoverKey(0,4,204) && CoverKey(-1,4,204)!=CoverKey(-1,4,205));
static_assert(PebbleChance(.8,.3,10.,10.)>PebbleChance(.1,.3,10.,10.));
static_assert(PebbleChance(.8,.6,10.,10.)==0. && PebbleChance(.8,.3,1.,10.)==0. && PebbleChance(.8,.3,10.,1.)==0.);
static_assert(PebblePatchSize(22)>=2 && PebblePatchSize(22)<=5);
static_assert(PebbleDiameterCm(22)>=5. && PebbleDiameterCm(22)<=15.);
int main() {
    std::array<unsigned,9> variants{};
    // Exercise full synthetic +/-512m footprint, no dependency on traversal order.
    for (int X=-51200;X<=51200;X+=317) for (int Y=-51200;Y<=51200;Y+=293) {
        auto K=Key(X,Y,202); auto H=Mix(K); assert(H==Mix(K)); ++variants[H%variants.size()];
    }
    for (auto n:variants) assert(n>10000);
    unsigned rich=0,open=0,lo=0,hi=0;
    for(int y=-8;y<8;++y)for(int x=-8;x<8;++x)
    {
        unsigned r=0,o=0;
        for(int j=0;j<12;++j)for(int i=0;i<12;++i)
        {
            const int u=x*12+i,v=y*12+j;
            const auto seed=CoverKey(u,v,204);
            const double px=u+CoverJitter(seed^0x231ull),py=v+CoverJitter(seed^0x47full);
            assert(std::floor(px)==u && std::floor(py)==v);
            const double roll=Unit(seed^0xa1fULL);
            if(roll<CoverChance(.8,.1,.1,.2,10.,10.,.8,.8))++r;
            if(roll<CoverChance(.4,.8,.2,.2,10.,10.,.1,.45))++o;
            if(roll<CoverChance(.8,.1,.1,.2,10.,10.,.8,.1))++lo;
            if(roll<CoverChance(.8,.1,.1,.2,10.,10.,.8,.9))++hi;
        }
        rich+=std::min(r,CoverTileBudget);open+=std::min(o,CoverTileBudget);
    }
    assert(rich>2*open && open>1000 && rich<=16*16*CoverTileBudget && hi>3*lo);
    std::printf("PASS dense shelter vs open cover: %u vs %u synthetic offers, patch contrast %u:%u\n",rich,open,hi,lo);
    std::printf("PASS control identity, save boundary, envelope helpers, variant spread=%u..%u\n",*std::min_element(variants.begin(),variants.end()),*std::max_element(variants.begin(),variants.end()));
}
