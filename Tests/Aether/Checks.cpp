#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Session s;
    auto act=[&](std::string c){return s.submit(s.log.size()+1,c,{},practiceActor(c)).ok;};
    assert(!act("cast")&&!s.bench.fit(100));
    for(auto c:{"awakening","bank","inspect","sketch","recover","gather 101","assemble","equip","light","aim"})assert(act(c));
    auto id=s.log.size()+1;
    assert(!s.submit(id,"cast",{false}).ok&&!s.submit(id,"cast",{},10).ok);
    assert(act("cast")&&s.submit(id,"cast").ok&&!s.submit(id,"cancel").ok);
    assert(!s.submit(id+1,"invite",{true,true,true,1}).ok&&!s.submit(id+2,"invite").ok);
    assert(act("invite")&&!s.submit(id+2,"accept",{},9).ok&&act("decline")&&act("steer")&&act("bind"));
    assert(s.core==300&&s.lamp==300&&!act("bind"));
    auto data=s.save();
    auto corrupt=data;corrupt.replace(corrupt.find("101"),3,"102");
    assert(!s.restore(corrupt)&&s.save()==data);
    assert(s.restore(data)&&s.restore(data)&&!s.restore("AE2")&&!s.restore(data.substr(0,data.size()-1)));
    assert(s.save()==data&&act("advance 59")&&s.lamp==5&&act("advance 1")&&!s.lamp);
    assert(act("advance 1000000000")&&s.core==300&&act("unbind")&&act("stow")&&act("disassemble"));
    assert(s.bench.wood.Count==3&&act("recharge")&&s.core==600&&s.reserve==900);
    std::cout<<"PASS custody, authority, receipt, depletion, recovery\n";
}
