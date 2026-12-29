#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach r;
    auto& m=r.model;auto& w=m.works;auto& rail=w.rail;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2],std::ios::binary);
        assert(in&&r.read({std::istreambuf_iterator<char>(in),{}},11,12,13,14));
        assert(rail.stop==1&&!rail.direction&&m.stock.parent(307)==54);
        assert(!r.command("depart")&&r.command("close breaker")&&r.command("depart"));
        assert(r.tick(3000)&&rail.stop==4&&r.command("unload cart")&&m.stock.parent(307)==306);
        std::cout<<"PASS cold latched freight car and single destination transfer\n";
        return 0;
    }
    assert(r.open(11,12,13,14,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel","equip",
                  "feed","advance 14","bank soil","fit track","load cart"})assert(r.command(cmd));
    assert(!r.command("depart")&&rail.rightN>8&&!r.command("mark pad"));
    assert(r.command("trim cart")&&rail.rightN<8&&r.command("stow"));
    auto start=w.buffer;
    assert(r.command("depart")&&r.tick(1000)&&rail.stop==1&&r.bytes().empty());
    int swept=0;
    assert(r.interlock([&](int from,int to){++swept;return to==from+1&&to!=3;}));
    assert(swept==2&&!rail.direction&&rail.stop==1&&m.stock.parent(307)==54);
    assert(!r.clearRoute(0,[](int,int){return true;}));
    assert(r.tick(500000)&&rail.stop==1&&r.command("depart"));
    assert(r.command("open breaker")&&r.tick(10000000)&&rail.stop==1&&!r.command("unload cart"));
    assert(std::abs(start-w.buffer-rail.potential()-rail.driveHeat)<1e-9);
    if(argc==3){
        auto data=r.bytes();assert(!data.empty());
        std::ofstream out(argv[2],std::ios::binary);out<<data;out.close();assert(out);return 0;
    }
    assert(r.command("close breaker")&&r.command("obstruct")&&!r.command("depart")&&r.command("clear track"));
    assert(r.command("depart")&&r.tick(3000)&&rail.stop==4);
    assert(w.buffer==start-8&&std::abs(rail.brakeHeat-2.943)<1e-9);
    assert(std::abs(start-w.buffer-rail.brakeHeat-rail.driveHeat)<1e-9);
    assert(r.command("unload cart")&&!r.command("unload cart")&&r.command("mark pad")&&r.command("send parcel"));
    assert(m.stock.parent(307)==305&&!r.command("send parcel")&&r.command("reverse cart"));
    w.buffer=0;assert(r.tick(1000)&&rail.stop==4&&!rail.direction);
    std::cout<<"PASS 8 J arch crossing, brake "<<rail.brakeHeat<<" J, blocked track, power gap and custody\n";
}
