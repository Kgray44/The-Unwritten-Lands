#include "Aether/SternDrive.h"
#include "Aether/Reach.h"
#include "Driftwood/Hydrostatics.h"
#include <fstream>
#include <cassert>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach shore;
    auto& s=shore.model;
    SternDrive drive;
    Pilot seat{32,44,99,1,1,true,true};
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream input(argv[2],std::ios::binary);
        assert(shore.read({std::istreambuf_iterator<char>(input),{}},31,32,33,34));
        assert(s.jetEnabled&&s.jetPulses==1&&s.lastHull==44&&s.stock.core.joules==585);
        assert(!drive.control(s,seat,1,true)&&!drive.supply(s,seat,2,.1,true));
        assert(shore.command("disable jet")&&!drive.control(s,seat,3,false));
        std::cout<<"PASS cold pilot controls require new seat and release\n";return 0;
    }
    assert(shore.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","enable jet"})assert(shore.command(c));
    assert(!shore.command("jet1 44")&&!drive.control(s,seat,1,true));
    for(int i=0;i<8;++i){
        auto bad=seat;
        if(i==0)bad.occupants++;
        if(i==1)bad.crewRevision++;
        if(i==2)bad.connection++;
        if(i==3)bad.attached=false;
        if(i==4)bad.clear=false;
        if(i==5)bad.world++;
        if(i==6)bad.craft++;
        assert(drive.control(s,seat,0,false)&&drive.control(s,seat,1,true));
        assert(!drive.supply(s,bad,2,.1,i!=7)&&!drive.supply(s,seat,3,.1,true));
        assert(s.stock.core.joules==600);
    }
    // The host grants an auxiliary motor, never control of the rider.
    // Two distinct endpoints are modeled here, not UE network peers.
    {
        auto copy=s;
        Pilot pair=seat;pair.occupants=2;pair.passenger=100;pair.epoch=21;
        assert(!drive.control(copy,pair,100,true));
        assert(!drive.invite(copy,pair,100,100));
        auto ticket=drive.invite(copy,pair,99,100);
        assert(ticket&&!drive.answer(copy,pair,99,*ticket,110,true));
        assert(drive.answer(copy,pair,100,*ticket,120,false));
        assert(!drive.answer(copy,pair,100,*ticket,130,true));
        auto expired=drive.invite(copy,pair,99,200);
        assert(expired&&!drive.answer(copy,pair,100,*expired,10200,true));
        auto fresh=drive.invite(copy,pair,99,11000);
        assert(fresh&&!drive.answer(copy,pair,100,*ticket,11010,true));
        assert(drive.answer(copy,pair,100,*fresh,11020,true)&&drive.control(copy,pair,11025,true));
        const double dt=drive.supply(copy,pair,11030,1./120.,true);
        assert(dt>0);
        Driftwood::Hull two;two.count=2;
        Driftwood::State body;body.keel={0,0,-two.draft()};
        Driftwood::Water cells[Driftwood::Contacts],blades[2];
        for(auto& point:cells)point={true,0,-2,{}, {0,0,1},{}};
        Driftwood::Stroke strokes[2];
        assert(Driftwood::advance(body,two,cells,strokes,blades,{},dt,dt).jetN>0);
        assert(drive.answer(copy,pair,100,*fresh,11031,false)&&!drive.supply(copy,pair,11040,.1,true));
        auto again=drive.invite(copy,pair,99,11100);
        assert(again&&drive.answer(copy,pair,100,*again,11101,true)&&drive.control(copy,pair,11102,true));
        ++pair.crewRevision;
        assert(!drive.supply(copy,pair,11103,.1,true)&&copy.stock.core.joules==585);
        assert(!drive.answer(copy,pair,100,*again,11104,true));
        std::cout<<"PASS two-seat refusal, expiry, accepted impulse, revocation and changed crew\n";
    }
    for(int hz:{24,60,120}){
        auto trial=s;
        using namespace Driftwood;
        Hull hull;hull.count=1;
        State state;state.keel={0,0,-hull.draft()};
        auto drift=state;
        Water cells[Contacts],blades[2];
        for(auto& point:cells)point={true,0,-2,{}, {0,0,1},{}};
        Stroke strokes[2];
        assert(drive.control(trial,seat,0,false));
        double used=0,impulse=0;
        for(int i=1;i<=hz;++i){
            Id time=i*1000/hz;
            assert(drive.control(trial,seat,time,true));
            const double frame=drive.supply(trial,seat,time,1./hz,intake(cells));
            assert(frame>0&&!drive.supply(trial,seat,time,1./hz,true));
            for(int j=0;j<120/hz;++j){
                auto result=advance(state,hull,cells,strokes,blades,{},1./120.,frame*hz/120.);
                assert(std::abs(result.jetN/120.-result.jetReactionNs.length())<1.e-9);
                impulse+=result.jetReactionNs.length();used+=result.jetJ;
                assert(!advance(drift,hull,cells,strokes,blades,{},1./120.).jetJ);
            }
        }
        assert(impulse>5&&used<=10.000001&&used>9.99&&trial.jetPulses==1&&trial.stock.core.joules==585);
        assert(state.keel.x>drift.keel.x);
        auto second=seat;second.occupants=2;
        assert(!drive.supply(trial,second,1001,.1,true)&&trial.stock.core.joules==585);
        std::cout<<"PASS "<<hz<<" Hz pilot input, "<<impulse<<" N s, "<<used<<" J work bound, x "<<state.keel.x<<" vs "<<drift.keel.x<<" m\n";
        if(hz==120)s=trial;
    }
    if(argc==3)std::ofstream(argv[2],std::ios::binary)<<shore.bytes();
}
