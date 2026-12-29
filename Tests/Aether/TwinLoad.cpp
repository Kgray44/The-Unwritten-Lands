#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
static void closeJ(double a,double b){assert(std::abs(a-b)<1.e-7);}
int main(int argc,char** argv){
    Reach r;
    auto& m=r.model;
    auto& dc=m.site.dc;

    auto& core=m.stock.core.joules;
    auto& t=m.twin;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2]);std::string data((std::istreambuf_iterator<char>(in)),{});
        assert(r.read(data,31,32,33,34)&&m.coilLive()&&!m.lineLive()&&core==557&&t.added==7);
        assert(r.tick(500)&&core==564&&t.added==14&&r.command("release pair"));
        assert(!m.leadCm&&m.stock.complete(101)&&!r.command("release pair"));
        std::cout<<"PASS cold isolated lamp, live coil and half-second remainder, 564 J returned\n";return 0;
    }
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","equip","light","aim","cast",
        "advance 10","stow","fit wheel","lay pair"})assert(r.command(c));
    const auto history=m.stock.sources[0].event.History;
    auto n=m.log.size()+1;
    assert(!m.submit(n,"dock pair",{},10).ok&&!r.command("dock pair",{false})&&!r.command("dock pair",{true,false}));
    Focus stale;stale.expectedStock=m.stock.graph.Revision;
    assert(r.command("dock pair")&&m.submit(n,"dock pair").ok&&!m.submit(n,"turn coil").ok);
    assert(!r.command("turn coil",stale)&&!r.command("equip")&&!r.command("uncouple")&&!r.command("unplug line"));
    assert(m.stock.parent(41)==48&&core==550&&r.viable());
    assert(m.regulator().find("empty")!=std::string::npos);
    for(int i=0;i<3;++i)assert(r.command("crank"));
    closeJ(dc.cell.StoredJ,64.8);
    const auto start=r.bytes();
    for(int i=0;i<25;++i)assert(m.regulator().find("+7 J")!=std::string::npos);
    assert(r.bytes()==start&&dc.probes.count==3);
    for(auto op:{"turn coil","trim coil","brake","disconnect probe","open lamp"}){
        auto branch=r;
        assert(branch.command(op)&&branch.tick(1000));
        const auto& b=branch.model.twin;
        closeJ(b.spent,b.added+b.lit+b.lost);
        if(b.skew)assert(b.added==3&&b.lost>7);
        else if(b.slow)assert(b.added==3&&b.lit>11);
        else if(!b.lamp)assert(b.added==7&&!b.lit);
        else assert(!b.added&&b.lit>11);
    }
    assert(r.tick(10000,false)&&core==550&&t.spent==0);
    assert(r.tick(1000)&&core==557&&dc.probes.count==4&&dc.probes.samples[3].shared&&t.added==7);
    assert(r.command("open lamp")&&r.tick(500)&&r.millis==500);
    if(argc==3){std::ofstream(argv[2])<<r.bytes();return 0;}
    assert(r.command("natural")&&!m.leadCm&&m.stock.complete(101)&&m.stock.sources[0].event.History==history);
    for(int rate:{1,10,25,100}){
        Reach a;assert(a.read(start,31,32,33,34));
        for(int i=0;i<4*rate;++i)assert(a.tick(1000/rate));
        auto& final=a.model.twin;
        assert(final.added==21&&a.model.stock.core.joules==571);
        closeJ(final.spent,64.8);closeJ(final.spent,final.lit+final.lost+final.added);
    }
    for(int charge:{0,590,599,600})for(int supply=0;supply<=300;++supply){
        Circuit test;test.cell.StoredJ=supply;
        TwinLoad balance;balance.joined=true;balance.slow=true;balance.lamp=false;
        int q=charge;
        assert(balance.settle(test,q,500,5,true,false,1000000000));
        assert(q<=600&&q-charge==balance.added&&!balance.lit);
        closeJ(test.cell.StoredJ+balance.added+test.heat,supply);
    }
    std::cout<<"PASS shared lamp and coil, 1204 boundary cases, four tick rates, receipts and safe disconnect\n";
}
