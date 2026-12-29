#include "Aether/Channel.h"
#include "Hydrology/Section.h"
#include <cassert>
#include <iostream>
#include <fstream>

int main(int argc,char** argv){
    using namespace Aether;
    Reach r;
    auto& m=r.model;
    auto& cell=m.site.dc.cell;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2],std::ios::binary);
        assert(in&&r.read({std::istreambuf_iterator<char>(in),{}},31,32,33,34));
        assert(m.works.cycles==1&&m.works.jam&&m.site.vibrationJ==7&&std::abs(cell.StoredJ-9.6)<1.e-7);
        assert(r.tick(7000)&&m.site.vibrationJ==0&&!r.command("relay trip"));
        std::cout<<"PASS cold brake and remaining 7 J bell\n";return 0;
    }
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel","equip",
                  "feed","advance 14","bank soil","pump","stow"})assert(r.command(cmd));
    int claims=0;
    auto take=[&](double work){assert(work==34.);return ++claims==2;};
    auto before=r.bytes();
    assert(!openRace(r,{false},take).ok&&!claims);
    assert(!openRace(r,{},take).ok&&r.bytes()==before&&claims==1);
    assert(openRace(r,{},take).ok&&claims==2&&!openRace(r,{},take).ok&&claims==2);
    assert(std::abs(cell.StoredJ-21.6)<1.e-7&&m.site.pondG==5000);
    // Measured section fixture through Confluence's production projection.
    struct P{double X,Y;};
    P course[]={{0,0},{100,0},{200,0}};
    double rates[]={.4,.6};
    auto fit=Confluence::ProjectSection<P>(course,rates,1,50,1,1.);
    assert(fit.Segment==0&&std::abs(fit.RateM3s-.675)<1.e-9);
    Channel q{32,33,34,fit.Segment,fit.RateM3s,1.49,.49,true};
    before=r.bytes();
    for(int i=0;i<7;++i){
        auto bad=q;
        if(i==0)bad.current=false;
        if(i==1)bad.world++;
        if(i==2)bad.socket++;
        if(i==3)bad.terrain++;
        if(i==4)bad.along=NAN;
        if(i==5)bad.segment=-1;
        if(i==6)bad.depth=0;
        assert(!bad.test(r,{}).ok&&r.bytes()==before);
    }
    assert(!q.test(r,{false}).ok&&r.bytes()==before);
    assert(r.command("disconnect probe")&&!q.test(r,{}).ok&&r.command("attach probe"));
    assert(q.test(r,{}).ok&&!m.works.jam&&!m.site.vibrationJ);
    q.depth=.5;
    assert(q.test(r,{}).ok&&m.works.jam&&m.site.vibrationJ==10&&!q.test(r,{}).ok);
    assert(r.tick(3000)&&std::abs(cell.StoredJ-9.6)<1.e-7&&m.site.pondG==5000);
    if(argc==3)std::ofstream(argv[2],std::ios::binary)<<r.bytes();
    std::cout<<"PASS 34 J shaft allocation, 0.675 m3/s read only, float 2 J + 10 J alarm\n";
}
