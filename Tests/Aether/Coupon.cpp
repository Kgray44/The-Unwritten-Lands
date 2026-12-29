#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Coupon c;
    for(auto w:Coupon::woods)for(auto stone:Coupon::stones){
        assert(c.read(std::string(w.name)+" "+stone.name+" light fresh 0 60"));
        assert(c.watts==stone.watts&&c.loss>=0&&std::abs(c.watts-c.loss-c.useful)<1e-10);
    }
    auto read=[&](const std::string& args){assert(c.read(args));return c.useful;};
    const auto cherry=read("cherry natural light fresh 0 5");
    assert(cherry==4.5&&c.grams==720&&read("ash natural light fresh 0 5")<cherry);
    const auto ash=read("ash natural air fresh 0 5");
    assert(read("cherry natural air fresh 0 5")<ash);
    const auto willow=read("willow natural water fresh 0 5");
    assert(read("oak natural water fresh 0 5")<willow);
    const auto oak=read("oak natural hold fresh 0 5");
    assert(read("ash natural hold fresh 0 5")<oak);
    assert(!c.read("ash natural hold fresh 91 5"));
    Session s;
    auto act=[&](const char* v){return s.submit(s.log.size()+1,v).ok;};
    for(auto v:{"awakening","prepared","inspect","sketch","equip"})assert(act(v));
    assert(!act("drive ash lightning air fresh 0 60")&&s.stock.core.joules==600);
    assert(act("drive willow fossil water ancient 0 60")&&s.stock.core.joules==596);
    assert(s.restore(s.save())&&s.couponOutput+s.couponHeat==4&&s.elapsed==1);
    std::cout<<"PASS 63 Artisan coupon pairings, rate clipping and paid one-second drive\n";
}
