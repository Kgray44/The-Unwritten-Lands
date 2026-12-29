#include "Course.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
static void nearJ(double a,double b){assert(std::abs(a-b)<1.e-8);}
int main(int argc,char** argv){
    Reach r;
    auto& m=r.model;
    auto& w=m.works;
    auto& s=m.stock;
    auto& jig=m.cuff;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2]);std::string data((std::istreambuf_iterator<char>(in)),{});
        assert(r.read(data,1166,32,36,34)&&r.bytes()==data&&s.core.joules==596);
        assert(jig.active&&jig.matches(m)&&jig.sampled&&jig.output==0&&w.cuffMl==2);
        assert(r.command("cancel cuff")&&w.balanced()&&w.basinMl==50&&s.complete(101));
        assert(!r.command("cancel cuff")&&s.core.joules==596);
        std::cout<<"PASS cold wet joint, original parts recovered once\n";return 0;
    }
    Course course;
    Confluence::RunOfRiver flow(course.q);
    auto span=course.cascade(flow);
    auto spot=course.millBank(span);
    assert(spot&&r.open(1166,32,36,34,*spot)&&course.tray(r));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","fit wheel","advance 1"})assert(r.command(c));
    assert(!r.command("strip grip"));
    assert(Turbine::run(r,{},[&](auto take){
        return flow.turn(1000,span,take,Confluence::RunOfRiver::Route::Store);
    },true).ok&&w.headerMl==1073&&r.tick(1000));
    auto n=m.log.size()+1;
    Focus stale;stale.expectedStock=s.graph.Revision;
    assert(!m.submit(n,"strip grip",{},10).ok&&!r.command("strip grip",{true,false}));
    assert(r.command("strip grip")&&m.submit(n,"strip grip").ok&&!m.submit(n,"wash grip").ok);
    assert(s.parent(45)==53&&s.parent(46)==53&&s.parent(44)==900&&!s.complete(101));
    assert(!r.command("wash grip",stale)&&!r.command("probe grip")&&!r.command("equip"));
    assert(!r.command("natural")&&!r.command("disassemble"));
    assert(!Turbine::run(r,{},[&](auto take){
        return flow.turn(2000,span,take,Confluence::RunOfRiver::Route::Store);
    },true).ok&&flow.takenMl()==1073);
    const double start=w.wasteJ;
    assert(r.command("wash grip")&&!r.command("wash grip")&&!r.command("probe grip"));
    assert(w.cuffMl==2&&w.basinMl==48&&w.balanced()&&jig.pressure>39);
    auto first=jig.pressure;
    assert(r.tick(1000));
    auto check=r.bytes();
    for(int fail=0;fail<5;fail++){
        auto bad=r;
        auto& b=bad.model;
        if(!fail)b.stock.core.joules=3;
        if(fail==1)b.works.sensor=false;
        if(fail==2)b.peak=7;
        if(fail==3)b.bench.history[1].History++;
        if(fail==4)b.works.jam=true;
        assert(!bad.command("probe grip")&&bad.bytes()==check&&!b.cuff.sampled);
    }
    n=m.log.size()+1;
    stale={};stale.expectedCore=s.core.revision;
    assert(r.command("probe grip")&&m.submit(n,"probe grip").ok&&s.core.joules==596);
    assert(!r.command("refit grip")&&!r.command("cross wrap")&&jig.trace.falling==-1);
    check=r.bytes();
    for(int i=0;i<50;i++)assert(jig.page(m).find("Leak")!=std::string::npos);
    assert(!check.empty()&&r.bytes()==check);
    if(argc==3){std::ofstream(argv[2])<<check;return 0;}
    assert(r.command("drain cuff")&&!r.command("drain cuff")&&r.tick(1000));
    assert(!r.command("probe grip",stale)&&r.command("probe grip")&&jig.trace.phase==45);
    nearJ(jig.output,1.4);
    assert(!r.command("refit grip")&&r.command("cross wrap")&&!r.command("refit grip"));
    assert(r.tick(1000)&&r.command("wash grip")&&r.tick(1000)&&r.command("probe grip"));
    nearJ(jig.output,4);
    nearJ(w.wasteJ-start,12+.05*(first+jig.pressure));
    assert(w.balanced()&&w.basinMl==100&&w.headerMl==973&&w.waterRevision==4);
    assert(jig.trace.falling==19&&r.command("refit grip")&&s.complete(101)&&s.core.joules==588);
    assert(!r.command("refit grip")&&r.tick(1000)&&r.command("strip grip")&&jig.crossed);
    assert(r.command("wash grip")&&!w.cuffMl&&r.command("cancel cuff")&&s.complete(101));
    assert(w.balanced()&&w.basinMl==150&&jig.proofs==1);
    std::cout<<"PASS Rainproof · measured head, 0/1.4/4 J output, water and heat, identity and rollback\n";
}
