#include "Aether/Channel.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
static Reach ready(){
    Reach r;
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","fit wheel"})assert(r.command(c));
    assert(Turbine::run(r,{},[](auto take){return take(Confluence::Stroke{0,1,13501,321});},true).ok);
    for(auto c:{"advance 1","equip","pulse slow","advance 1","pulse even","advance 1","pulse quick","sketch even","advance 1"})
        assert(r.command(c));
    return r;
}
static void finish(Reach& r){
    auto& m=r.model;
    auto& k=m.spray;
    auto& w=m.works;
    assert(r.millis==499&&k.left==6&&w.basinMl==400&&!r.command("ring cup"));
    auto paused=r;
    const auto parked=paused.bytes();
    assert(paused.tick(100000,false)&&paused.model.works.basinMl==400);
    assert(!parked.empty()&&paused.bytes()==parked);
    assert(paused.command("natural")&&paused.command("awakening")&&!paused.model.spray.left);
    for(auto c:{"brake","disconnect probe","stop spray"}){
        auto off=r;
        assert(off.command(c)&&!off.model.spray.left&&off.tick(999999)&&off.model.works.basinMl==400);
    }
    auto split=r;
    for(int i=0;i<5501;++i)assert(split.tick(1));
    assert(r.tick(5501)&&!k.left&&w.headerMl==12501&&split.model.spray.springJ==k.springJ);
    assert(r.command("ring cup")&&m.site.vibrationJ==1&&!r.command("ring cup")&&k.struckJ==1);
    assert(r.command("advance 1")&&!m.site.vibrationJ&&r.command("equip"));
    auto empty=r;
    empty.model.stock.core.joules=0;
    assert(!empty.command("return spray")&&empty.model.works.basinMl==1000);
    for(int i=0;i<5;++i){
        assert(r.command("return spray")&&!r.command("return spray")&&r.command("advance 1"));
    }
    assert(!r.command("return spray")&&w.balanced()&&w.headerMl==13501&&!w.basinMl);
    assert(m.stock.core.joules==587&&k.paidJ==5&&k.passedMl==k.raisedMl);
    assert(std::abs(k.dropJ-k.liftJ)<1.e-10&&std::abs(k.heatJ+k.springJ+k.struckJ-5.)<1.e-10);
    assert(r.command("fan spray")&&r.command("advance 1000000")&&w.basinMl==2000&&!r.command("ring cup"));
    assert(r.command("stow"));
    Reach cold;
    assert(cold.read(r.bytes(),31,32,33,34)&&cold.model.spray.paidJ==5);
    std::cout<<"PASS Kingfisher 1 L round trip, lift "<<k.liftJ<<" J, spring "<<k.springJ<<" J, fan below lip\n";
}
static void pressure(){
    Works w;
    w.installed=true;w.headerMl=1000;w.divertedMl=1000;w.fallMm=12000;
    Kingfisher k;
    assert(!k.start(w,-1,0)&&!k.start(w,100,-100)&&!k.start(w,0,0));
    for(int cycle=0;cycle<25;++cycle){
        assert(k.start(w,200,0));
        k.run(w,10,0);
        assert(!w.headerMl&&w.basinMl==1000&&w.balanced()&&!k.left);
        assert(!k.pump(w,8,100)&&!k.pump(w,15,8));
        // 12 m fall. Even 100 mL would exceed the 15 W regulator.
        for(int i=0;i<20;++i)assert(k.pump(w,15,9)==9);
        assert(w.headerMl==1000&&!w.basinMl&&w.balanced());
    }
    assert(k.paidJ==4500&&k.springJ==6.&&k.passedMl==25000&&k.raisedMl==25000);
    assert(std::abs(k.liftJ-k.dropJ)<1.e-8&&std::abs(k.paidJ-k.springJ-k.heatJ)<1.e-8);
    w.basinMl=30000;w.divertedMl=31000;
    assert(!k.start(w,100,0));
    std::cout<<"PASS pressure limit, saturated spring, 25 cycles, residual "<<k.paidJ-k.springJ-k.heatJ<<" J\n";
}
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="read"){
        Reach r;
        std::ifstream f(argv[2]);
        std::string data{std::istreambuf_iterator<char>(f),{}};
        assert(!r.read(data,31,32,33,35)&&!r.read(data.substr(0,data.size()-1),31,32,33,34));
        assert(r.read(data,31,32,33,34));finish(r);return 0;
    }
    pressure();
    auto r=ready();
    auto& m=r.model;
    const auto n=m.log.size()+1;
    Focus stale;stale.expectedCore=m.stock.core.revision+1;
    assert(!r.command("spire spray",stale)&&!r.command("spire spray",{false}));
    assert(!m.submit(n,"spire spray",{},10).ok&&m.stock.core.joules==594);
    auto limit=r;
    auto& w=limit.model.works;
    w.divertedMl=w.headerMl=350;
    // Isolate the water owner's reservation threshold.
    Kingfisher k;
    assert(k.start(w,100,100));k.run(w,10000,100);
    assert(w.headerMl==150&&w.basinMl==200&&!k.left&&w.balanced());
    assert(r.command("spire spray")&&m.submit(n,"spire spray").ok&&!m.submit(n,"fan spray").ok);
    assert(!r.command("fan spray")&&m.stock.core.joules==592&&r.command("stow")&&r.tick(4499));
    if(argc==3)std::ofstream(argv[2])<<r.bytes();
    finish(r);
}
