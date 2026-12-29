#include "Aether/Reach.h"
#include "Verdant/Arbor/StandingCut.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach field;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream input(argv[2],std::ios::binary);
        assert(input&&field.read({std::istreambuf_iterator<char>(input),{}},21,22,23,24));
        auto& m=field.model;
        assert(m.cut.Order.Member==9721&&m.cut.Order.Revision==2&&m.cut.DetachedId==103);
        assert(m.cut.StumpDry+m.cut.TrunkDry+m.cut.ChipsDry==755);
        assert(m.cut.StumpWater+m.cut.TrunkWater+m.cut.ChipsWater==22);
        assert(m.stock.complete(103)&&m.stock.sources[3].natural==9721);
        assert(field.command("disassemble"));
        auto card=m.cherryCard(true);
        assert(card.Rows.size()==2&&card.Rows[0].Member.Protected);
        assert(card.Rows[1].Tree==9721&&card.Rows[1].Facts.MoisturePpm==28571);
        assert(!field.command("choose 103 1103 4"));
        std::cout<<"PASS cold cut cherry, retained protection, provenance after removal\n";
        return 0;
    }
    assert(field.open(21,22,23,24,{{},{200,0,0},{200,80,0},{400,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","keep 101 1101 2"})assert(field.command(c));
    assert(!field.command("assemble")&&!field.command("gather 101"));
    auto& m=field.model;
    assert(m.cherryCard(false).Rows.empty()&&!field.command("release 101 1101 2"));
    CherryDelivery d;
    d.tree={22,9721,1,2,755,29139,2,{{{0,800},{1510,800}}},true};
    d.access={true,true,true,true,true,true};
    d.preview=Artisan::PreviewHarvest(d.tree,{22,9721,1,2,100,90,10},d.access);
    d.settled={103,2,true,true,false};
    d.stockRevision=m.stock.graph.Revision;
    d.cherry=d.reachable=true;
    assert(d.verifySettlement(22,d.stockRevision).DetachedId==103);
    // Every currently registered Wildwood form must fail. A boolean
    // from a delivery cannot turn a spruce, maple or birch into cherry.
    Verdant::Arbor::StandingCut owner{d.tree,23,77,0,{},true};
    const auto receipt=d.verifySettlement(22,d.stockRevision);
    auto refused=[&](){
        assert(!owner.admitsCherry(23,77,d.tree));
        assert(!owner.retire(23,77,d.tree,receipt,d.preview,d.settled,[](const auto&){assert(false);return true;}));
        assert(owner.survey==d.tree&&!owner.retired.DetachedId);
    };
    refused();
    for(const auto& form:Verdant::Arbor::Stand::Forms){owner.form=form.Code;refused();}
    std::cout<<"PASS Verdant refused unknown and all registered non-cherry forms\n";
    auto initial=field.bytes();
    int publications=0;
    auto sink=[&](const auto& receipt,const Session& next){
        assert(receipt.TrunkDry==700&&receipt.TrunkWater==20&&receipt.ChipsDry==5);
        assert(next.stock.parent(103)==9&&next.inventory(true).Total==3);
        ++publications;return true;
    };
    for(int i=0;i<7;++i){
        auto bad=d;
        if(i==0)bad.access.HabitatClear=false;
        if(i==1)bad.settled.HeldByQualifiedRig=true;
        if(i==2)bad.settled.SourceRevision=1;
        if(i==3)bad.preview.TrunkDry++;
        if(i==4)bad.stockRevision--;
        if(i==5)bad.cherry=false;
        if(i==6)bad.tree.World++;
        assert(!m.receive(bad,sink)&&!publications);
    }
    assert(!field.command("settled 9721 20"));
    assert(!m.receive(d,[](const auto&,const auto&){return false;})&&initial==field.bytes());
    auto publish=[&](const auto& receipt,const std::string& data){
        Reach restored;
        assert(restored.read(data,21,22,23,24)&&restored.model.cut==receipt);
        return sink(receipt,restored.model);
    };
    assert(!field.settleTree(22,d,publish)&&!publications);
    assert(!field.settleTree(23,d,[](const auto&,const auto&){return false;})&&field.bytes()==initial);
    assert(field.settleTree(23,d,publish)&&!field.settleTree(23,d,publish)&&publications==1);
    assert(field.bytes().find("cut1 9721 1 2")!=std::string::npos);
    assert(!field.command("choose 101 1101 4")&&field.command("choose 103 1103 4")&&field.command("assemble"));
    assert(m.stock.complete(103)&&!field.bytes().empty());
    if(argc==3){std::ofstream out(argv[2],std::ios::binary);out<<field.bytes();out.close();assert(out);}
    std::cout<<"PASS marked tree proposal, blocked habitat, publisher rollback and exact field choice\n";
}
