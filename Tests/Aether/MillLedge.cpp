#include "LanternWalk.h"
#include "Aether/MillLedge.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Course course;
    Confluence::RunOfRiver water(course.q);
    Reach r;
    assert(r.open(1166,32,36,34,*course.millBank(course.cascade(water))));
    const auto site=course.survey(r).value();
    Afterrain::Mark feet;
    LanternWalk walk{course,r,feet};
    assert(!MillLedge::authorized(r,9,site));
    assert(walk.move("north").ok&&r.gauge(9,r.model.log.size()+1,site,false,feet,{},true).ok);
    assert(!MillLedge::authorized(r,10,site)&&MillLedge::authorized(r,9,site));
    auto other=site;other.terrain++;
    assert(!MillLedge::authorized(r,9,other));
    other=site;other.socket++;
    assert(!MillLedge::authorized(r,9,other));
    const auto before=r.bytes();
    auto ground=[&](int x,int y){return walk.ground(x,y);};
    const auto l=MillLedge::find(site,true,ground),p=MillLedge::find(site,false,ground);
    using Stop=MillLedge::Stop;
    assert(l.checked==189&&l.wet==52&&l.uneven==137&&l.spread==26&&l.stop==Stop::Uneven);
    assert(p.checked==189&&p.wet==55&&p.uneven==109&&p.stop==Stop::Open&&p.spread==7&&p.reach==296);
    assert(!p.near(feet)&&!p.occupied(r.model)&&before==r.bytes()&&!water.takenMl());
    assert(walk.move("south").ok&&walk.move("west").ok&&walk.move("west").ok&&p.near(feet));
    assert(!p.near(p.centre));
    // A flooded interior sample must fail even if the four corners still fit.
    auto wet=MillLedge::inspect(site.lip,p.centre,[&](int x,int y){
        auto hit=ground(x,y);if(x==p.centre.x+12&&y==p.centre.y+12)hit.wet=true;return hit;
    });
    assert(wet.stop==Stop::Wet);
    assert(MillLedge::inspect(site.lip,p.centre,[](int,int){return SurveyPoint{};}).stop==Stop::Unknown);
    auto flat=[](int,int){return SurveyPoint{true,false,0};};
    assert(MillLedge::inspect({0,360,0},{},flat).stop==Stop::Far);
    assert(MillLedge::inspect({0,260,0},{},[](int x,int y){
        return SurveyPoint{true,false,!x&&y==130?50:0};}).stop==Stop::Buried);
    assert(MillLedge::inspect({0,260,0},{},[](int x,int){return SurveyPoint{true,std::abs(x)>60,0};}).stop==Stop::Approach);
    assert(walk.move("east").ok&&walk.move("east").ok);
    for(auto op:{"inspect","sketch","fit wheel"})assert(r.command(op));
    assert(p.occupied(r.model)&&r.model.stock.parent(52)==53&&!r.model.routedMl);
    assert(r.command("natural")&&!MillLedge::authorized(r,9,site));
    std::cout<<"PASS two banks, 378 candidate beds, 7 cm relief, 296 cm inlet, no grant\n";
}
