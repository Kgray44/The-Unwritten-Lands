#include "Aether/Reach.h"
#include "Aether/WorkshopTap.h"
#include "Aether/RigImage.h"
#include <cassert>
#include <memory>
#include <fstream>
#include <iostream>
using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
int main(int argc,char** argv){
    namespace MR=Ingenuity::Forge::MachineRecord;
    Aether::Reach r;
    const MR::Key key{32,34,41,601};
    MR::Buffer bytes;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2],std::ios::binary);
        std::string data{std::istreambuf_iterator<char>(in),{}};
        Aether::RigImage rig;
        auto badHost=data;assert(!rig.split(badHost,32,9)&&!rig.pending());
        auto badWorld=data;
        assert(!rig.split(badWorld,99,34)&&!rig.pending()&&badWorld==data);
        assert(rig.split(data,32,34)&&rig.pending()&&rig.x==1234&&rig.yaw==-3200);
        assert(in&&r.read(data,31,32,33,34));
        assert(r.model.stock.core.joules==593&&!r.command("workshop8"));
        bytes=rig.bytes;
        assert(bytes.Size&&bytes.Data[4]==3);
        auto board=std::make_unique<Workbench>();
        const Grant fresh{41,302,Access::Edit};
        board->Refresh(fresh);
        bool consumed=false;
        auto admit=[&](const auto& id,MR::Bytes data){
            if(consumed||id!=key||!std::ranges::equal(bytes.View(),data))return false;
            consumed=true;return true;
        };
        auto bad=bytes;bad.Data[12]^=2;
        assert(!MR::Restore(*board,fresh,key,bad.View(),admit)&&!consumed);
        const Grant old{41,301,Access::Edit};
        board->Refresh(old);assert(!rig.mount(*board,old)&&rig.pending());
        board->Refresh(fresh);
        assert(rig.mount(*board,fresh)&&!rig.pending());
        const auto& power=board->C.Power;
        assert(power.ExportedJ==8&&std::abs(power.StoredJ-66.81780369)<1.e-7);
        assert(std::abs(power.Balance(board->C.Network))<1.e-7);
        auto second=std::make_unique<Workbench>();second->Refresh(fresh);
        assert(!rig.mount(*second,fresh)&&!second->C.Power.StoredJ);
        std::cout<<"PASS restored V3 workshop 66.81780369 J, one 8 J export, refused second admission\n";
        std::cout<<"PASS workshop cold read 593 J\n";return 0;
    }
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","equip","fit wheel","feed","advance 1","stow"})
        assert(r.command(c));
    auto& m=r.model;
    assert(m.stock.core.joules==585&&!r.command("workshop8"));
    auto owner=std::make_unique<Workbench>();
    auto& w=*owner;
    const Grant g{41,301,Access::Edit};
    w.Refresh(g);
    const auto& seen=w.View.Seen;
    auto act=[&](Operation op,Id item=0){assert(w.Act(g,seen,op,item).Status==Result::Committed);};
    auto place=[&](Request q){
        auto p=w.Preview(g,seen,q);
        assert(p.State.Status==Result::Preview&&w.Submit(g,p.Key).Status==Result::Committed);
        return p.Item;
    };
    auto put=[&](Kind kind,double y,double z){
        auto p=Make(kind);p.Pos={33.,y,z};return place(Placement{p});
    };
    act(Operation::Starter);
    const auto gen=w.C.Built.Parts[7].Id;
    const auto sw=put(Kind::Switch,25,232),cell=put(Kind::Battery,65,142);
    place(Wire{0,gen,sw,0,0});place(Wire{0,sw,cell,1,0});place(Wire{0,cell,gen,1,1});
    const auto& p=w.C.Power;
    auto aim=[&](int pin){
        const Vec eye{-150,65,162};
        auto d=w.C.Built.Parts[w.C.Built.Index(cell)].Post(pin)-eye;
        return WalkInstall::Aim(w,g,eye,eye,d*(1./d.Norm()),{});
    };
    Aether::WorkshopTap tap;
    auto hit=aim(0);
    assert(hit.Item==cell&&hit.Pin==0);
    assert(tap.hold(w,g,hit,m,0)&&!tap.contact.Item);
    act(Operation::Switch,sw);
    for(int i=0;i<60;++i)w.Advance(g,1./60.);
    act(Operation::Crank);
    for(int i=0;i<960;++i)w.Advance(g,1./60.);
    assert(p.StoredJ>10&&tap.hold(w,g,aim(0),m,16)&&!tap.contact.Item);
    act(Operation::Switch,sw);
    for(int i=0;i<60;++i)w.Advance(g,1./60.);
    act(Operation::Crank);
    for(int i=0;i<120;++i)w.Advance(g,1./60.);
    auto before=p.StoredJ,heat=p.HeatJ;
    hit=aim(0);
    assert(tap.hold(w,g,aim(1),m,19)&&!tap.contact.Item);
    tap.hold(w,g,hit,m,20);assert(tap.contact.Item);
    tap.hold(w,{},hit,m,20.25);assert(!tap.contact.Item);
    // Reusing the exact active inventory row after a detach must fail.
    const Aether::Focus seenCard{true,true,true,m.bench.staff.Revision,m.stock.core.revision,m.stock.graph.Revision};
    assert(r.command("detach core",seenCard)&&!r.command("seat core",seenCard));
    assert(tap.hold(w,g,hit,m,20.5)&&!tap.contact.Item&&p.StoredJ==before);
    assert(r.command("seat core")&&!r.command("detach core",seenCard));
    Aether::RuleSet low;assert(low.choose("whispers"));
    assert(r.command(low.command())&&tap.hold(w,g,hit,m,20.75)&&!tap.contact.Item&&p.StoredJ==before);
    assert(r.command("awakening"));
    tap.hold(w,g,hit,m,21);tap.hold(w,g,hit,m,22);
    assert(p.StoredJ==before);
    for(int i=1;i<=4;++i)tap.hold(w,g,hit,m,22+i*.25);
    assert(p.StoredJ==before-10&&m.stock.core.joules==593&&p.HeatJ==heat+2);
    assert(p.ExportedJ==8&&std::abs(p.Balance(w.C.Network))<1.e-7);
    assert(tap.hold(w,g,hit,m,24)&&!tap.contact.Item);
    assert(tap.hold(w,g,aim(0),m,25)&&!tap.contact.Item&&p.StoredJ==before-10);
    std::cout<<"PASS installed battery "<<before<<" -> "<<p.StoredJ<<" J, residual "<<p.Balance(w.C.Network)<<" J\n";
    assert(MR::Capture(w,g,key,bytes)&&bytes.Data[4]==3);
    Aether::RigImage rig;
    rig.x=1234;rig.yaw=-3200;
    assert(rig.capture(w,g,key)&&!rig.capture(w,g,key));
    auto joined=rig.pair(r.bytes());
    assert(!joined.empty());
    auto broken=joined;broken[broken.find('\n')+24]^=1;
    Aether::RigImage invalid;
    assert(!invalid.split(broken,32,34)&&!invalid.pending());
    if(argc==3)std::ofstream(argv[2],std::ios::binary)<<joined;
}
