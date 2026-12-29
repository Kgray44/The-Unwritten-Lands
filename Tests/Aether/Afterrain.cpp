#include "Aether/Channel.h"
#include "WaterBench.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
static Reach start(){
    Reach r;
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","fit wheel"})assert(r.command(c));
    assert(Turbine::run(r,{},[](auto take){return take(Confluence::Stroke{0,1,13501,321});},true).ok);
    for(auto c:{"equip","advance 1","pulse slow","advance 1","pulse even","advance 1","pulse quick","sketch even","advance 1"})
        assert(r.command(c));
    return r;
}
static void finish(Reach& r){
    auto& m=r.model;
    assert(m.path.count==3&&m.guiding()&&m.path.lit()==0&&m.path.guideJ==5&&m.lamp==270);
    assert(m.stock.core.joules==285&&m.works.headerMl==13501&&m.works.balanced());
    // Boundary fixture only. Leave enough for one wheel turn OR the lens.
    auto shared=r;
    auto& trip=shared.model;
    trip.works.headerMl=trip.works.divertedMl=5050;
    auto board=std::make_unique<MR::Workbench>();
    MR::Grant grant{57,203,Ingenuity::Forge::Spatial::Access::Edit};
    assert(fitMill(*board,grant)&&trip.works.balanced());
    const auto seen=board->View.Seen;
    const auto revision=trip.works.waterRevision;
    auto turn=[&]{return WaterWorkshop::turn(*board,grant,seen,revision,trip);};
    assert(!turn()&&board->View.Seen==seen&&!board->C.Power.InputJ&&trip.works.headerMl==5050);
    assert(shared.command("close path")&&turn()&&trip.works.headerMl==50&&board->C.Power.InputJ>0);
    assert(shared.command("advance 1")&&shared.command("equip")&&!shared.command("open path"));
    auto dry=r;
    assert(dry.tick(44999)&&dry.model.lamp==6&&dry.tick(1)&&!dry.model.lamp&&!dry.model.guiding());
    assert(dry.model.path.guideJ==50&&dry.command("advance 1000000")&&dry.model.path.guideJ==50);
    assert(dry.command("close path")&&!dry.command("close path")&&dry.model.works.headerMl==13501);
    auto off=r;
    assert(off.command("natural")&&!off.model.path.held()&&off.command("awakening"));
    assert(off.command("advance 1")&&off.model.lamp==265);
    auto removed=r;
    assert(removed.command("unbind")&&removed.model.stock.core.joules==555&&!removed.model.path.held());
    auto dormant=r;
    assert(dormant.command("dormant 99")&&dormant.model.lamp==270&&dormant.model.path.guideJ==5);
    auto bad=r;
    bad.model.site.habitat=false;
    assert(bad.command("equip")&&!bad.command("pour path")&&bad.model.works.headerMl==13501&&bad.model.path.held());
    assert(!r.command("erase path")&&!r.command("pour path")&&r.command("equip"));
    assert(!r.command("dew stitch")&&!r.command("open path")&&!r.command("pour path",{false}));
    auto n=m.log.size()+1;
    assert(r.command("pour path")&&m.submit(n,"pour path").ok&&!m.submit(n,"erase path").ok);
    assert(!r.command("pour path")&&m.site.plot.VolumeCm3==12&&m.stock.core.joules==281&&m.works.balanced());
    assert(m.works.rootMl==100&&m.works.headerMl==13401&&!m.path.held()&&m.path.count==3);
    assert(r.command("advance 1")&&m.lamp==265&&r.command("open path")&&r.command("advance 2"));
    assert(m.lamp==253&&r.command("pour path")&&m.site.plot.VolumeCm3==14&&r.command("advance 1"));
    assert(r.command("open path")&&!r.command("pour path")&&m.stock.core.joules==277);
    assert(r.command("close path")&&r.command("erase path")&&!m.path.count&&m.works.headerMl==13301);
    assert(r.command("stow"));
    Reach restored;
    assert(restored.read(r.bytes(),31,32,33,34)&&!restored.model.path.count);
    std::cout<<"PASS 50 guide joules, 250 lamp joules, two paid root doses, stale and dormant controls\n";
}
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="read"){
        Reach reader;
        std::ifstream file(argv[2]);
        std::string data{std::istreambuf_iterator<char>(file),{}};
        assert(!reader.read(data,31,32,34,34)&&!reader.read(data.substr(0,data.size()-1),31,32,33,34));
        assert(reader.read(data,31,32,33,34));finish(reader);return 0;
    }
    auto r=start();
    auto& m=r.model;
    int obstruction=0;
    auto ground=[&](int x,int y){
        const bool at=x==100&&y==20;
        return SurveyPoint{!at||obstruction!=1,at&&obstruction==2,at&&obstruction==3?50:0};
    };
    auto clear=[&](auto,auto){return obstruction!=4;};
    auto serial=m.log.size()+1;
    for(obstruction=1;obstruction<=4;++obstruction)
        assert(!r.petal(9,serial,{},200,0,ground,clear).ok);
    obstruction=0;
    Focus stale;stale.expectedCore=m.stock.core.revision+1;
    assert(!r.petal(9,serial,stale,200,0,ground,clear).ok&&!r.petal(10,serial,{},200,0,ground,clear).ok);
    assert(!r.petal(9,serial,{},INT32_MIN,1,ground,clear).ok&&!r.command("petal1 200 0 0"));
    assert(!r.petal(9,serial,{},410,0,ground,clear).ok&&m.stock.core.joules==594);
    for(int x:{200,400,600}){
        serial=m.log.size()+1;
        assert(r.petal(9,serial,{},x,0,ground,clear).ok&&r.petal(9,serial,{},x,0,ground,clear).ok);
        assert(!r.petal(9,serial,{},x,1,ground,clear).ok&&r.command("advance 1"));
    }
    for(auto c:{"light","aim","cast","steer","bind","open path","stow","advance 5"})assert(r.command(c));
    if(argc==3)std::ofstream(argv[2])<<r.bytes();
    finish(r);
}
