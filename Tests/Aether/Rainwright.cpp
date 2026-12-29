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
    assert(m.watering()&&r.millis==499&&w.basinMl==400&&m.stock.core.joules==548);
    auto pause=r;
    auto image=pause.bytes();
    assert(!image.empty()&&pause.tick(50000,false)&&image==pause.bytes());
    for(auto c:{"brake","disconnect probe","end score"}){
        auto off=r;
        assert(off.command(c)&&!off.model.watering()&&off.model.stock.core.joules==579);
        assert(!off.command("end score")&&off.tick(20000)&&off.model.works.basinMl==400);
    }
    auto split=r,bulk=r;
    for(int i=0;i<8501;++i)assert(split.tick(1));
    assert(bulk.tick(10000000)&&r.tick(4501)&&k.struckJ==1&&m.site.vibrationJ==1&&w.basinMl==800);
    assert(r.tick(1000)&&w.rootMl==100&&m.site.plot.VolumeCm3==12&&!m.site.vibrationJ);
    assert(r.tick(3000)&&!m.watering()&&w.headerMl==12601&&w.balanced());
    for(auto* other:{&split,&bulk}){
        auto& b=other->model;
        assert(b.spray.springJ==k.springJ&&b.works.wasteJ==w.wasteJ&&b.works.rootMl==100);
        assert(b.stock.core.joules==548&&b.site.plot.VolumeCm3==12&&!b.site.vibrationJ);
    }
    assert(std::abs(k.dropJ-k.heatJ-k.springJ-k.struckJ)<1e-10);
    assert(r.command("equip"));
    for(int i=0;i<4;++i)assert(r.command("return spray")&&r.command("advance 1"));
    assert(!r.command("return spray")&&w.headerMl==13401&&w.balanced()&&m.stock.core.joules==544);
    assert(std::abs(k.heatJ+k.liftJ+k.springJ+k.struckJ-k.dropJ-k.paidJ)<1e-10);
}
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="read"){
        Reach r;
        std::ifstream f(argv[2]);
        std::string data{std::istreambuf_iterator<char>(f),{}};
        assert(!r.read(data,31,32,33,35)&&!r.read(data.substr(0,data.size()-1),31,32,33,34));
        assert(r.read(data,31,32,33,34));finish(r);return 0;
    }
    auto r=ready();
    auto& m=r.model;
    for(auto c:{"inscribe Wick 1 1","light","aim","cast","steer","bind","advance 1","score Rainwright",
        "cue 0 spire 8","cue 0 lamp 3 8","cue 8 chime 1","cue 9 dew 1","cue 10 lamp 5 3","seal score"})assert(r.command(c));
    auto image=r.bytes();
    assert(m.rehearsal("rehearse 9").find("bell 1 s")!=std::string::npos&&r.bytes()==image);
    const auto n=m.log.size()+1;
    assert(!m.submit(n,"perform",{},10).ok&&!r.command("perform",{false}));
    for(auto bad:{"learn score1 Bad 0 dew 1","learn score2 Bad 0 lamp 1 1","learn score2 Bad 0 fan 11",
                  "learn score2 Bad 0 chime 2","learn score2 Bad 0 spire 5 4 dew 1"})assert(!r.command(bad));
    for(int i=0;i<4;++i){
        auto fail=r;
        auto& b=fail.model;
        if(i==0)b.site.nutrients=0;
        if(i==1)b.works.sensor=false;
        if(i==2)b.works.divertedMl=b.works.headerMl=750;
        if(i==3)b.peak=4;
        assert(!fail.command("perform")&&b.stock.core.joules==593&&!b.works.basinMl&&!b.spray.dropJ);
    }
    SpellScore::Sheet later;
    assert(later.append({3,"fan",5})&&later.remaining(0)==2&&later.remaining(3)==2&&!later.remaining(4));
    assert(later.load(3)==2&&!later.load(4)&&later.append({3,"lamp",4,5})&&later.peak==7);
    assert(r.command("perform")&&m.submit(n,"perform").ok&&!r.command("perform"));
    assert(r.command("stow"));
    // Independent expected delivery at every side of every cue boundary.
    int cuts=0;
    for(int t=0;t<=13;++t)for(int offset:{-1,0,1,499}){
        const int ms=1000*t+offset;
        if(ms<0||ms>13000)continue;
        auto writer=r;
        assert(writer.tick(ms));
        Reach reader;
        assert(reader.read(writer.bytes(),31,32,33,34));
        const auto& b=reader.model;
        const int age=ms/1000;
        const int delivered=(age?2:0)+std::min(8,age)*3+(age>=10?4:0)+std::max(0,age-10)*5;
        assert(b.works.basinMl==std::min(8,age)*100&&b.works.rootMl==(age>=10?100:0));
        assert(b.spray.struckJ==Id(age>=9)&&b.site.vibrationJ==(age==9)&&!b.air.left);
        assert(b.score.live().remaining(age)==45-delivered);
        auto stop=reader;
        assert(stop.command("end score")==bool(age<13)&&stop.model.stock.core.joules==593-delivered);
        assert(!stop.command("end score")&&stop.model.works.headerMl==b.works.headerMl);
        assert(reader.tick(13000-ms)&&b.works.balanced()&&b.works.rootMl==100&&b.spray.struckJ==1);
        assert(!b.watering()&&b.stock.core.joules==548&&b.site.nutrients==1);
        assert(std::abs(b.fall.liftJ+b.fall.lossJ-m.fall.lossJ-4.)<1e-10);
        ++cuts;
    }
    std::cout<<"PASS Rainwright "<<cuts<<" cold cuts, interruption and completion, 45 J, 800 mL basin + 100 mL roots\n";
    assert(r.tick(4499));
    if(argc==3)std::ofstream(argv[2])<<r.bytes();
    finish(r);
}
