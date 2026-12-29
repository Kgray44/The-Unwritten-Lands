#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach r;
    auto& m=r.model;
    auto& dc=m.site.dc;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream input(argv[2],std::ios::binary);
        assert(input&&r.read({std::istreambuf_iterator<char>(input),{}},31,32,33,34));
        assert(m.leadCm==301&&m.lineLive()&&dc.light>0&&r.tick(1000000000));
        assert(!m.lineLive()&&dc.cell.StoredJ==0&&std::abs(dc.light+dc.heat-dc.input)<1e-8);
        std::cout<<"PASS cold wired lamp "<<dc.input<<" J in, "<<dc.light<<" J lamp, "<<dc.heat<<" J heat\n";
        return 0;
    }
    auto start=[&](int x){
        assert(r.open(31,32,33,34,{{},{x,0,0},{x,80,0},{x+180,0,0}}));
        assert(r.command("inspect")&&r.command("sketch"));
    };
    start(530);assert(!r.command("lay pair")&&!r.command("wire 10"));
    start(300);assert(!r.command("lay pair",{false})&&!r.command("lay pair",{true,false}));
    assert(r.command("lay pair")&&!r.command("lay pair")&&!m.lineLive());
    for(int i=0;i<3;++i)assert(r.command("crank"));
    assert(m.lineLive()&&m.stock.core.joules==600);
    const auto energy=dc.cell.StoredJ;
    const auto frozen=dc.probes;
    assert(frozen.count==3&&frozen.read(8,true).count==0&&frozen.read(NAN,false).count==0);
    assert(r.tick(5000,false)&&dc.cell.StoredJ==energy&&dc.light==0);
    assert(r.tick(1000)&&dc.light>0&&std::abs(dc.input-dc.heat-dc.light-dc.cell.StoredJ)<1e-8);
    const auto state=r.bytes();
    auto scope=dc.probes.read(8,true);
    assert(scope.trigger==3&&scope.count==4&&scope.seconds==4&&frozen.count==3&&r.bytes()==state);
    assert(scope.rows[0].charging&&!scope.rows[3].charging&&scope.rows[3].inW>scope.rows[3].outW);
    if(argc==3){std::ofstream out(argv[2],std::ios::binary);out<<r.bytes();out.close();assert(out);}
    auto clone=r;
    assert(clone.tick(1000000)&&!clone.model.lineLive());
    assert(r.command("unplug line")&&!m.lineLive());
    const auto rest=dc.cell.StoredJ;
    assert(r.tick(60000)&&dc.cell.StoredJ==rest&&r.command("lay pair"));
    for(int i=0;i<100;++i)assert(r.tick(100));
    const auto clipped=dc.probes.read(32,false);
    assert(clipped.count>4&&clipped.rows[clipped.count-1].seconds<1.);
    for(int i=0;i<80;++i)scope=dc.probes.read(8,false);
    assert(!m.lineLive()&&std::abs(dc.light-clone.model.site.dc.light)<1e-8);
}
