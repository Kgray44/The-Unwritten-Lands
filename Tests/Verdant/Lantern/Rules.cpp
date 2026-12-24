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
    std::printf("PASS control identity, save boundary, envelope helpers, variant spread=%u..%u\n",*std::min_element(variants.begin(),variants.end()),*std::max_element(variants.begin(),variants.end()));
}
