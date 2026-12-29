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
    assert(s.stock.core.joules==300&&s.lamp==300&&!act("bind"));
    auto data=s.save();
    Session land;assert(land.readExtension(data,31,1)&&land.lamp==300);
    assert(!land.readExtension(data,31,2)&&!land.readExtension(data,32,1)&&land.save()==data);
    assert(land.readExtension({},31,2)&&!land.awake&&land.log.empty()&&land.stock.graph.World==2);
    auto corrupt=data;corrupt.replace(corrupt.find("101"),3,"102");
    assert(!s.restore(corrupt)&&s.save()==data);
    assert(s.restore(data)&&s.restore(data)&&!s.restore("AE2")&&!s.restore(data.substr(0,data.size()-1)));
    assert(s.save()==data&&act("advance 59")&&s.lamp==5&&act("advance 1")&&!s.lamp);
    assert(act("advance 1000000000")&&s.stock.core.joules==300&&act("unbind")&&act("stow")&&act("disassemble"));
    assert(s.bench.wood.Count==2&&act("recharge")&&s.stock.core.joules==600&&s.reserve==900);
    assert(act("gather 102")&&act("shape")&&!act("assemble")&&act("cancel")&&s.bench.wood.Count==3);
    assert(act("shape")&&act("mount")&&act("wind")&&act("grip")&&act("assemble"));
    assert(s.shaft==102&&act("equip")&&act("light"));
    assert(act("wet")&&!act("aim")&&act("dry shaft")&&act("crack")&&!act("aim")&&act("replace"));
    assert(act("loosen")&&!act("aim")&&s.winding.sample(5).phase==45&&act("tighten")&&act("aim"));
    assert(s.restore(s.save())&&s.aiming&&s.stock.core.joules==600);
    std::cout<<"PASS custody, authority, receipt, depletion, recovery\n";
}
