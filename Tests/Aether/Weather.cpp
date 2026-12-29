#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Session s;
    auto act=[&](const char* c){return s.submit(s.log.size()+1,c).ok;};
    assert(act("awakening")&&act("prepared")&&act("equip")&&act("permit"));
    const auto base=s.save();
    for(auto medium:{"timber","pond","snow","rain","windward"}){
        assert(s.restore(base)&&act(medium)&&act("protect")&&!act("kindle")&&s.stock.core.joules==600);
        assert(act("permit")&&act("kindle")&&s.stock.core.joules==500);
        auto& w=s.site;
        assert(w.fireJ+w.fuelJ+w.heatJ+w.waterHeatJ+w.snowHeatJ==5000);
        assert(w.rainG+w.snowG+w.runoffG==4);
    }
    assert(s.restore(base)&&act("snow"));
    for(int i=0;i<4;++i)assert(act("kindle"));
    assert(s.site.snowHeatJ==66&&s.site.runoffG==1&&s.site.snowG==1);
    assert(act("timber")&&act("kindle")&&act("dry")&&act("condense")&&!act("condense"));
    assert(s.site.sinkJ==397550&&s.site.fireJ==2530);
    assert(s.restore(base)&&act("pond")&&act("kindle")&&!act("freeze")&&act("cool")&&act("freeze"));
    assert(act("cross")&&act("advance 20")&&s.site.crossing);
    auto save=s.save();
    assert(act("advance 2")&&!s.site.crossing&&!act("cross")&&act("advance 38"));
    assert(s.site.pondG==5000&&s.site.sinkJ==399900);
    assert(s.restore(save)&&act("advance 1000000000")&&s.site.sinkJ==399900&&!s.site.crossing);
    std::cout<<"PASS thermal receivers, 334 J snow melt, 2450 J cloth evaporation, thaw and sled catch\n";
}
