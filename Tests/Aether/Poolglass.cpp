#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
static const Poolglass::Point lip{0,100,-8};
static Result draw(Reach& r,std::string op,int cm=15,Id id=0,Id actor=9,Poolglass::Point feet=lip,Focus f={}){
    return r.weave(actor,id?id:r.model.log.size()+1,f,feet,op,[=](int,int){return cm;});
}
static void finish(Reach& r){
    auto& m=r.model;
    auto& p=m.pool;
    assert(r.millis==499&&p.owner==9&&p.source==41&&p.size()==4&&p.charge==75&&p.spent==25);
    auto cold=r.bytes();
    assert(r.tick(100000,false)&&r.bytes()==cold);
    auto empty=r;
    assert(empty.tick(14500)&&empty.model.pool.charge==5&&empty.tick(1)&&!empty.model.pool.charge);
    assert(empty.command("equip")&&!draw(empty,"fold pool").ok&&draw(empty,"clear pool").ok);
    auto paused=r;
    assert(paused.command("natural")&&paused.tick(999999)&&paused.command("awakening")&&paused.model.pool.charge==75);
    assert(r.command("equip"));
    auto full=r;
    full.model.stock.core.joules=600;
    assert(!draw(full,"fold pool").ok&&full.model.pool.charge==75);
    assert(!draw(r,"star 4").ok&&!draw(r,"clear pool").ok&&!draw(r,"fold pool",15,0,10).ok);
    assert(!draw(r,"fold pool",15,0,9,{}).ok&&m.stock.core.joules==497);
    const auto serial=m.log.size()+1;
    assert(draw(r,"fold pool",0,serial).ok&&draw(r,"fold pool",0,serial).ok);
    assert(!p.charge&&m.stock.core.joules==572&&!draw(r,"fold pool").ok);
    assert(draw(r,"star 4").ok&&draw(r,"ripple").ok&&!draw(r,"light pool",0).ok);
    assert(draw(r,"light pool").ok&&m.stock.core.joules==472&&r.command("stow")&&r.tick(1000000000));
    assert(!p.charge&&p.spent==100);
    Reach back;
    assert(back.read(r.bytes(),31,32,33,34)&&back.model.pool.identity==p.identity&&back.model.pool.size()==5);
    std::cout<<"PASS 25 J emitted, 75 J recovered once, 100 J second edition, dry recall, dormant identity\n";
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
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","equip"})assert(r.command(c));
    auto& m=r.model;
    Focus f;f.expectedCore=m.stock.core.revision+1;
    assert(!draw(r,"sound pool",15,0,9,lip,f).ok&&!draw(r,"sound pool",15,0,9,lip,{false}).ok);
    assert(!draw(r,"sound pool",0).ok&&!draw(r,"sound pool",501).ok&&!draw(r,"sound pool",15,0,9,{INT32_MIN,0,0}).ok);
    assert(!r.command("sky1 sound pool")&&!r.command("sound pool")&&m.stock.core.joules==600);
    const auto n=m.log.size()+1;
    for(auto bad:{"stars1 s12","stars1 x123","stars1 s122","stars1 r321","stars1 r01A","stars1 s1234567","stars1 r123 extra"})
        assert(!Poolglass::action(bad));
    assert(draw(r,"sound pool").ok&&draw(r,"sound pool",15,n).ok&&!draw(r,"star 2",15,n).ok);
    assert(!draw(r,"star 0").ok&&!draw(r,"star 10").ok&&m.stock.core.joules==597);
    for(auto c:{"star 1","star 2","star 3","star 5","ripple"})assert(draw(r,c).ok);
    assert(!draw(r,"light pool").ok&&r.tick(1000));
    auto limit=r;
    assert(draw(limit,"star 4").ok&&draw(limit,"star 6").ok&&!draw(limit,"star 7").ok);
    assert(draw(r,"light pool").ok&&r.command("stow")&&r.tick(5499));
    if(argc==3)std::ofstream(argv[2])<<r.bytes();
    finish(r);
}
