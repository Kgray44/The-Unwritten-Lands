#include "Aether/Reach.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Shore site,again;
    auto sample=[](BankPoint p){return SurveyPoint{true,p.x>=480,p.x>=480?0:25};};
    assert(!survey({},10,[](auto){return SurveyPoint{};},site));
    assert(survey({},16,sample,site)&&survey({},16,sample,again)&&site==again);
    Reach trip;
    assert(trip.open(11,12,13,14,site));
    auto& m=trip.model;
    assert(!trip.command("prepared")&&!trip.command("recharge")&&!trip.command("gift staff"));
    assert(!trip.command("inspect",{false})&&!trip.command("inspect",{true,false}));
    assert(trip.command("inspect")&&trip.command("sketch")&&trip.command("recover")&&!trip.command("recover"));
    assert(trip.command("gather 101")&&trip.command("assemble")&&trip.command("equip"));
    assert(trip.command("light")&&trip.command("aim")&&!trip.command("cast",{false}));
    assert(trip.command("cast")&&trip.command("steer")&&!trip.command("bind",{true,true,false}));
    assert(trip.command("bind")&&!trip.command("bind")&&trip.bytes().empty());
    assert(trip.tick(20999)&&m.lamp==200&&trip.command("stow"));
    auto data=trip.bytes();assert(!data.empty());
    Reach next;
    assert(!next.read(data,11,12,13,15)&&!next.read(data,11,12,14,14)&&!next.read(data,10,12,13,14));
    assert(next.read(data,11,12,13,14)&&next.tick(1)&&next.model.lamp==195);
    assert(next.read(data,11,12,13,14)&&next.tick(39001)&&!next.model.lamp);
    assert(next.model.stock.complete(101)&&next.model.stock.core.joules==300);
    assert(next.command("natural")&&!next.command("equip")&&next.command("awakening"));
    std::cout<<"PASS survey, field stock, no practice grants, stable host, 20999 ms save and exact 60 s depletion\n";
}
