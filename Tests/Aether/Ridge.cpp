#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;

static bool act(Session& s,const std::string& c){return s.submit(s.log.size()+1,c).ok;}
static void balance(const Session& s){
    const auto& d=s.deck;
    const double stored=d.kinetic(d.flightMass)+d.potential+d.gradeJ+s.lift.source;
    assert(std::abs(stored+d.heat+d.dissipated-2500-d.windJ)<1e-7);
    assert(d.dissipated>=-1e-8&&d.heat>=0);
    assert(std::abs(d.potential-d.heightCm*.01*d.flightMass*9.81)<1e-7);
}
static void finish(Reach& r){
    auto& m=r.model;auto& w=m.works;auto& car=w.rail;
    assert(car.hook==2&&m.stock.parent(307)==54&&!r.command("lower cabin")&&!r.command("slide hook"));
    auto jam=r;
    assert(jam.tick(1000)&&jam.command("obstruct")&&!jam.command("slide hook"));
    for(int n=0;n<2;++n)assert(r.tick(1000)&&r.command("slide hook"));
    assert(car.hook==4&&r.tick(1000)&&!r.command("slide hook"));
    assert(r.command("open breaker")&&r.command("lower cabin")&&r.tick(4000));
    assert(r.command("unload cart")&&!r.command("unload cart")&&m.stock.parent(307)==306);
    assert(!r.command("restore track")&&m.site.away&&w.buffer==128);
    assert(std::abs(car.driveHeat+car.brakeHeat-52)<1e-7);
    assert(m.site.bermG==1000&&m.site.soilG==1000);
    std::cout<<"PASS overhead transfer 60 cm, 52 J, parcel at #306, remaining "<<w.buffer<<" J\n";
}
int main(int argc,char** argv){
    Reach r;
    Session s;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream f(argv[2]),g(std::string(argv[2])+".hook");
        assert(s.restore({std::istreambuf_iterator<char>(f),{}}));
        assert(!s.deck.busy()&&s.deck.ridge&&s.deck.x>12&&s.deck.groundCm==798&&s.lift.source==1141);
        balance(s);
        assert(r.read({std::istreambuf_iterator<char>(g),{}},31,32,33,34));
        finish(r);return 0;
    }
    assert(!act(s,"rig ridge")&&AirDeck::terrain(NAN,0)<0&&AirDeck::terrain(29,0)<0);
    for(auto c:{"awakening","prepared","rig ridge","board deck 80","launch ship","spread sail"})assert(act(s,c));
    assert(s.deck.groundCm==824&&!act(s,"fly fore")&&!act(s,"snub rope"));
    auto base=s;
    assert(act(s,"nose down")&&act(s,"bank right")&&!s.submit(s.log.size()+1,"nose up",{},10).ok);
    auto split=s;
    assert(act(s,"advance 2")&&act(split,"advance 1")&&act(split,"advance 1"));
    assert(s.deck.x==split.deck.x&&s.deck.y==split.deck.y&&s.lift.source==split.lift.source);
    assert(s.deck.y>.6&&s.deck.x>.6&&s.deck.heightCm==47&&s.deck.groundCm==827);balance(s);
    assert(act(s,"trim level")&&act(s,"breeze 400 0")&&act(s,"advance 12"));balance(s);
    assert(s.deck.groundCm+s.deck.heightCm==874&&s.deck.heightCm==76);
    assert(act(s,"approach")&&act(s,"advance 8")&&act(s,"leave deck"));balance(s);
    std::cout<<"PASS "<<s.deck.status(s.lift.source)<<"\n";
    auto caught=base;
    assert(act(caught,"breeze 400 0")&&act(caught,"advance 150"));
    assert(!caught.deck.aloft&&!caught.deck.stopReason.empty());balance(caught);
    std::cout<<"PASS caught "<<caught.deck.stopReason<<" at "<<caught.deck.x<<" m\n";
    for(auto steer:{"nose up","nose down","bank left","bank right"}){
        auto a=base;
        assert(act(a,steer)&&act(a,steer)&&!act(a,steer));
        assert(act(a,"advance 1")&&act(a,"lost footing")&&!a.deck.roll&&!a.deck.pitch);balance(a);
        auto low=base;
        low.deck.heat+=low.lift.source-30;low.lift.source=30;
        assert(act(low,steer)&&act(low,"advance 1000000000")&&!low.deck.aloft);balance(low);
    }
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","fit wheel","equip","feed",
                "advance 14","stow","bank soil","fit track","open breaker","rig cabin","load cart",
                "trim cart","close breaker","raise cabin","advance 4"})assert(r.command(c));
    assert(!r.command("slide hook")&&r.command("bank soil")&&!r.command("slide hook",{false}));
    auto poor=r;
    poor.model.works.buffer=1;
    assert(!poor.command("slide hook")&&!poor.model.works.rail.hook&&poor.model.works.buffer==1);
    assert(r.command("slide hook")&&!r.command("slide hook")&&r.tick(999)&&!r.command("slide hook"));
    assert(r.tick(1)&&r.command("slide hook"));
    if(argc==3){
        std::ofstream(argv[2])<<s.save();
        std::ofstream(std::string(argv[2])+".hook")<<r.bytes();
    }
    finish(r);
}
