#include "Aether/Reach.h"
#include "Driftwood/Hydrostatics.h"
#include <fstream>
#include <cassert>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream input(argv[2],std::ios::binary);
        Reach restored;
        assert(input&&restored.read({std::istreambuf_iterator<char>(input),{}},11,12,13,14));
        assert(restored.model.stock.parent(41)==48&&restored.model.stock.core.joules==317);
        assert(restored.command("uncouple")&&restored.command("disassemble"));
        assert(restored.model.inventory(true).Total==4&&restored.model.stock.parent(41)==9);
        std::cout<<"PASS cold world return, exact socket and four archived custody events\n";
        return 0;
    }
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
    assert(next.read(data,11,12,13,14)&&next.tick(500000,false)&&next.bytes()==data);
    assert(next.command("equip")&&next.command("gust")&&next.tick(3001,false)&&next.model.lamp==200);
    assert(next.command("stow"));
    auto paused=next.bytes();
    assert(!paused.empty()&&next.read(paused,11,12,13,14)&&next.model.lamp==200);
    assert(!next.read(std::string(32749,'x'),11,12,13,14)&&next.bytes()==paused);
    assert(next.read(data,11,12,13,14)&&next.tick(1)&&next.model.lamp==195);
    assert(next.read(data,11,12,13,14)&&next.tick(39001)&&!next.model.lamp);
    assert(next.model.stock.complete(101)&&next.model.stock.core.joules==300);
    assert(next.command("natural")&&!next.command("equip")&&next.command("awakening"));
    assert(next.model.inventory(false).Status==Quartermaster::HistoryStatus::Denied);
    assert(next.model.inventory(true).Total==3&&next.command("unbind"));
    assert(!next.command("crank")&&next.command("couple")&&!next.command("crank",{false}));
    auto& world=next.model;
    const auto op=world.log.size()+1;
    assert(next.command("crank")&&world.submit(op,"crank").ok&&!world.submit(op,"uncouple").ok);
    assert(world.stock.core.joules==317);
    const auto& dc=world.site.dc;
    assert(std::abs(dc.input-dc.heat-dc.cell.StoredJ-17)<1e-8);
    if(argc==3&&std::string(argv[1])=="write"){
        std::ofstream out(argv[2],std::ios::binary);out<<next.bytes();out.close();assert(out);return 0;
    }
    assert(next.command("uncouple")&&next.command("equip")&&next.command("gust")&&next.tick(3000));
    auto sail=[](double speed){
        Driftwood::Hull hull;Driftwood::State state;Driftwood::Load l{hull,state,.01};
        l.r.volume=.1;l.sail({true},{speed,0,0},{});return l.r.airForce.length();
    };
    const auto open=next.wind({0,0,0},{2,0,0},1,0,3),shelter=next.wind({0,0,0},{2,0,0},0,0,3);
    assert(open&&shelter&&open->x==7&&shelter->x==2&&sail(open->x)>sail(shelter->x));
    const auto exposedLean=reedLean(open->x,open->y,.8),coveredLean=reedLean(shelter->x,shelter->y,.8);
    assert(exposedLean.x>coveredLean.x&&coveredLean.x>0&&reedLean(0,0,.8).x==0);
    assert(reedLean(-1,0,.8).x<0&&reedLean(0,70,1).y==42&&reedLean(NAN,0,.8).x==0);
    std::cout<<"PASS Verdant local reed lean "<<exposedLean.x<<" vs "<<coveredLean.x<<" deg\n";
    assert(!next.wind({31,0,0},{},1,0,3)&&!next.wind({},{},1.01,0,3));
    assert(next.command("stow")&&!next.wind({},{},1,0,3)&&next.command("equip"));
    assert(next.command("updraft")&&next.command("stow")&&next.tick(10000));
    const auto column=next.wind({0,0,20},{2,0,0},.5,0,16);
    assert(column&&column->z>1.99&&column->z<=2&&next.tick(10000)&&!next.wind({},{},1,0,26));
    std::cout<<"PASS Driftwood sail "<<sail(open->x)<<" vs "<<sail(shelter->x)<<" N, sheltered column "<<column->z<<" m/s\n";
    std::cout<<"PASS survey, field stock, no practice grants, stable host, 20999 ms save and exact 60 s depletion\n";
}
