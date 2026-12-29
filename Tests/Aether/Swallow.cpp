#include "Aether/Channel.h"
#include "Aether/WingPartner.h"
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
static Result draw(Reach& r,std::string op,bool clear=true,Id serial=0,Id actor=9){
    return r.weave(actor,serial?serial:r.model.log.size()+1,{}, {600,0,0},op,[](int,int){return 15;},clear);
}
static void finish(Reach& r){
    auto& m=r.model;
    assert(m.bird.artist==10&&m.bird.total==5&&m.bird.age==2&&m.pool.charge==74&&r.millis==499);
    auto whole=r;
    const int before=m.lamp;
    assert(whole.tick(10001)&&r.tick(2500)&&m.bird.flying()&&m.pool.charge==68);
    assert(r.tick(1)&&m.bird.delivered==65&&!m.pool.charge&&m.lamp==before-15+65);
    assert(m.binding==m.bird.socket&&m.pool.spent==15&&m.stock.core.joules==146);
    assert(r.tick(7500)&&whole.model.lamp==m.lamp&&m.lamp==before+15);
    assert(r.command("equip")&&!draw(r,"fold pool").ok&&r.command("unbind"));
    assert(!r.command("unbind")&&m.stock.core.joules==146+before+15);
    std::cout<<"PASS Swallow 80 J -> 15 J flight + 65 J lamp, split interval, unbind once\n";
}
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="read"){
        Reach r;
        std::ifstream f(argv[2]);
        std::string data{std::istreambuf_iterator<char>(f),{}};
        assert(r.read(data,31,32,33,34));finish(r);return 0;
    }
    auto r=start();
    auto& m=r.model;
    for(int x:{200,400,600}){
        assert(r.petal(9,m.log.size()+1,{},x,0,[](int,int){return SurveyPoint{true,false,0};},
            [](auto,auto){return true;}).ok&&r.command("advance 1"));
    }
    for(auto c:{"light","aim","cast","steer","bind"})assert(r.command(c));
    assert(draw(r,"sound pool").ok&&draw(r,"stars1 s2468").ok&&r.command("advance 1"));
    assert(!draw(r,"wing 246").ok&&!draw(r,"wing 113").ok&&!r.command("partner1 wing 125"));
    assert(r.command("stow"));
    WingPartner w;
    Seat guest{10,2};
    assert(w.offer(m,{9,1},guest,42)&&w.answer(m,guest,42,1,"wing 125"));
    auto stale=r;
    assert(stale.command("advance 1")&&!w.keep(stale.model,guest)&&!w.keep(m,{10,3}));
    assert(w.keep(m,guest)&&!w.keep(m,guest)&&r.command("equip")&&draw(r,"light pool").ok);
    assert(!draw(r,"send twins").ok&&r.command("advance 14"));
    assert(draw(r,"fold pool").ok&&draw(r,"light pool").ok);
    const auto serial=m.log.size()+1;
    assert(r.skyPage().find("65 J available")!=std::string::npos&&m.log.size()+1==serial);
    auto dry=[&](int x,int y){
        return x==m.pool.site.east(0)&&y==m.pool.site.north(0)?0:15;
    };
    assert(!r.weave(9,serial,{}, {600,0,0},"send twins",dry,true).ok);
    auto wrongCore=r;
    wrongCore.model.pool.source++;
    assert(!draw(wrongCore,"send twins").ok);
    auto broken=r;
    broken.model.path.count=2;
    assert(!draw(broken,"send twins").ok);
    assert(!draw(r,"send twins",false).ok&&!draw(r,"send twins",true,serial,10).ok);
    assert(draw(r,"send twins").ok&&draw(r,"send twins",true,serial).ok);
    assert(!draw(r,"send swallow",true,serial).ok&&!draw(r,"send twins").ok);
    assert(!r.command("natural")&&!r.command("unbind")&&!r.command("erase path"));
    auto blocked=r;
    assert(blocked.tick(60000,false)&&blocked.model.bird.age==0&&blocked.model.pool.charge==80);
    blocked.model.stock.core.joules=600;
    assert(!draw(blocked,"fold pool").ok&&blocked.model.bird.flying()&&blocked.model.pool.charge==80);
    auto cancel=r;
    assert(cancel.tick(2000)&&draw(cancel,"fold pool").ok&&!draw(cancel,"fold pool").ok);
    assert(cancel.model.stock.core.joules==m.stock.core.joules+74);
    assert(r.command("stow")&&r.tick(2499));
    if(argc==3)std::ofstream(argv[2])<<r.bytes();
    finish(r);
}
