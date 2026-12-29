#include "Aether/Reach.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Reach bank;
    assert(bank.open(7,8,9,10,{{},{300,0,0},{300,80,0},{440,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","equip","fit wheel","feed","advance 14"})
        assert(bank.command(c));
    const auto valid=Exposure::measured(0,0);
    assert(valid&&!Exposure::measured(NAN,0)&&!Exposure::measured(0,1.1)&&!Exposure::measured(INFINITY,0));
    auto shot=[&](const char* aim,double wind,double rain){
        auto r=bank;
        auto& m=r.model;
        auto before=m.save();
        auto event=Exposure::measured(wind,rain)->stamp(aim);
        Focus denied;denied.allowed=false;
        assert(!r.command(event,denied)&&!r.command(event,{false})&&!r.command(event,{true,false}));
        assert(!r.command("exposure basin 8001 0")&&!r.command("cinder basin")&&before==m.save());
        assert(r.command(event)&&m.works.buffer==100&&!r.command(event));
        assert(r.command("stow"));
        auto data=r.bytes();
        assert(!data.empty()&&r.read(data,7,8,9,10));
        return r;
    };
    auto fire=shot("hearth",0,0);
    assert(fire.model.site.fireJ==4990&&fire.model.site.fuelJ==0);
    auto wet=shot("hearth",0,1);
    assert(wet.model.site.fireJ==0&&wet.model.works.packet.rainHeat==80&&wet.model.site.runoffG==1);
    assert(wet.model.works.wasteJ==20&&wet.model.site.fuelJ==4900);
    auto pond=shot("basin",0,0);
    assert(pond.model.site.waterHeatJ==90&&pond.model.works.wasteJ==10);
    auto miss=shot("basin",9,0);
    assert(miss.model.works.packet.missed&&miss.model.works.wasteJ==100&&!miss.model.site.waterHeatJ);
    auto snow=shot("snow",0,0);
    assert(snow.command("equip")&&snow.tick(1000)&&snow.command(valid->stamp("snow")));
    assert(snow.command("feed")&&snow.tick(14000));
    assert(snow.command(valid->stamp("snow"))&&snow.tick(1000)&&snow.command(valid->stamp("snow")));
    assert(snow.model.site.snowG==1&&snow.model.site.snowHeatJ==26&&snow.model.site.runoffG==1);
    auto shower=Exposure::measured(0,1)->stamp("dome");
    assert(!bank.command(shower)&&bank.command("shield")&&bank.command(shower));
    assert(bank.model.works.packet.divertedG==1&&bank.model.site.wardJ==40);
    assert(!bank.command(valid->stamp("dome")));
    std::cout<<"PASS 100 J packet, 90 J basin, 80 J rain, "<<miss.model.works.packet.drift
             <<" m drift, 1 g melt plus 26 J, garden drain and authority gates\n";
}
