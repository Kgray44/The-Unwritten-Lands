#include "Aether/DeckCrew.h"
#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>

using namespace Aether;
static bool act(Session& s,std::string c){return s.submit(s.log.size()+1,c).ok;}
static void balance(const Session& s){
    const auto& d=s.deck;
    assert(std::abs(d.heat+d.potential+s.lift.source-2500)<1e-7);
    assert(std::abs(d.kinetic(d.flightMass)+d.dissipated-d.windJ)<1e-7);
    assert(std::abs(d.potential-d.heightCm*.01*9.81*d.flightMass)<1e-7);
}
static void kitchen(Reach& r){
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","equip","fit wheel","feed",
                "advance 14","stow","bank soil","pump","gate","fridge","warm plate","advance 3"})
        assert(r.command(c));
    assert(!r.command("warm plate")&&r.model.works.plateJ==15);
}
int main(int argc,char** argv){
    Session s;
    Reach r;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream file(argv[2],std::ios::binary),meal(std::string(argv[2])+".meal",std::ios::binary);
        assert(s.restore({std::istreambuf_iterator<char>(file),{}}));
        assert(!s.deck.busy()&&!s.deck.heightCm&&s.deck.yaw<0&&!s.deck.omega);
        balance(s);
        assert(r.read({std::istreambuf_iterator<char>(meal),{}},31,32,33,34));
        assert(r.model.works.plateJ==15&&r.command("serve meal")&&!r.command("serve meal"));
        assert(r.model.works.foodHeat==95&&r.model.works.heatRoom==10);
        std::cout<<"PASS cold grounded heading and single heat transfer\n";return 0;
    }
    for(auto c:{"awakening","prepared","rig deck","board deck 80"})assert(act(s,c));
    auto two=s;
    DeckCrew grant;
    auto ticket=grant.invite(two,{9,1},{10,2});
    assert(ticket&&grant.reply(two,{10,2},ticket,1,"accept deck"));
    assert(act(two,"launch ship")&&act(two,"climb")&&act(two,"advance 1")&&two.deck.heightCm==55);
    assert(grant.reply(two,{10,2},ticket,2,"walk left")&&grant.reply(two,{10,2},ticket,3,"walk aft"));
    assert(act(two,"walk fore")&&!two.deck.thrustRoom()&&act(two,"advance 1"));
    assert(!two.deck.vertical&&two.deck.heightCm==55&&!act(two,"climb"));
    assert(grant.leave(two,{10,2})&&!two.deck.aloft);balance(two);
    assert(!act(s,"climb")&&act(s,"launch ship")&&act(s,"spread sail")&&act(s,"free yaw"));
    auto calm=s;
    assert(act(calm,"turn port")&&act(calm,"advance 3")&&calm.deck.yaw==0);
    assert(act(s,"breeze 400 0")&&act(s,"climb"));
    auto star=s;
    assert(act(star,"turn starboard")&&act(s,"turn port"));
    assert(act(star,"advance 5"));
    for(int n=0;n<5;n++){assert(act(s,"advance 1"));balance(s);}
    assert(s.deck.yaw<0&&std::abs(s.deck.yaw+star.deck.yaw)<1.e-9&&s.deck.heightCm==75);
    std::cout<<"PASS yaw "<<s.deck.yaw*180/Kestrel::Pi<<" degrees, height 75 cm, rig "<<s.lift.source<<" J\n";
    assert(act(s,"lock yaw")&&!s.deck.omega&&act(s,"level")&&act(s,"descend")&&act(s,"advance 2"));
    assert(s.deck.heightCm==65&&act(s,"approach")&&!act(s,"climb")&&!act(s,"leave deck"));
    assert(act(s,"advance 6")&&s.deck.heightCm==5&&s.save().empty());
    assert(act(s,"advance 1")&&!s.deck.aloft&&act(s,"leave deck"));balance(s);
    std::cout<<"PASS controlled landing "<<s.deck.status(s.lift.source)<<"\n";
    kitchen(r);
    if(argc==3){
        std::ofstream(argv[2],std::ios::binary)<<s.save();
        std::ofstream(std::string(argv[2])+".meal",std::ios::binary)<<r.bytes();
    }
    assert(r.command("serve meal")&&!r.command("serve meal"));
    auto& m=r.model;
    assert(m.works.foodHeat==95&&m.works.heatRoom==10);
    assert(std::abs(m.works.buffer+m.works.wasteJ+m.site.dc.cell.StoredJ+m.site.dc.heat+m.works.foodHeat+m.works.heatRoom+m.stock.core.joules-700)<1.e-7);
    assert(!r.command("sustain bell")&&r.command("induce")&&r.command("bell"));
    assert(!r.command("sustain bell")&&r.tick(4000)&&r.command("disconnect probe"));
    assert(!r.command("sustain bell")&&r.command("attach probe"));
    const auto cell=m.site.dc.cell.StoredJ,heat=m.works.wasteJ;
    assert(r.command("sustain bell")&&m.site.vibrationJ==10&&r.command("damp bell")&&!r.command("damp bell"));
    assert(cell-m.site.dc.cell.StoredJ==5&&m.works.wasteJ-heat==11);
    std::cout<<"PASS plate 20 J -> 15 J meal, 5 J loss. Bell 6 + 5 J to 11 J damped\n";
}
