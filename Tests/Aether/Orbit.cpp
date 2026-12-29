#include "Aether/Orbit.h"
#include "Aether/Reach.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Reach r;
    assert(r.open(21,22,23,24,{{},{200,0,0},{200,80,0},{400,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","equip","light","aim","cast"})assert(r.command(c));
    auto& m=r.model;
    const auto core=m.stock.core.joules;
    const Seat maker{30,401},sera{31,402},other{31,403};
    Orbit host(1001);
    using Reply=Orbit::Reply;
    assert(!host.invite(m,other,maker,sera,{})&&!host.invite(m,maker,maker,sera,{false}));
    auto first=host.invite(m,maker,maker,sera,{});
    assert(first&&!host.reply(m,other,*first,Reply::Accept)&&!host.reply(m,sera,*first,Reply::Accept,{false}));
    assert(!r.command("accept")&&!r.command("orbit accept")&&r.bytes().empty());
    assert(host.reply(m,sera,*first,Reply::Decline)&&m.mote==1);
    auto second=host.invite(m,maker,maker,sera,{});
    assert(second&&!host.reply(m,sera,*first,Reply::Accept));
    assert(host.reply(m,sera,*second,Reply::Accept)&&host.recipient(m)==sera);
    auto count=m.log.size();
    assert(host.reply(m,sera,*second,Reply::Accept)&&m.log.size()==count);
    assert(!host.disconnect(m,other)&&host.disconnect(m,sera)&&m.mote==1);
    assert(!host.recipient(m)&&!host.reply(m,sera,*second,Reply::Accept));
    assert(m.stock.core.joules==core&&r.command("steer"));
    const auto claim=m.log.size()+1;
    assert(!m.submit(claim,"bind",{},10).ok&&m.submit(claim,"bind").ok);
    assert(m.submit(claim,"bind").ok&&!r.command("bind")&&m.lamp==300&&m.stock.core.joules==300);
    assert(r.command("stow"));
    Reach late;
    assert(late.read(r.bytes(),21,22,23,24)&&!host.recipient(late.model)&&late.model.lamp==300);
    std::cout<<"PASS declined, reordered, wrong connection, replayed and disconnected orbit, single socket claim\n";
}
