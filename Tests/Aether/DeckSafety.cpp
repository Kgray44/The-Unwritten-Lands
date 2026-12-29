#include "Aether/FirstLight.h"
#include "Aether/Leaves.h"
#include <cassert>
#include <fstream>
#include <iostream>

int main(){
    using namespace Aether;
    Session base;
    auto act=[](Session& s,const std::string& c){return s.submit(s.log.size()+1,c).ok;};
    for(auto c:{"awakening","prepared","rig deck"})assert(act(base,c));
    auto blocked=base;
    assert(act(blocked,"whispers")&&!act(blocked,"board deck 100"));
    Session world(1,2,3);
    assert(act(world,"awakening")&&act(world,"bank")&&!act(world,"rig deck"));
    auto loaded=base;
    assert(act(loaded,"load")&&act(loaded,"load")&&loaded.stock.parent(301)==300);
    assert(!act(loaded,"board deck 110")&&!loaded.deck.busy());
    assert(act(loaded,"trim")&&act(loaded,"board deck 110")&&!act(loaded,"walk fore"));
    assert(loaded.deck.fore==0&&loaded.stock.parent(301)==300&&!act(loaded,"unload"));
    assert(act(loaded,"lost footing")&&act(loaded,"unload")&&act(loaded,"unload")&&!act(loaded,"unload"));
    int checks=0;
    for(int kg=40;kg<=140;++kg){
        auto s=base;
        assert(act(s,"board deck "+std::to_string(kg))&&act(s,"launch ship"));
        assert(!act(s,"fly left")&&!act(s,"invite beam")&&!act(s,"recharge"));
        auto split=s;
        assert(act(s,"fly aft")&&act(split,"fly aft"));
        assert(act(split,"advance 1")&&split.deck.east()==-.5);
        auto failed=split;
        assert(act(failed,"lost footing")&&failed.deck.x==0&&!failed.deck.busy());
        assert(std::abs(failed.lift.source+failed.deck.heat-2500)<1.e-8);
        assert(act(split,"advance 1")&&act(s,"advance 2"));
        assert(s.deck.x==-1&&s.lift.source==split.lift.source&&s.deck.heat==split.deck.heat);
        assert(act(s,"advance 1000000000")&&!s.deck.aloft&&act(s,"leave deck"));
        const auto image=s.save();
        Session cold;
        assert(cold.restore(image)&&cold.save()==image&&!cold.deck.busy()&&cold.deck.x==-1);
        assert(!cold.restore(image.substr(0,image.size()-2))&&cold.save()==image);
        assert(std::abs(s.lift.source+s.deck.heat-2500)<1.e-7);++checks;
    }
    std::cout<<"PASS "<<checks<<" mass cases, interrupted transit, clamp, source exhaustion, weighted trim and torn journal\n";
}
