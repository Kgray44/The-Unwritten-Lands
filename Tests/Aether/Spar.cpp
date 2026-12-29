#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
static Reach mill(){
    Reach r;
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","fit wheel","equip","feed","advance 14","stow","gather 102"})
        assert(r.command(c));
    assert(r.model.stock.parent(102)==9&&r.model.works.buffer==200);
    return r;
}
static void finish(Reach& r){
    auto& m=r.model;auto& w=m.works;
    assert(w.spar.remaining==2&&w.spar.escrow==14&&w.wasteJ==0&&w.buffer==186&&m.stock.parent(307)==53);
    assert(!r.command("natural")&&!r.command("receive parcel")&&!r.command("unlash"));
    assert(r.tick(1999)&&!w.spar.far&&r.tick(1)&&w.spar.far);
    assert(r.command("receive parcel")&&!r.command("receive parcel")&&m.stock.parent(307)==306);
    assert(!r.command("unlash")&&r.command("cross span")&&r.tick(3000));
    assert(w.buffer==175&&w.wasteJ==25&&r.command("unlash")&&!r.command("unlash"));
    assert(m.stock.parent(102)==9&&m.stock.parent(101)==900&&m.stock.parent(307)==306);
    assert(r.command("disassemble")&&r.command("gather 102")&&r.command("assemble")&&m.shaft==102);
    Reach check;
    assert(check.read(r.bytes(),31,32,33,34)&&check.model.stock.parent(102)==900);
    std::cout<<"PASS whole spar returned into staff, one parcel #306, 175 J left\n";
}
int main(int argc,char** argv){
    Reach r;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream f(argv[2]);
        std::string bytes{std::istreambuf_iterator<char>(f),{}};
        assert(!r.read(bytes,31,32,33,35)&&!r.read(bytes,31,33,33,34)&&!r.read(bytes.substr(0,bytes.size()-1),31,32,33,34));
        assert(r.read(bytes,31,32,33,34));finish(r);return 0;
    }
    r=mill();
    auto& m=r.model;
    auto before=r.bytes();
    assert(!before.empty());
    Focus stale;stale.expectedStock=m.stock.graph.Revision-1;
    assert(!r.command("mount courier 102",stale)&&!r.command("mount courier 101"));
    assert(!m.submit(m.log.size()+1,"mount courier 102",{},10).ok);
    assert(!r.command("mount crane 102")&&!r.command("mount courier 102",{false})&&r.bytes()==before);
    auto protectedLot=r;
    protectedLot.model.bench.wood.Members[0].Protected=true;
    assert(!protectedLot.command("mount courier 102"));
    auto shortLot=r;
    shortLot.model.stock.graph.Nodes[Quartermaster::FindPack(m.stock.graph,102)].Shell.EnvelopeMm[0]--;
    assert(!shortLot.command("mount courier 102"));
    auto crane=r;
    for(auto c:{"bank soil","bank soil","mount crane 102","sling parcel","cross span","advance 3","receive parcel"})
        assert(crane.command(c));
    assert(crane.model.stock.parent(307)==306&&crane.model.works.buffer==173);
    const auto serial=m.log.size()+1;
    assert(r.command("mount courier 102")&&m.stock.parent(102)==53&&m.bench.wood.Count==0);
    assert(m.submit(serial,"mount courier 102").ok&&!m.submit(serial,"unlash").ok&&!r.command("mount courier 102"));
    assert(!r.command("mark pad")&&!r.command("fit track")&&!r.command("gather 102"));
    assert(r.command("sling parcel")&&!r.command("sling parcel"));
    auto poor=r;
    poor.model.works.buffer=13;
    assert(!poor.command("cross span")&&poor.model.works.buffer==13);
    assert(r.command("cross span")&&!r.command("cross span")&&r.tick(1000));
    auto caught=r;
    assert(caught.command("catch spar")&&!caught.command("catch spar")&&caught.model.works.buffer==186&&caught.model.works.wasteJ==14);
    assert(caught.command("receive parcel")&&caught.model.stock.parent(307)==305);
    if(argc==3)std::ofstream(argv[2])<<r.bytes();
    finish(r);
}
