#include "Aether/Channel.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
using Mark=Afterrain::Mark;
static SurveyPoint floorAt(int x,int){return {true,false,x/10};}
static bool corridor(Mark,Mark){return true;}
static Reach ready(){
    Reach r;
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","fit wheel"})assert(r.command(c));
    assert(Turbine::run(r,{},[](auto take){return take(Confluence::Stroke{0,1,13501,321});},true).ok);
    for(auto c:{"advance 1","equip","pulse slow","advance 1","pulse even","advance 1","pulse quick","sketch even","advance 1"})
        assert(r.command(c));
    for(int x:{200,400,600}){
        assert(r.petal(9,r.model.log.size()+1,{},x,0,floorAt,corridor).ok);
        assert(r.command("advance 1"));
    }
    return r;
}
static void finish(Reach& r){
    auto& m=r.model;
    assert(m.arch.active&&r.millis==499&&m.arch.spent==5&&m.arch.trips==0);
    auto saved=r.bytes();
    assert(!saved.empty()&&r.tick(90000,false)&&r.bytes()==saved);
    auto stop=r;
    assert(stop.command("fold arch")&&!stop.command("fold arch")&&stop.model.stock.core.joules==580);
    assert(!r.command("natural")&&!r.command("erase path")&&!r.command("detach core")&&r.command("equip"));
    auto step=[&](Mark pos,bool accept,int body,Id serial,int& moves){
        return r.passage(9,serial,{},pos,body,"step through",floorAt,corridor,[&](Mark target){
            if(!accept)return false;
            assert(target==m.arch.to);++moves;return true;
        });
    };
    int moves=0;
    const auto start=m.arch.from;
    const auto far=m.arch.to;
    assert(r.tick(m.arch.wait*1000-500)&&m.arch.wait==1);
    assert(!step(start,true,80000,m.log.size()+1,moves).ok);
    assert(r.tick(1)&&!m.arch.wait);
    const auto id=m.log.size()+1;
    const auto image=m.save();
    assert(!step(start,false,80000,id,moves).ok&&!step(start,true,81000,id,moves).ok);
    assert(!step(far,true,80000,id,moves).ok&&moves==0&&m.save()==image);
    assert(step(start,true,80000,id,moves).ok&&step(start,true,80000,id,moves).ok&&moves==1);
    assert(m.arch.trips==1&&m.arch.work<0&&m.arch.reserved==m.arch.exit);
    assert(std::abs(m.arch.work+m.arch.heat-m.arch.spent)<1e-9);
    auto fold=r;
    assert(fold.command("fold arch")&&fold.model.stock.core.joules==585-m.arch.spent);
    assert(r.command("stow"));
    Reach back;
    assert(back.read(r.bytes(),31,32,33,34)&&back.model.arch.from==far&&moves==1);
    assert(back.command("equip")&&back.passage(9,back.model.log.size()+1,{},far,80000,"step through",
        floorAt,corridor,[&](Mark dest){++moves;return dest==start;}).ok);
    auto& b=back.model;
    assert(!b.arch.active&&!b.arch.reserved&&!b.arch.work&&b.arch.spent==b.arch.heat&&moves==2);
    assert(b.stock.core.joules+b.arch.spent==585&&!back.command("fold arch")&&back.command("natural"));
    std::cout<<"PASS Wayfold round trip "<<b.arch.grams<<" g, "<<b.arch.spent<<" J, 2 moves, no replay\n";
}
static void sweep(const Reach& armed){
    const auto& model=armed.model;
    auto stock=model.stock;
    assert(stock.move(55,Custody::Kit,Custody::Maker));
    assert(!model.arch.intact(stock));
    int cases=0;
    for(int body=30000;body<=200000;body+=1000)for(int peak:{3,7,15,60}){
        Wayfold up,down;
        assert(up.quote(model.path,stock,101,body,0,peak)&&down.quote(model.path,stock,101,body,1,peak));
        assert(up.grams==body+1760&&up.entry==down.exit&&up.exit==down.entry);
        const double ideal=(body+1760)*.001*9.81*.4;
        assert(up.entry==26+int(std::ceil(ideal/.8))&&up.exit==26);
        assert(up.reserved==down.reserved&&up.reserved<=up.wait*peak);
        ++cases;
    }
    for(int t=0;t<=33;++t){
        auto trial=armed;
        assert(trial.tick(t*1000+499)&&trial.command("stow"));
        Reach back;
        assert(back.read(trial.bytes(),31,32,33,34));
        auto split=back;
        assert(back.command("fold arch")&&back.model.stock.core.joules==585-t);
        assert(split.tick(1000000000)&&split.model.arch.spent==33&&split.model.arch.reserved==450);
        assert(split.command("fold arch")&&split.model.stock.core.joules==552);
    }
    std::cout<<"PASS Wayfold "<<cases<<" load and rate pairs, 34 cold charge cuts, exact recovery\n";
}
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="read"){
        Reach r;
        std::ifstream f(argv[2]);
        std::string data{std::istreambuf_iterator<char>(f),{}};
        assert(!r.read(data,31,32,33,35)&&!r.read(data.substr(0,data.size()-1),31,32,33,34));
        assert(r.read(data,31,32,33,34));finish(r);return 0;
    }
    auto r=ready();
    auto& m=r.model;
    const auto at=m.path.points[2];
    auto n=m.log.size()+1;
    const auto saved=m.save();
    auto noMove=[](Mark){assert(false);return false;};
    for(int i=0;i<10;++i){
        Focus f;
        if(i==0)f.allowed=false;
        if(i==1)f.expectedStock=m.stock.graph.Revision+1;
        auto result=r.passage(i==2?10:9,n,f,i==3?Mark{}:at,i==4?200000:80000,"weave arch",
            [i](int x,int y){auto q=floorAt(x,y);if(i==5)q.wet=true;if(i==6)q.valid=false;
                if(i==7&&x==400)q.height+=25;
                return q;},[i](Mark,Mark){return i!=8;},noMove);
        assert(result.ok==(i==9));
        if(i!=9)assert(m.save()==saved);
    }
    assert(m.arch.grams==81010&&m.arch.entry==26&&m.arch.exit==424&&m.arch.wait==33);
    assert(!r.command("step through")&&!r.command("arch1 step 80000 1"));
    sweep(r);
    assert(r.tick(5499)&&r.command("stow"));
    if(argc==3)std::ofstream(argv[2])<<r.bytes();
    finish(r);
}
