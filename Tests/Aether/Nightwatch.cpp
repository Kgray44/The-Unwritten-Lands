#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach r;
    auto& m=r.model;
    auto& w=m.watch;
    auto& core=m.stock.core.joules;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2]);std::string data((std::istreambuf_iterator<char>(in)),{});
        assert(r.read(data,31,32,33,34)&&r.bytes()==data&&w.learned&&m.lamp==107);
        assert(r.tick(500)&&m.lamp==102&&m.burnW()==1&&r.tick(90000)&&m.lamp==12&&w.closed());
        assert(r.command("unbind")&&core==306&&!r.command("unbind"));
        std::cout<<"PASS cold shutter half-second, 90 s tail and one 12 J recovery\n";return 0;
    }
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","equip","light","aim","cast","steer","bind"})
        assert(r.command(c));
    auto n=m.log.size()+1;
    assert(!r.command("predict split")&&!r.command("watch 120")&&!m.submit(n,"test bright",{},10).ok);
    Focus stale;stale.expectedCore=m.stock.core.revision;
    assert(!r.command("test low",{false})&&!r.command("test low",{true,false})&&!r.command("test low",{true,true,false}));
    assert(r.command("test bright")&&m.submit(n,"test bright").ok&&!m.submit(n,"test low").ok);
    assert(!r.command("lamp bearing")&&!r.command("open path")&&!r.command("test low"));
    assert(r.tick(2000)&&m.lamp==290&&core==298&&!w.bright);
    auto abort=r;
    assert(abort.command("stop watch")&&!abort.model.watch.bright&&abort.command("unbind")&&abort.model.stock.core.joules==588);
    assert(r.tick(10000,false)&&m.lamp==290&&r.tick(2000)&&w.bright==20&&m.lamp==280);
    assert(!r.command("test low",stale)&&r.command("test low")&&r.tick(4000)&&w.low==4);
    assert(m.lamp==276&&core==296);
    auto miss=r;
    assert(miss.command("predict high")&&miss.tick(8000)&&!miss.model.watch.learned&&!miss.command("watch 120"));
    assert(miss.command("predict split")&&miss.tick(8000)&&miss.model.watch.crossed==1);
    assert(!miss.command("watch 240")&&miss.command("watch 120"));
    assert(r.command("predict split")&&r.tick(7999)&&!w.learned&&r.tick(1)&&w.learned);
    auto prior=m.save();
    for(int i=0;i<100;++i)assert(w.page(m).find("keep 12 J")!=std::string::npos);
    assert(m.save()==prior&&m.lamp==252&&core==294&&m.works.wasteJ==6);
    auto longRun=r;
    assert(longRun.command("watch 240")&&longRun.model.burnW()==1&&longRun.tick(1000000000000ULL));
    assert(longRun.model.lamp==12&&!longRun.model.burnW());
    auto changed=r;
    ++changed.model.lampEdition;
    assert(!changed.command("watch 120"));
    assert(r.command("watch 120")&&r.command("stow"));
    auto start=r.bytes();
    assert(!start.empty()&&r.tick(29500)&&m.lamp==107);
    if(argc==3){std::ofstream(argv[2])<<r.bytes();return 0;}
    assert(r.command("natural")&&!m.awake&&w.closed()&&r.tick(50000)&&r.command("awakening")&&m.lamp==107);
    assert(r.tick(9000)&&m.lamp==107&&r.command("stop watch")&&r.tick(1000)&&m.lamp==102);
    for(int step:{1,8,20,1000,30000,120000}){
        Reach test;assert(test.read(start,31,32,33,34));
        for(int t=0;t<120000;t+=step)assert(test.tick(step));
        assert(test.model.lamp==12&&test.model.watch.spent==240&&test.model.stock.core.joules==294);
    }
    for(int q=0;q<=300;++q)for(int span:{120,240}){
        const int t=w.lead(q,span);
        if(t<0){assert(q<span+10);continue;}
        assert(t<=span&&q-span-t*4>=10&&(t==span||q-span-(t+1)*4<10));
    }
    std::cout<<"PASS Nightwatch 602 reserves, six clocks, interrupted probes, failed hypothesis, Natural isolation\n";
}
