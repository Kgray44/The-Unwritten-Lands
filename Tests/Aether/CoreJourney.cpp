#include "Aether/Reach.h"
#include "Aether/Unloading.h"
#include "Aether/MillLeaf.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
static void finish(Reach& r){
    auto& m=r.model;
    auto& s=m.works.spar;
    assert(s.remaining==2&&s.escrow==11&&m.stock.parent(41)==53);
    assert(!r.command("dock core")&&!r.command("unlash")&&!r.command("charge dock"));
    auto stop=r;
    assert(stop.command("catch spar")&&stop.command("lower core"));
    assert(!stop.command("lower core")&&stop.model.stock.parent(41)==9&&stop.model.works.wasteJ==11);
    assert(r.tick(1999)&&!s.far&&r.tick(1)&&s.atDestination());
    assert(!r.command("lower core")&&!r.command("cross span"));
    Unloading pad;
    assert(pad.offer(m,{9,1},{10,2},76,{},true));
    assert(!pad.accept(m,{10,3},76,{},true)&&pad.decline({10,2},76));
    assert(!pad.accept(m,{10,2},76,{},true));
    assert(pad.offer(m,{9,1},{10,2},77,{},true)&&r.command("advance 1"));
    assert(!pad.accept(m,{10,2},77,{},true)&&m.stock.parent(41)==53);
    assert(pad.offer(m,{9,1},{10,2},78,{},true)&&pad.accept(m,{10,2},78,{},true));
    assert(!pad.accept(m,{10,2},78,{},true)&&m.stock.parent(41)==48);
    assert(!r.command("charge dock")&&!r.command("dock core"));
    auto test=r;
    auto& cell=test.model.site.dc.cell;
    cell.StoredJ=20;
    test.model.works.jam=true;
    assert(!test.command("charge dock")&&cell.StoredJ==20);
    test.model.works.jam=false;
    assert(test.command("charge dock")&&!test.command("charge dock")&&cell.StoredJ==10);
    assert(test.model.stock.core.joules==408&&test.model.site.dc.heat==2);
    for(auto c:{"crank","sling core","cross span","advance 3","dock core","seat core","unlash"})
        assert(r.command(c));
    assert(m.stock.parent(102)==9&&m.stock.parent(41)==900&&m.works.buffer==178);
    Reach restored;
    assert(restored.read(r.bytes(),31,32,33,34)&&millLeaf(restored.model)==millLeaf(m));
    assert(millLeaf(m).find("2 crystal landings")!=std::string::npos);
    std::cout<<"PASS both core crossings, one-shot guest, stale grants, catch and regulator balance\n";
}
int main(int argc,char** argv){
    Reach r;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream f(argv[2]);
        std::string bytes{std::istreambuf_iterator<char>(f),{}};
        assert(!r.read(bytes,31,32,33,35)&&!r.read(bytes.substr(0,bytes.size()-1),31,32,33,34));
        assert(r.read(bytes,31,32,33,34));finish(r);return 0;
    }
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    assert(courierFooting(r.shore,[](BankPoint){return SurveyPoint{true,false,5};}));
    for(auto bad:{SurveyPoint{},SurveyPoint{true,true,0},SurveyPoint{true,false,6}})
        assert(!courierFooting(r.shore,[&](BankPoint p){return p.y==105?bad:SurveyPoint{true,false,0};}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","fit wheel","equip","feed","advance 14","stow","gather 102","mount courier 102"})
        assert(r.command(c));
    auto& m=r.model;
    Focus stale;stale.expectedCore=m.stock.core.revision;
    assert(!r.command("sling core")&&r.command("detach core")&&!r.command("sling core",stale));
    assert(!r.command("sling core",{false}));
    auto serial=m.log.size()+1;
    assert(r.command("sling core")&&m.submit(serial,"sling core").ok);
    assert(!m.submit(serial,"lower core").ok&&!r.command("sling parcel")&&!r.command("seat core"));
    auto bad=m.works.spar;
    bad.delivery.Item=307;
    assert(!bad.valid(m.stock));
    assert(!r.command("cross span",{false})&&r.command("cross span")&&r.tick(1000));
    if(argc==3)std::ofstream(argv[2])<<r.bytes();
    finish(r);
}
