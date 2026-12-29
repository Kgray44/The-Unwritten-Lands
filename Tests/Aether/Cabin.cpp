#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach r;
    auto& s=r.model;auto& w=s.works;auto& car=w.rail;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2],std::ios::binary);
        assert(in&&r.read({std::istreambuf_iterator<char>(in),{}},11,12,13,14));
        assert(car.vertical&&car.stop==4&&!car.direction&&s.stock.parent(307)==54);
        assert(!r.command("unload cart")&&!r.command("natural")&&!r.command("restore track"));
        const auto before=w.buffer;
        assert(r.command("lower cabin")&&r.tick(4000)&&car.docked()&&w.buffer==before);
        assert(std::abs(car.brakeHeat-29.43)<1e-8&&std::abs(car.driveHeat-14.57)<1e-8);
        assert(r.command("unload cart")&&!r.command("unload cart")&&s.stock.parent(307)==305);
        assert(r.command("restore track")&&r.command("natural"));
        std::cout<<"PASS cold cabin 2 m, 29.43 J passive brake and one parcel\n";return 0;
    }
    assert(r.open(11,12,13,14,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel","equip",
                  "feed","advance 14","bank soil","fit track","stow"})assert(r.command(cmd));
    assert(!r.command("rig cabin")&&r.command("open breaker")&&r.command("rig cabin"));
    assert(r.command("load cart")&&r.command("close breaker")&&!r.command("depart"));
    assert(!r.command("raise cabin")&&r.command("trim cart")&&!r.command("raise cabin",{false}));
    assert(Incline::weather(5,0,0)&&!Incline::weather(5,0,1)&&!Incline::weather(NAN,0,0));
    auto low=r;low.model.works.buffer=11;
    assert(low.command("raise cabin")&&low.tick(4000)&&low.model.works.rail.stop==1);
    assert(low.command("lower cabin")&&low.tick(1000)&&!low.model.works.buffer);
    auto initial=w.buffer;
    assert(r.command("raise cabin")&&r.bytes().empty()&&r.tick(1000));
    assert(r.interlock([](int,int to){return to<3;})&&!car.direction&&car.stop==1);
    assert(!r.command("unload cart")&&r.command("raise cabin")&&r.tick(3000));
    assert(car.stop==4&&car.vertical&&!car.direction&&w.buffer==initial-44);
    assert(r.command("open breaker")&&!r.command("send parcel"));
    std::cout<<"PASS cabin lift, 44 J, "<<car.potential()<<" J stored, "<<car.driveHeat<<" J loss\n";
    if(argc==3){auto bytes=r.bytes();assert(!bytes.empty());std::ofstream(argv[2],std::ios::binary)<<bytes;}
}
