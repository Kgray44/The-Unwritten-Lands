#include "Course.h"
#include "WaterBench.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach r;
    auto& m=r.model;
    auto& w=m.works;
    auto board=std::make_unique<MR::Workbench>();
    MR::Grant g{57,203,Ingenuity::Forge::Spatial::Access::Edit};
    RigImage rig;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2],std::ios::binary);
        std::string data{std::istreambuf_iterator<char>(in),{}};
        assert(rig.split(data,32,34)&&r.read(data,1166,32,33,34));
        ++g.Binding;board->Refresh(g);
        assert(rig.mount(*board,g)&&m.waterBoard==57&&w.headerMl==8501&&w.balanced());
        assert(w.rootMl==100&&w.gardenMl==100&&w.basinMl==4800);
        assert(std::abs(board->C.Power.InputJ-m.millMicroJ/1.e6)<1.e-6);
        std::cout<<"PASS cold cistern and paired board\n";return 0;
    }
    Course course;
    Confluence::RunOfRiver ledger(course.q);
    auto s=course.first(ledger);
    assert(r.open(1166,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel"})assert(r.command(cmd));
    auto fill=[&](Id tick){return Turbine::run(r,{},[&](auto take){
        return ledger.turn(tick,s,take,Confluence::RunOfRiver::Route::Store);
    },true).ok;};
    const auto empty=r;
    assert(fill(1000)&&ledger.takenMl()==13501&&!ledger.tailMl()&&w.headerMl==13501);
    assert(r.tick(1000)&&!fill(1000));
    assert(fitMill(*board,g));
    auto old=board->View.Seen;auto rev=w.waterRevision;
    auto turn=[&](){return WaterWorkshop::turn(*board,g,old,rev,m);};
    auto denied=g;denied.Mode=Ingenuity::Forge::Spatial::Access::Absent;
    auto before=r.bytes();
    assert(!WaterWorkshop::turn(*board,denied,old,rev,m)&&!WaterWorkshop::turn(*board,g,old,rev+1,m));
    assert(before==r.bytes()&&!board->C.Power.InputJ&&!r.command("wheel2 57 1 100"));
    // Force a refusal at publication after both simulated half steps.
    m.waterBoard=66;
    assert(!turn()&&board->View.Seen==old&&!board->C.Power.InputJ&&w.headerMl==13501&&!w.gardenMl);
    m.waterBoard=0;
    assert(turn());
    std::cout<<"PASS shaft "<<board->C.Power.InputJ<<" J stored "<<board->C.Power.StoredJ<<" J garden "<<w.gardenMl<<" mL\n";
    assert(w.headerMl==8501&&w.gardenMl==200&&w.basinMl==4800&&w.balanced());
    assert(!turn()&&r.tick(1000)&&!turn()&&r.command("water garden"));
    assert(m.site.plot.VolumeCm3==12&&w.rootMl==100&&w.balanced());
    assert(!rig.capture(*board,g,{32,34,57,1}));
    while(board->C.Built.Wires){
        using namespace Ingenuity::Forge::Spatial;
        auto id=board->C.Built.Cables[0].Id;
        assert(board->Act(g,board->View.Seen,Operation::Remove,id).Status==Ingenuity::Forge::Spatial::Result::Committed);
    }
    assert(rig.capture(*board,g,{32,34,57,1}));
    if(argc==3)std::ofstream(argv[2],std::ios::binary)<<rig.pair(r.bytes());
    assert(fill(2000)&&r.tick(1000)&&!fill(3000)&&ledger.takenMl()==27002);
    // A refused overfill leaves the same second for an in-stream load.
    assert(ledger.turn(3000,s,[&](auto shot){
        assert(!ledger.turn(4000,shot,[](auto){return true;}));
        return true;
    }));
    assert(ledger.takenMl()==40503&&ledger.tailMl()==13501);
    // Re-run from an empty bank at a different surveyed inlet.
    r=empty;
    s=course.steepest(ledger);
    board=std::make_unique<MR::Workbench>();
    assert(fitMill(*board,g));
    for(int i=0;i<7;++i)assert(fill(10000+1000*i)&&r.tick(1000));
    old=board->View.Seen;rev=w.waterRevision;
    assert(turn());
    std::cout<<"PASS steep "<<s.dropMm<<" mm, shaft "<<board->C.Power.InputJ<<" J stored "<<board->C.Power.StoredJ<<" J garden "<<w.gardenMl<<" mL"<<std::endl;
    assert(w.balanced()&&board->C.Power.StoredJ>0);
    assert(!r.command("tank1 4 12 833 5207"));
}
