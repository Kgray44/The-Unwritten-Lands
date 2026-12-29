#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;

static Reach ready(){
    Reach r;
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","inscribe Wick 1 1","equip"})assert(r.command(c));
    assert(r.weave(9,r.model.log.size()+1,{},{0,100,-8},"sound pool",[](int,int){return 20;}).ok);
    for(auto c:{"advance 1","light","aim","cast","steer","bind","advance 1","score Amber",
                "cue 0 lamp 3 2","cue 3 lamp 3 2","cue 6 lamp 3 2","seal score"})assert(r.command(c));
    return r;
}
static void finish(Reach& r){
    auto& m=r.model;
    assert(m.atlas.mounted&&m.stock.parent(42)==30&&r.millis==499&&m.stock.core.joules==578);
    assert(m.atlas.current.received()==3375&&m.atlas.current.input==9000&&m.atlas.album.empty());
    auto frozen=r.bytes();
    assert(r.tick(99999,false)&&r.bytes()==frozen);
    for(auto c:{"equip","fit focus","remove focus","unbind","natural","expose","disassemble","revise score 1"})
        assert(!r.command(c));
    auto lost=r;
    assert(lost.model.stock.move(42,30,32)&&!lost.tick(4000)&&!lost.command("end score"));
    assert(lost.model.atlas.current.input==9000&&lost.model.stock.core.joules==578);
    auto stopped=r;
    assert(!stopped.command("end score",{false})&&stopped.command("end score")&&!stopped.command("end score"));
    assert(stopped.model.stock.complete(101)&&stopped.model.stock.core.joules==587&&stopped.model.atlas.album.empty());
    assert(stopped.model.atlas.interrupted&&stopped.command("unbind"));
    assert(r.tick(3501)&&!m.atlas.mounted&&m.stock.complete(101)&&m.atlas.album.size()==1);
    auto leaf=m.atlas.album.front();
    assert(leaf.received()==6750&&leaf.input==18000&&leaf.legible()==9&&leaf.survey==m.pool.identity);
    assert(leaf.core==41&&leaf.branch==101&&leaf.socket==m.binding&&leaf.edition==1);
    assert(r.command("equip"));
    for(int i=0;i<4;++i){
        assert(r.command("expose")&&r.tick(99999)&&r.command("equip"));
        assert(m.stock.complete(101));
    }
    assert(m.atlas.album.size()==4&&m.atlas.album.front().start>leaf.start&&m.stock.core.joules==506);
    assert(r.weave(9,m.log.size()+1,{},{0,100,-8},"clear pool",[](int,int){return 20;}).ok);
    assert(!r.command("expose")&&r.command("stow")&&r.command("unbind")&&r.command("natural"));
    Reach restored;
    assert(restored.read(r.bytes(),31,32,33,34)&&restored.command("awakening"));
    assert(restored.model.atlas.album.size()==4&&!restored.model.pool.identity);
}
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream f(argv[2]);
        std::string data{std::istreambuf_iterator<char>(f),{}};
        Reach r;
        assert(!r.read(data,31,32,33,35)&&!r.read(data.substr(0,data.size()-1),31,32,33,34));
        assert(r.read(data,31,32,33,34));finish(r);return 0;
    }
    auto r=ready();
    {
        auto metered=r;
        auto& b=metered.model;
        assert(metered.command("meter Moon")&&!metered.command("meter Other"));
        assert(b.atlasPage().find("9 clear")!=std::string::npos&&b.stock.core.joules==596);
        assert(metered.command("replace cue 1 0 lamp 1 1")&&metered.command("replace cue 3 4 lamp 14 1"));
        assert(b.atlasPage().find("3 clear")!=std::string::npos);
        assert(metered.command("seal score")&&metered.command("expose")&&metered.tick(5000));
        auto& plate=b.atlas.album.front();
        assert(plate.dose[0]==125&&plate.dose[3]==1000&&plate.dose[6]==1750&&plate.legible()==3);
        assert(b.stock.core.joules==573&&b.stock.complete(101));
    }
    auto& m=r.model;
    const auto n=m.log.size()+1;
    Focus stale;stale.expectedStock=m.stock.graph.Revision+1;
    assert(!r.command("expose",stale)&&!r.command("expose",{false})&&!m.submit(n,"expose",{},10).ok);
    for(int i=0;i<5;++i){
        auto bad=r;
        auto& b=bad.model;
        if(!i)b.pool.owner=10;
        if(i==1)b.pool.source=42;
        if(i==2)b.stock.core.joules=17;
        if(i==3)b.links=false;
        if(i==4)assert(bad.command("revise score 1")&&bad.command("replace cue 2 3 whisper 2")&&bad.command("seal score"));
        auto core=b.stock.core.joules;
        assert(!bad.command("expose")&&b.stock.complete(101)&&b.stock.core.joules==core);
    }
    assert(m.atlasPage().find("6750 mJ")!=std::string::npos&&m.atlas.album.empty());
    assert(r.command("expose")&&m.submit(n,"expose").ok&&!m.submit(n,"perform").ok);
    for(int ms=0;ms<=8000;ms+=125){
        auto s=r;assert(s.tick(ms));
        Reach back;assert(back.read(s.bytes(),31,32,33,34));
        int j=0;
        for(int t=0;t<ms/1000;++t)if(t%3!=2)j+=3;
        assert(back.model.atlas.current.input==j*1000);
        auto stop=back;
        assert(stop.command("end score")==bool(ms<8000)&&stop.model.stock.core.joules==596-j);
        assert(back.tick(8000-ms)&&back.model.atlas.album.front().received()==6750);
    }
    assert(r.tick(4499));
    if(argc==3)std::ofstream(argv[2])<<r.bytes();
    finish(r);
    std::cout<<"PASS Sunprint 65 cuts, 18000 mJ = 6750 leaf + 11250 stop, lens and private album recovered\n";
}
