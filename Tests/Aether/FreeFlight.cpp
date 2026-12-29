#include "Aether/DeckCrew.h"
#include "Aether/Reach.h"
#include <cassert>
#include <iostream>

using namespace Aether;
static bool act(Session& s,std::string c){return s.submit(s.log.size()+1,c).ok;}
int main(){
    Session base;
    for(auto c:{"awakening","prepared","rig deck","board deck 80"})assert(act(base,c));
    auto shared=base;
    DeckCrew crew;
    Seat owner{9,1},guest{10,2};
    assert(!crew.invite(shared,owner,owner));
    auto id=crew.invite(shared,owner,guest);
    assert(id&&!crew.reply(shared,{10,3},id,1,"accept deck"));
    assert(!crew.reply(shared,guest,id,1,"accept deck",{false}));
    assert(act(shared,"advance 10")&&!crew.reply(shared,guest,id,1,"accept deck"));
    assert(!shared.deck.invited&&act(shared,"launch ship"));
    assert(!act(shared,"invite aboard")&&!act(shared,"natural"));
    auto calm=shared;
    assert(act(calm,"spread sail")&&act(calm,"turn port")&&act(calm,"advance 6"));
    assert(!calm.deck.x&&!calm.deck.y&&!calm.deck.windJ);
    assert(!act(calm,"breeze 2000 1")&&!act(calm,"breeze nan 0")&&!act(calm,"breeze 1 0x"));
    assert(act(calm,"breeze 400 0"));
    auto rope=calm;
    assert(!act(rope,"snub rope")&&act(rope,"advance 2"));
    int ready=rope.lift.source;
    assert(act(rope,"snub rope")&&!act(rope,"snub rope")&&rope.lift.source==ready-5);
    assert(rope.deck.tension<=300&&!rope.deck.sailing&&rope.deck.vx==0);
    assert(std::abs(rope.deck.dissipated-rope.deck.windJ)<1.e-8);
    std::cout<<"PASS snub "<<rope.deck.tension<<" N, "<<rope.deck.stretch<<" m, 5 J\n";
    auto unsafe=calm;
    unsafe.deck.x=1.99;unsafe.deck.vx=1;
    assert(!act(unsafe,"snub rope")&&unsafe.deck.vx==1&&unsafe.deck.x==1.99);
    auto port=calm,star=calm;
    assert(act(star,"turn starboard")&&act(star,"advance 10")&&act(port,"advance 10"));
    for(int n=0;n<10;++n)assert(act(calm,"advance 1"));
    auto& d=port.deck;
    assert(d.x>2&&d.y<0&&d.y==-star.deck.y&&d.x==star.deck.x);
    assert(calm.deck.x==d.x&&calm.deck.y==d.y&&calm.lift.source==port.lift.source);
    assert(std::abs(d.kinetic(d.flightMass)+d.dissipated-d.windJ)<1e-8&&d.dissipated>0);
    std::cout<<"PASS continuous sail "<<d.x<<","<<d.y<<" m, wind "<<d.windJ<<" J, kinetic "<<d.kinetic(d.flightMass)<<" J\n";
    assert(act(port,"reef sail")&&act(port,"land ship")&&act(port,"leave deck"));
    assert(std::abs(d.dissipated-d.windJ)<1e-8&&std::abs(d.heat+port.lift.source-2500)<1e-8);
    Session cold;
    assert(cold.restore(port.save())&&cold.deck.x==d.x&&!cold.deck.sailing&&!cold.deck.busy());
    assert(act(calm,"advance 1000000000")&&!calm.deck.aloft);
    assert(std::abs(calm.deck.heat+calm.lift.source-2500)<1e-8);
    Reach field;
    assert(field.open(11,12,13,14,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","equip","light","aim","cast","steer","bind"})
        assert(field.command(c));
    auto& s=field.model;
    auto binding=s.binding;
    auto before=s.save();
    assert(!field.bearing(14,binding,10,1,1,true)&&!field.bearing(14,binding,9,0,NAN,true));
    assert(!field.bearing(14,binding,9,0,3001,true)&&!field.bearing(15,binding,9,1,1,true));
    assert(!field.bearing(14,binding,9,1,1,false)&&!field.bearing(14,binding+1,9,1,1,true));
    assert(s.save()==before);
    int core=s.stock.core.joules,lamp=s.lamp;
    assert(field.bearing(14,binding,9,0,100,true)==90.);
    assert(!field.bearing(14,binding,9,0,100,true)&&s.stock.core.joules==core-2&&s.lamp==lamp-1);
    assert(field.command("stow"));
    Reach reader;
    assert(reader.read(field.bytes(),11,12,13,14)&&reader.model.lamp==lamp-1);
    assert(reader.command("equip")&&!reader.bearing(14,binding,9,1,1,true));
    assert(reader.tick(1000)&&reader.bearing(14,binding,9,1,0,true)==0.);
    std::cout<<"PASS private compass stale socket, absent host, distance, permission, 3 J pulse and persisted cooldown\n";
}
