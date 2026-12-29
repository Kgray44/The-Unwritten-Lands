#include "Aether/Ribbons.h"
#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach r;
    auto& m=r.model;
    RibbonHand hand;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2]);
        std::string image((std::istreambuf_iterator<char>(in)),{});
        assert(r.read(image,31,32,33,34));
    }else{
        assert(!m.awake&&Ribbons::page(m).empty()&&!r.command("ribbon 1 light"));
        assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
        assert(!r.command("ribbon 1 light")&&r.command("inspect")&&r.command("sketch"));
        for(auto c:{"ribbon 0 light","ribbon 4 gust","ribbon 1 clear extra","ribbon 1 charge","ribbon 1 invite",
                    "ribbon 1 dew stitch","ribbon 2 perform","ribbon 3 step through","draw 1","ribbon 1 cast"})
            assert(!r.command(c));
        auto id=m.log.size()+1;
        assert(!m.submit(id,"ribbon 1 light",{},10).ok);
        assert(m.submit(id,"ribbon 1 light").ok&&m.submit(id,"ribbon 1 light").ok);
        assert(!m.submit(id,"ribbon 1 gust").ok&&!hand.pick(m,1).ok);
        for(auto c:{"recover","gather 101","assemble","ribbon 2 whisper","ribbon 3 updraft"})assert(r.command(c));
        auto before=r.bytes();
        assert(Ribbons::page(m,"LIFT").find("200 J upfront")!=std::string::npos&&before==r.bytes());
        assert(hand.pick(m,1).ok&&hand.intent(m)=="equip"&&!m.equipped);
        if(argc==3){std::ofstream(argv[2])<<r.bytes();return 0;}
        hand.reset();
    }
    assert(hand.intent(m).empty()&&m.ribbon==1&&m.ties[0]=="light"&&m.stock.core.joules==600&&!m.equipped);
    auto revision=m.stock.graph.Revision;
    assert(hand.pick(m,Ribbons::next(m)).ok&&r.command(hand.intent(m))&&hand.intent(m)=="whisper");
    assert(m.stock.graph.Revision==revision&&m.stock.core.joules==600);
    Focus wall;wall.clear=false;
    assert(!r.command(hand.intent(m),wall)&&m.stock.core.joules==600);
    assert(r.command(hand.intent(m))&&r.command("advance 2")&&m.stock.core.joules==598);
    assert(hand.intent(m).empty()&&!hand.pick(m,1).ok&&r.command("stow"));
    assert(hand.pick(m,3).ok&&r.command("remove focus")&&hand.intent(m).empty()&&!hand.pick(m,3).ok);
    assert(r.command("fit focus")&&hand.pick(m,3).ok&&r.command(hand.intent(m)));
    auto serial=m.log.size()+1;
    auto op=hand.intent(m);
    assert(op=="updraft"&&m.submit(serial,op).ok&&m.submit(serial,op).ok&&m.stock.core.joules==398);
    assert(r.command("stow")&&r.command("advance 20")&&m.stock.core.joules==398);
    assert(hand.pick(m,1).ok&&r.command("inscribe Wick 1 1")&&hand.intent(m).empty());
    assert(hand.pick(m,1).ok&&r.command(hand.intent(m))&&r.command(hand.intent(m)));
    for(auto c:{"aim","cast","steer","bind","stow","ribbon 1 clear"})assert(r.command(c));
    assert(m.lamp==1&&m.stock.core.joules==397&&m.ribbon==0&&Ribbons::next(m)==2);
    std::cout<<"PASS ribbons cold selection, provenance, Whisper 2 J, Updraft 200 J once, Wick 1 J, residual 397 J\n";
}
