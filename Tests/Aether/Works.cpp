#include "Aether/Reach.h"
#include <fstream>
#include <iostream>
#include <cassert>
using namespace Aether;
static Reach ready(){
    Reach r;
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","equip","fit wheel","feed"})
        assert(r.command(c));
    return r;
}
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="read"){
        Reach r;std::ifstream in(argv[2],std::ios::binary);
        assert(in&&r.read({std::istreambuf_iterator<char>(in),{}},31,32,33,34));
        const auto& m=r.model;
        assert(m.works.upperG==5000&&m.stock.parent(52)==53&&m.stock.parent(307)==306);
        assert(!r.command("gate")&&r.command("release brake")&&r.command("gate"));
        assert(m.works.cycles==1&&m.site.pondG==5000&&!r.command("gate"));
        std::cout<<"PASS cold mill, locked gate, cargo and one water receipt\n";
        return 0;
    }
    auto r=ready();
    auto& m=r.model;
    auto& w=m.works;auto& s=m.site;auto& dc=s.dc;
    auto rejected=[&](const char* cmd){
        auto before=m.save();auto stock=m.stock.graph.Revision;
        assert(!r.command(cmd)&&before==m.save()&&stock==m.stock.graph.Revision&&w.water(s)==5000);
    };
    rejected("fit wheel");rejected("pump");rejected("natural");
    assert(r.tick(1000)&&w.buffer==15&&m.stock.core.joules==585&&r.command("cancel"));
    assert(r.command("bank soil"));rejected("pump");assert(w.buffer==5&&s.pondG==5000);
    assert(r.command("feed")&&r.tick(13000)&&w.buffer==200&&m.stock.core.joules==390);
    assert(r.command("pump")&&w.upperG==5000&&s.pondG==0&&r.command("brake"));
    rejected("gate");rejected("lift water");rejected("heater");
    assert(r.command("mark pad")&&r.command("close pad"));rejected("send parcel");
    assert(r.command("open pad")&&r.command("block pad"));rejected("mark pad");
    assert(r.command("clear pad")&&r.command("mark pad")&&r.command("send parcel"));
    rejected("send parcel");
    assert(m.stock.parent(307)==306&&r.command("stow")&&!r.bytes().empty());
    if(argc==3){
        std::ofstream out(argv[2],std::ios::binary);out<<r.bytes();out.close();assert(out);return 0;
    }
    assert(r.command("release brake"));
    auto id=m.log.size()+1;
    assert(r.command("gate")&&m.submit(id,"gate").ok&&w.cycles==1&&s.pondG==5000);
    assert(std::abs(dc.cell.StoredJ-21.6)<1e-8);
    assert(std::abs(210-w.buffer-w.wasteJ-dc.cell.StoredJ-dc.heat)<1e-8);
    std::cout<<"PASS race "<<Works::potential<<" J, shaft "<<dc.input<<" J, stored "<<dc.cell.StoredJ
             <<" J, combined pump and wheel loss "<<w.wasteJ-60<<" J\n";
    rejected("gate");
    assert(r.command("fridge")&&w.foodHeat==80&&w.heatRoom==30);
    assert(r.command("greenhouse")&&r.command("plant")&&s.plot.VolumeCm3==12&&w.water(s)==5000);
    rejected("plant");rejected("pump");
    assert(r.command("bell")&&s.vibrationJ==10);rejected("bell");
    assert(r.command("image")&&s.projection==20);rejected("image");
    assert(r.tick(20000)&&!s.projection&&!s.vibrationJ);
    r=ready();assert(r.tick(14000)&&r.command("stow"));
    assert(r.command("bank soil")&&r.command("raise weight"));rejected("release weight");
    assert(r.command("shield")&&r.command("release weight")&&std::abs(w.reaction-std::sqrt(1000.))<1e-8);
    assert(!w.weightJ&&!s.wardJ);rejected("release weight");
    assert(r.command("lift water")&&s.sphereG==1000&&r.command("lower water"));
    assert(r.command("ice lid")&&s.iceG==1000&&s.sinkJ==66000&&r.command("test sled"));
    rejected("natural");assert(r.tick(22000)&&!s.crossing&&w.water(s)==5000);
    assert(r.tick(38000)&&!s.iceG&&s.sinkJ==400000);
    assert(r.command("induce")&&r.command("thermostat")&&r.command("disconnect probe"));
    auto energy=dc.cell.StoredJ;
    assert(r.tick(5000)&&dc.cell.StoredJ==energy&&r.command("attach probe"));
    assert(r.tick(2000)&&s.waterHeatJ==10&&r.command("heater")&&s.waterHeatJ==20);
    assert(r.command("cool bath")&&s.waterHeatJ==0);
    r=ready();assert(r.tick(14000)&&r.command("ember"));rejected("ember");
    assert(r.command("dry cloth")&&r.command("collect dew")&&s.runoffG==1&&s.fireJ==2530);
    rejected("dry cloth");
    std::cout<<"PASS field heat, cold store, plant, thaw catch, vibration, shield reaction, optical expiry and disconnected probe\n";
}
