#include "Aether/Channel.h"
#include "Course.h"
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
    Course course;
    const auto& q=course.q;
    assert(q.End>1 && q.Spring>0. && q.Rate>q.Spring);
    Confluence::RunOfRiver book(q);
    assert(book.base()>0);
    assert(!Confluence::RunOfRiver{}.propose(0,1,1).valid());
    assert(!book.propose(0,1,NAN).valid()&&!book.propose(0,q.End,1).valid());
    auto s=course.first(book);
    auto excess=s;++excess.millilitres;
    assert(!excess.valid());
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
