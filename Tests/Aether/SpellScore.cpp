#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>

using namespace Aether;

static Reach start(){
    Reach r;
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","inscribe Wick 1 1",
                "equip","light","aim","cast","steer","bind","score Lanternfall","cue 0 lamp 5 4",
                "cue 0 ring 12 4 1","cue 4 still 3","cue 7 lamp 3 5","seal score"})assert(r.command(c));
    return r;
}
static void finish(Reach& r){
    auto& s=r.model;
    assert(s.score.age==2&&r.millis==499&&s.score.live().remaining(2)==75&&s.lamp==10);
    auto cancel=r;
    assert(!cancel.command("end score",{false})&&cancel.command("end score")&&!cancel.command("end score"));
    assert(cancel.model.stock.core.joules==569&&!cancel.model.lamp&&!cancel.model.air.left);
    assert(cancel.command("unbind")&&cancel.model.stock.core.joules==569);
    auto longFrame=r;
    assert(longFrame.tick(1000000)&&!longFrame.model.score.running());
    assert(r.tick(1500)&&s.lamp==5&&s.air.left==1);
    assert(r.tick(1)&&s.air.kind=="still"&&!s.lamp&&s.score.age==4);
    assert(r.tick(3000)&&!s.air.left&&s.lamp==15&&s.lampW==3);
    assert(r.tick(4999)&&s.lamp==3&&r.tick(1)&&!s.lamp&&!s.score.running()&&s.lampW==1);
    assert(longFrame.model.stock.core.joules==s.stock.core.joules&&s.stock.core.joules==494);
    assert(s.binding==longFrame.model.binding&&!r.command("end score"));
    assert(r.command("equip")&&r.command("perform")&&s.stock.core.joules==389);
    assert(r.command("end score")&&s.stock.core.joules==494);
    std::cout<<"PASS Lanternfall 105 J, 30 J spent + 75 J recovered or 105 J delivered, original binding restored\n";
}
// Independently integrate accepted watts at every second and reopen
// one millisecond before the next boundary, including silent gaps.
static void sweep(){
    Reach open;
    assert(open.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto cmd:{"inspect","sketch","recover","gather 101","assemble","inscribe Wick 1 1","equip","light","aim","cast","steer","bind","advance 1"})
        assert(open.command(cmd));
    int cases=0;
    for(int delay=0;delay<=3;++delay)for(int w=1;w<=6;++w)for(int duration=1;duration<=6;++duration){
        auto r=open;
        assert(r.command("score Sweep"));
        assert(r.command("cue "+std::to_string(delay)+" lamp "+std::to_string(w)+" "+std::to_string(duration)));
        assert(r.command("cue "+std::to_string(delay)+" ring 10 "+std::to_string(duration)+" -1"));
        auto tail=delay+duration+2;
        assert(r.command("cue "+std::to_string(tail)+" whisper 3")&&r.command("seal score"));
        if(w==6){assert(!r.command("perform")&&r.model.stock.core.joules==599);continue;}
        assert(r.command("perform")&&r.command("stow"));
        for(int t=0;t<=tail+3;++t){
            auto cut=r;
            assert(cut.tick(t*1000+999));
            const auto bytes=cut.bytes();
            Reach cold;
            assert(cold.read(bytes,31,32,33,34));
            const int work=(10+w)*std::clamp(t-delay,0,duration)+std::clamp(t-tail,0,3);
            assert(cold.command("end score")==bool(t<tail+3));
            assert(cold.model.stock.core.joules==599-work&&!cold.model.air.left&&!cold.model.lamp);
            ++cases;
        }
    }
    std::cout<<"PASS "<<cases<<" cold interruptions, delayed and dark cues, 24 combined peak refusals, exact J balance\n";
}
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream f(argv[2]);
        std::string data{std::istreambuf_iterator<char>(f),{}};
        Reach r;
        assert(!r.read(data,31,32,33,35)&&!r.read(data.substr(0,data.size()-2),31,32,33,34));
        assert(r.read(data,31,32,33,34));finish(r);return 0;
    }
    if(argc==1)sweep();
    auto r=start();
    auto& s=r.model;
    assert(!r.command("perform")&&r.command("advance 1"));
    const auto copy=s.score.live().code();
    assert(copy=="score1 Lanternfall 0 lamp 5 4 0 ring 12 4 1 4 still 3 7 lamp 3 5");
    auto replace=r;
    assert(replace.command("revise score 1"));
    assert(!replace.command("replace cue 2 0 ring 12 5 -1")&&replace.model.score.draft.code()==copy);
    assert(replace.command("replace cue 2 0 ring 12 4 -1")&&replace.command("seal score"));
    const auto before=replace.model.save();
    assert(replace.model.score.rehearse("rehearse 2",replace.model).find("2.96667 0.966667")!=std::string::npos);
    assert(replace.model.save()==before&&replace.model.score.live().cost==105);
    auto edit=r;
    assert(edit.command("revise score 1")&&!edit.command("cue 8 lamp 3 1"));
    for(int i=0;i<3;++i)assert(edit.command("undo cue"));
    assert(edit.command("cue 0 ring 12 4 -1")&&edit.command("seal score")&&edit.command("perform"));
    assert(edit.model.air.pulse.spin==-1&&s.score.live().code()==copy);
    auto rec=r;
    assert(rec.command("arrange Moon")&&rec.command("seal score")&&rec.model.score.live().cost==41);
    assert(rec.command("select score 1")&&rec.model.score.live().code()==copy);
    const auto base=s.save();
    for(auto c:{"learn score1 X 0 loop 1","learn score1 X 0 lamp 0 1","learn score1 X 1 lamp -1 3",
                "learn score1 X 0 ring 24 12 1","learn score1 X 0 ring 1 1 0","learn score1 X 0 ring 1 3 1 2 still 2",
                "learn score1 X 0 lamp 1 5 0 lamp 1 3","learn score1 X 0 lamp 30 10 10 lamp 30 10 20 still 1",
                "learn score1 X 999999999999999999999999 lamp 1 5","learn score1 X 0 lamp 1 4;perform",
                "cue 0 still 1","select score 0","end score"})assert(!r.command(c)&&s.save()==base);
    for(auto code:{"score1 Hot 0 lamp 6 4 0 ring 12 4 1","score1 Wide 0 ring 24 5 1"}){
        auto limited=r;
        assert(limited.command(std::string("learn ")+code)&&limited.model.score.selected==1);
        assert(limited.command("select score 2")&&!limited.command("perform")&&limited.model.stock.core.joules==599);
    }
    auto empty=r;
    empty.model.stock.core.joules=104;
    assert(!empty.command("perform")&&empty.model.stock.core.joules==104);
    Focus stale;
    stale.expectedPattern=2;
    const auto id=s.log.size()+1;
    assert(!r.command("perform",stale)&&!r.command("perform",{false})&&!s.submit(id,"perform",{},10).ok);
    assert(s.submit(id,"perform").ok&&s.submit(id,"perform").ok&&!s.submit(id,"end score").ok);
    assert(!r.command("unbind")&&!r.command("natural")&&!r.command("detach core")&&!r.command("perform"));
    assert(!r.bearing(s.host,s.binding,9,1,0,true)&&s.stock.core.joules==494);
    assert(r.command("stow")&&r.tick(10000,false)&&!s.score.age&&r.tick(2000));
    auto wind=r.wind({6,0,0},{2,0,0},1,0,20);
    auto sheltered=r.wind({6,0,0},{2,0,0},0,0,20);
    assert(wind&&wind->y<-.99&&sheltered&&!sheltered->y&&s.air.pulse.front(2)==6);
    assert(r.tick(499));
    if(argc==3)std::ofstream(argv[2])<<r.bytes();
    finish(r);
}
