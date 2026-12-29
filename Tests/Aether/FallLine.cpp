#include "Course.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Course c;
    Confluence::RunOfRiver water(c.q);
    Reach r;
    auto bank=c.millBank(c.cascade(water));
    assert(bank&&r.open(1166,32,36,34,*bank)&&c.tray(r));
    const auto site=c.survey(r).value();
    auto& m=r.model;
    const auto p=bank->crystal;
    auto stance=[&](int x,int y){
        const auto h=c.ground({p.x+x,p.y+y,p.z});
        assert(h.valid&&!h.wet);
        return FallLine::Point{x,y,h.height-p.z};
    };
    const auto a=stance(0,100),b=stance(900,600);
    Focus blocked;blocked.clear=false;
    auto other=site;other.socket++;
    const auto next=[&]{return m.log.size()+1;};
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2]);std::string data((std::istreambuf_iterator<char>(in)),{});
        assert(r.read(data,1166,32,36,34)&&c.matches(r));
    }else{
        const auto start=r.bytes();
        assert(!r.gauge(10,next(),site,false,a,{},true).ok&&!r.gauge(9,next(),site,false,a,blocked,true).ok);
        assert(!r.gauge(9,next(),other,false,a,{},true).ok&&!r.gauge(9,next(),site,false,a,{},false).ok);
        assert(!r.gauge(9,next(),site,true,b,{},true).ok&&!r.gauge(9,next(),site,false,b,{},true).ok);
        assert(!r.command(site.note(false,a))&&r.bytes()==start);
        assert(r.gauge(9,next(),site,false,a,{},true).ok);
        assert(r.gauge(9,m.race.first,site,false,a,{},true).ok&&!r.gauge(9,m.race.first,site,true,b,{},true).ok);
        auto stale=site;stale.tail.x++;
        assert(!r.gauge(9,next(),stale,true,b,{},true).ok&&r.gauge(9,next(),site,true,b,{},true).ok);
        if(argc==3){std::ofstream(argv[2])<<r.bytes();return 0;}
    }
    assert(site.span.dropMm==4041&&site.span.millilitres==1073&&m.race.second);
    int calls=0;
    auto pay=[&](auto take){++calls;return water.turn(1000,site.span,take);};
    auto proof=[&]{return Turbine::prove(r,9,next(),site,{},true,pay).ok;};
    assert(!proof()&&!water.takenMl());
    for(auto op:{"inspect","sketch","fit wheel","brake"})assert(r.command(op));
    assert(!proof()&&r.command("release brake")&&r.command("disconnect probe")&&!proof());
    assert(r.command("attach probe")&&r.command("lay pair")&&!proof()&&r.command("unplug line"));
    const auto before=r.bytes();
    assert(!Turbine::prove(r,10,next(),site,{},true,pay).ok&&!Turbine::prove(r,9,next(),other,{},true,pay).ok);
    assert(!Turbine::prove(r,9,next(),site,blocked,true,pay).ok&&!Turbine::prove(r,9,next(),site,{},false,pay).ok);
    assert(!Turbine::prove(r,9,next(),site,{},true,[&](auto take){
        auto wrong=site.span;wrong.tail++;
        assert(!take(wrong)&&take(site.span));return false;
    }).ok);
    assert(before==r.bytes()&&!water.takenMl()&&proof());
    const auto count=calls;
    assert(!proof()&&Turbine::prove(r,9,m.race.proof,site,{},true,pay).ok&&calls==count);
    assert(!water.turn(1000,site.span,[](auto){return true;}));
    assert(water.takenMl()==1073&&water.tailMl()==1073&&m.routedMl==1073&&!m.works.divertedMl);
    assert(m.stock.parent(52)==53&&!m.picked&&!m.shaft&&std::abs(m.race.stored-21.6)<1e-7);
    Reach back;
    assert(back.read(r.bytes(),1166,32,36,34)&&c.matches(back)&&back.model.race.proof==m.race.proof);
    assert(back.command("lay pair")&&back.tick(3000));
    auto& dc=back.model.site.dc;
    assert(dc.cell.StoredJ==0&&dc.light>20.9&&std::abs(dc.heat+dc.light-34)<1e-7);
    back.model.race.site.tail.x++;
    assert(!c.matches(back));
    std::cout<<"PASS FallLine "<<site.span.grossJ()<<" J gross, "<<dc.light<<" J lamp, "<<dc.heat<<" J heat\n";
}
