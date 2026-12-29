#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach t;
    auto& m=t.model;
    std::string saved;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2],std::ios::binary);
        saved.assign(std::istreambuf_iterator<char>(in),{});
    }else{
        assert(!t.holdsLantern(true));
        assert(t.open(11,12,13,14,{{},{260,0,0},{260,80,0},{440,0,0}}));
        for(auto c:{"prepared","recharge","reserve ink","rig hull","guide ink","gift staff"})
            assert(!t.command(c));
        assert(!m.stock.parent(422)&&!m.stock.parent(103)&&!m.stock.parent(825));
        for(auto c:{"inspect","sketch","recover","gather 101","assemble","equip","light","aim","cast","steer","bind","stow"})
            assert(t.command(c));
        assert(t.tick(20000)&&m.lamp==200&&t.holdsLantern(false)&&t.holdsLantern(true));
        assert(t.command("natural")&&t.tick(80000)&&m.lamp==200);
        saved=t.bytes();assert(!saved.empty());
        if(argc==3){std::ofstream out(argv[2],std::ios::binary);out<<saved;out.close();assert(out);return 0;}
    }
    assert(t.read(saved,11,12,13,14)&&t.bytes()==saved&&t.holdsLantern(true)&&!t.holdsLantern(false));
    assert(!t.read(saved,11,12,13,15)&&t.bytes()==saved);
    assert(!t.liveSocket(12,14,true,true,true,true,0,0,0)&&!t.command("unbind"));
    assert(t.command("awakening"));
    const auto before=t.bytes();
    for(int mask=0;mask<64;++mask){
        const bool live=t.liveSocket(mask&1?12:11,mask&2?14:15,mask&4,mask&8,mask&16,mask&32,1,-1,0);
        assert(live==(mask==63));
        if(!live)assert(t.tick(3600000,live)&&t.bytes()==before);
    }
    for(double v:{1.001,-2.,std::nan(""),std::numeric_limits<double>::infinity()})
        assert(!t.liveSocket(12,14,true,true,true,true,0,v,0));
    auto dark=t;
    assert(dark.tick(40000)&&!dark.holdsLantern(false)&&!dark.holdsLantern(true));
    assert(t.tick(1000)&&m.lamp==195&&t.command("unbind")&&!t.command("unbind"));
    assert(m.stock.core.joules==495&&!t.holdsLantern(true));
    std::cout<<"PASS suspended socket cold return, 63 refused contacts, 195 J recovered once, 495 J core\n";
}
