#include "Aether/Reach.h"
#include "Driftwood/Hydrostatics.h"
#include <cassert>
#include <iostream>

static double pass(int bearing,bool raised,int crew,double shelter,double offset){
    using namespace Driftwood;
    Aether::Reach r;
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","equip"})assert(r.command(c));
    assert(!r.command("fairwind 360")&&!r.command("fairwind 1.5")&&!r.command("fairwind 90",{false}));
    assert(r.model.stock.core.joules==600);
    assert(r.command("fairwind "+std::to_string(bearing))&&!r.command("fairwind 0"));
    assert(r.command("stow")&&!r.command("natural")&&r.bytes().empty()&&r.tick(9500));
    Hull hull;hull.count=crew;
    State state;state.keel={offset,0,-hull.draft()};
    Stroke strokes[2];Water blades[2];
    double impulse=0;
    for(int n=0;n<120;++n){
        Water points[Contacts];
        for(int i=0;i<Contacts;++i){
            auto at=state.keel+hull.station(i).yaw(state.yaw);
            auto air=r.wind({at.x,at.y,at.z},{},shelter,-2.,20.+n/120.);
            if(offset==40){assert(!air);air=Kestrel::Vec{};}
            assert(air);
            points[i]={true,0,-2,{}, {0,0,1},{air->x,air->y,0}};
        }
        auto result=advance(state,hull,points,strokes,blades,{raised,1.2,0},1./120.);
        impulse+=result.airForce.x/120.;
        assert(r.tick((n+1)*1000/120-n*1000/120));
    }
    assert(r.tick(9500)&&!r.wind({},{},1.,-2.,40.)&&r.model.stock.core.joules==400);
    assert(!r.bytes().empty()&&r.command("natural"));
    return impulse;
}
int main(){
    auto one=pass(0,true,1,1,0),pair=pass(0,true,2,1,0),reverse=pass(180,true,1,1,0);
    assert(one>1&&pair>1&&reverse< -1);
    assert(std::abs(pass(0,false,1,1,0))<1e-9&&std::abs(pass(0,true,1,0,0))<1e-9);
    assert(std::abs(pass(0,true,1,1,40))<1e-9);
    std::cout<<"PASS Driftwood sail impulse (N s) solo "<<one<<" pair "<<pair<<" opposite "<<reverse<<"\n";
}
