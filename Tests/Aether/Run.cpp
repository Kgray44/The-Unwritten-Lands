#include "Aether/Channel.h"
#include "CoastDischarge.h"
#include <cassert>
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    using namespace Coast;
    using namespace Aether;
    Reach shore;
    auto& m=shore.model;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2],std::ios::binary);
        assert(shore.read({std::istreambuf_iterator<char>(in),{}},1166,32,33,34));
        assert(m.lastRun.valid()&&m.routedMl==Id(m.lastRun.millilitres)&&m.site.pondG==5000);
        assert(std::abs(m.site.dc.cell.StoredJ-21.6)<1.e-7&&shore.command("lay pair")&&shore.tick(3000));
        assert(m.site.dc.light>20.9&&!m.site.dc.cell.StoredJ);
        std::cout<<"PASS cold generated allocation, lamp "<<m.site.dc.light<<" J\n";return 0;
    }
    // Same v7 generation path as Tests/Confluence/ReachFields.
    const Field f{1166,512.,84.};
    std::vector<double> h(257*257);
    for (int k=0;k<257*257;k++) h[k]=100.*TerrainHeight(f,7,4.*(k%257-128),4.*(k/257-128));
    auto height=[&](int k){return h.at(k);};
    auto land=[&](double x,double y) {
        const auto q=RillFace(x*.25,y*.25);
        const int k=(q.Y+128)*257+q.X+128;
        return q.At(h.at(k),h.at(k+q.Step),h.at(k+257*q.Step))*.01;
    };
    const auto route=TraceCreek(f,7,true,height);
    Catchment basin;
    basin.Gather(route,height);
    Rill r;
    r.Build(f,route,height,true,true,true);
    r.FocusRapids();
    Discharge q;
    q.Build(f,r,land,true,&route,&basin);
    assert(q.End>1 && q.Spring>0. && q.Rate>q.Spring);
    Confluence::RunOfRiver book(q);
    assert(book.base()>0);
    assert(!Confluence::RunOfRiver{}.propose(0,1,1).valid());
    assert(!book.propose(0,1,NAN).valid()&&!book.propose(0,q.End,1).valid());
    Confluence::Stroke s;
    for(int i=0;i<q.End&&!s.valid();++i)
        for(int j=i+1;j<q.End&&r.Path[j].Along-r.Path[i].Along<=12.;++j){
            s=book.propose(i,j,r.Path[i].Z-r.Path[j].Z);
            if(s.valid())break;
        }
    assert(s.valid()&&s.millilitres<=book.base()/10);
    assert(shore.open(1166,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel","brake"})assert(shore.command(cmd));
    auto run=[&](Id ms,Focus focus={}){
        return Turbine::run(shore,focus,[&](auto take){return book.turn(ms,s,take);}).ok;
    };
    assert(!run(1000)&&!book.takenMl()&&shore.command("release brake"));
    auto before=shore.bytes();
    assert(!run(999)&&!run(1000,{false})&&before==shore.bytes());
    assert(!shore.command("runner1 0 1 5000 1000")&&run(1000));
    assert(m.site.pondG==5000&&!m.works.upperG&&m.site.dc.input==34);
    assert(std::abs(m.works.wasteJ+m.site.dc.heat+m.site.dc.cell.StoredJ-s.grossJ())<1.e-7);
    assert(shore.tick(1000)&&!run(1000)&&!run(1999)&&!run(1));
    assert(book.takenMl()==Id(s.millilitres)&&book.tailMl()==book.takenMl());
    if(argc==3)std::ofstream(argv[2],std::ios::binary)<<shore.bytes();
    std::cout<<"PASS Coast seed 1166 area "<<q.AreaM2<<" m2, spring "<<book.base()<<" mL/s, spans "
        <<s.inlet<<" to "<<s.tail<<", "<<s.dropMm<<" mm, returned "<<m.routedMl<<" mL, gross "<<s.grossJ()<<" J\n";
    assert(run(2000)&&book.takenMl()==2*Id(s.millilitres));
}
