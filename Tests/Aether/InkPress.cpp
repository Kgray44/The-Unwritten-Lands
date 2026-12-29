#include "Aether/FirstLight.h"
#include "Aether/Leaves.h"
#include "Aether/Reach.h"
#include "Artisan/WorkshopRecord.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
static bool act(Session& s,std::string c){
    return s.submit(s.log.size()+1,c).ok;
}
int main(int argc,char** argv){
    using namespace Quartermaster;
    Session s;
    auto& p=s.site.press;
    auto& pack=s.stock;
    auto& g=pack.graph;
    auto& core=pack.core.joules;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2]);std::string data((std::istreambuf_iterator<char>(in)),{});
        assert(s.restore(data)&&s.save()==data&&p.job.ProgressJ==8&&p.job.LastSequence==1);
        assert(core==590&&pack.parent(422)==413&&!act(s,"release ink")&&!act(s,"guide ink"));
        assert(act(s,"advance 1")&&act(s,"guide ink")&&p.job.Done==1&&core==580);
        std::cout<<"PASS cold Artisan job, retained lock, 8 J remaining and one completion\n";return 0;
    }
    assert(!act(s,"reserve ink"));
    assert(std::any_of(std::begin(leaves),std::end(leaves),[](const Leaf& l){return l.actions.data()==inkSteps;}));
    for(auto cmd:inkSteps)assert(std::string_view(cmd)=="equip"||InkPress::action(cmd));
    for(auto c:{"awakening","bank","inspect","sketch","recover","gather 101","assemble","equip"})assert(act(s,c));
    Reach shore;
    assert(shore.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    auto& m=shore.model;
    assert(!InkPress::admitted(pack,m.host,g.World,420)&&!InkPress::admitted(pack,0,g.World+1,420));
    assert(!m.stock.parent(422)&&!shore.command("reserve ink"));
    assert(!InkPress::admitted(m.stock,0,m.stock.graph.World,420));
    for(int fault=0;fault<6;++fault){
        Session b=s;
        auto& graph=b.stock.graph;
        if(fault==0)graph.Nodes[FindPack(graph,413)].Limits.MassGrams=12;
        if(fault==1)graph.Nodes[FindPack(graph,421)].Pinned=true;
        if(fault==2)graph.Nodes[FindPack(graph,412)].Sealed=true;
        if(fault==3)graph.Nodes[FindPack(graph,420)].Shell.MassGrams=9;
        if(fault==4)graph.Nodes[FindPack(graph,411)].Limits.MassGrams=0;
        if(fault==5)b.alteration=false;
        auto before=graph;
        assert(!act(b,"reserve ink")&&before==graph&&!b.site.press.active()&&b.stock.core.joules==600);
    }
    Focus stale;stale.expectedStock=g.Revision;
    assert(!s.submit(s.log.size()+1,"reserve ink",{},10).ok&&!s.submit(s.log.size()+1,"reserve ink",{false}).ok);
    assert(act(s,"reserve ink")&&act(s,"release ink")&&pack.parent(422)==30&&pack.parent(423)==30);
    assert(!s.submit(s.log.size()+1,"reserve ink",stale).ok&&act(s,"reserve ink")&&!act(s,"mix"));
    auto slow=s;
    slow.peak=5;
    assert(!act(slow,"grind fast"));
    for(int i=0;i<4;++i)assert(act(slow,"grind slow")&&act(slow,"advance 1"));
    assert(slow.site.press.job.Done==1&&slow.stock.core.joules==580);
    auto n=s.log.size()+1;
    assert(act(s,"grind fast")&&s.submit(n,"grind fast").ok&&!s.submit(n,"grind slow").ok);
    assert(!act(s,"grind fast")&&core==590&&p.job.ProgressJ==8&&pack.parent(426)==30);
    auto image=Artisan::EncodeWorkshop(p.job);
    Artisan::BatchJob restored;
    assert(Artisan::DecodeWorkshop(image,g.World,restored));
    assert(Artisan::AdvanceBatch(restored,restored.Last,{true,true,true,true,true,true}).Status==Artisan::JobStatus::Replay);
    if(argc==3){std::ofstream(argv[2])<<s.save();return 0;}
    auto jam=s;
    assert(act(jam,"advance 1"));
    jam.stock.graph.Nodes[FindPack(jam.stock.graph,412)].Sealed=true;
    assert(!act(jam,"guide ink")&&jam.stock.core.joules==590&&jam.site.press.job.ProgressJ==8);
    for(auto c:{"advance 1","grind fast","advance 1","blend ink"})assert(act(s,c));
    assert(!act(s,"mix")&&!act(s,"write")&&!act(s,"expose"));
    assert(s.site.inkG==13&&LoadOf(g,413).Contents.MassGrams==13&&pack.parent(423)==411);
    assert(act(s,"charge ink")&&!act(s,"charge ink")&&act(s,"advance 1")&&act(s,"print ink"));
    assert(!act(s,"print ink")&&s.site.inkJ==0&&p.leaves[0].left==8);
    assert(act(s,"ink1 long"));
    for(auto c:{"guide ink","guide ink","advance 1","guide ink","advance 1","guide ink",
               "guide ink","advance 1","guide ink","advance 1","guide ink"})assert(act(s,c));
    assert(core==530&&s.site.heatJ==46&&p.driveLoss==8&&p.turnJ==32&&p.pulses==3);
    assert(LoadOf(g,412).Contents.MassGrams==26&&LoadOf(g,411).Contents.MassGrams==2);
    assert(!act(s,"mix")&&!act(s,"reserve ink")&&act(s,"open folio")&&act(s,"advance 8"));
    assert(!p.leaves[0].left&&p.leaves[1].left==8&&p.emitted==16);
    assert(act(s,"close folio")&&act(s,"advance 9999")&&p.leaves[1].left==8);
    assert(act(s,"open folio")&&act(s,"advance 9999")&&p.emitted==24&&p.emitted+s.site.heatJ+core==600);
    std::cout<<"PASS two bound lots, actual transmission and batch, 28 g accounted, 70 J = 46 J heat + 24 J light\n";
}
