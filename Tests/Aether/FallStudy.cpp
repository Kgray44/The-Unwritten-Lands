#include "Aether/Channel.h"
#include "Aether/StudyPartner.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
static void finish(Reach& r){
    auto& m=r.model;
    auto& w=m.works;
    assert(m.fall.complete()&&!m.fall.learned&&m.stock.core.joules==594);
    StudyPartner p;
    assert(p.offer(m,{9,1},{10,2},7));
    assert(!p.answer(m,{10,3},7,1,"sketch even")&&!p.answer(m,{10,2},7,1,"dew stitch"));
    assert(r.command("advance 1")&&!p.answer(m,{10,2},7,1,"sketch even"));
    assert(r.command("sketch quick")&&!r.command("sketch quick")&&!m.fall.learned);
    assert(p.offer(m,{9,1},{10,2},8)&&p.answer(m,{10,2},8,1,"sketch even"));
    assert(m.fall.learned&&!p.answer(m,{10,2},8,1,"sketch even"));
    assert(r.command("equip"));
    auto test=r;
    auto& t=test.model;
    t.site.habitat=false;
    assert(!test.command("dew stitch"));
    t.site.habitat=true;t.works.sensor=false;
    assert(!test.command("dew stitch"));
    t.works.sensor=true;t.works.jam=true;
    assert(!test.command("dew stitch"));
    t.works.jam=false;t.peak=3;
    assert(!test.command("dew stitch"));
    t.peak=15;t.winding.loose=true;
    assert(!test.command("dew stitch")&&t.stock.core.joules==594&&t.works.headerMl==13501);
    t.winding.loose=false;t.stock.core.joules=3;
    assert(!test.command("dew stitch")&&t.site.plot.VolumeCm3==10);
    for(int i=1;i<=2;++i){
        const auto seq=m.log.size()+1;
        assert(!r.command("dew stitch",{false})&&!m.submit(seq,"dew stitch",{},10).ok);
        assert(r.command("dew stitch")&&m.submit(seq,"dew stitch").ok&&!m.submit(seq,"pulse even").ok);
        assert(!r.command("dew stitch")&&w.balanced()&&w.rootMl==100*i&&m.site.nutrients==2-i);
        assert(w.headerMl==13501-100*i&&m.site.plot.VolumeCm3==10+2*i);
        assert(m.stock.core.joules==594-4*i&&std::abs(m.fall.liftJ+m.fall.lossJ-6.-4.*i)<1.e-10);
        assert(r.command("advance 1"));
    }
    assert(!r.command("dew stitch")&&m.stock.core.joules==586);
    assert(r.command("stow")&&r.command("natural")&&!r.command("dew stitch"));
    Reach next;
    assert(next.read(r.bytes(),31,32,33,34)&&next.command("awakening")&&next.model.fall.learned);
    assert(next.model.works.rootMl==200&&next.model.site.plot.VolumeCm3==14);
    std::cout<<"PASS 14 J paid, 200 mL in roots, 14 cm3 shoot, exhausted nutrients, heat "<<m.fall.lossJ<<" J\n";
}
int main(int argc,char** argv){
    Reach r;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream f(argv[2]);
        std::string data{std::istreambuf_iterator<char>(f),{}};
        assert(!r.read(data,31,32,33,35)&&r.read(data,31,32,33,34));
        finish(r);return 0;
    }
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","fit wheel"})assert(r.command(c));
    assert(!r.command("pulse slow"));
    assert(Turbine::run(r,{},[](auto take){return take(Confluence::Stroke{0,1,13501,321});},true).ok);
    assert(r.command("equip")&&!r.command("pulse slow")&&!r.command("sketch slow"));
    for(auto c:{"pulse slow","pulse even","pulse quick"}){
        assert(r.command("advance 1")&&r.command(c)&&!r.command(c));
        assert(!r.command("dew stitch"));
    }
    assert(r.command("stow"));
    if(argc==3)std::ofstream(argv[2])<<r.bytes();
    finish(r);
}
