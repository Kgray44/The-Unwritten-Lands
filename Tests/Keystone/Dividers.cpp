#include "Keystone/Dividers.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <initializer_list>
using namespace Keystone;
using namespace Keystone::Dividers;
int main(){
    const Step p{7,4};auto metric=Lay(2770000,250,Unit::Millimetres,p),inch=Lay(2770000,250,Unit::Inches,p);
    assert(metric&&inch&&metric->Valid()&&inch->Valid());
    assert(metric->Direct==1583*32000&&metric->Walked==1584*32000);
    assert(metric->Offset(metric->Direct)==metric->Band()&&metric->Inside(metric->Direct)&&!metric->Inside(metric->Walked));
    assert(metric->Centre()==inch->Centre()&&!Describe(*inch).empty());
    assert(Describe(*metric).find("at edge")!=std::string::npos&&Describe(*metric).find("outside")!=std::string::npos);
    unsigned checks=0;
    for(int parts=2;parts<=8;++parts)for(int mark=1;mark<parts;++mark)
        for(Microns length=1;length<=1000000;length+=9973)
            for(auto unit:{Unit::Millimetres,Unit::Inches}){
                const auto strip=Lay(length,length/4,unit,{parts,mark});
                assert(strip&&strip->Valid());
                const auto&r=*strip;
                assert(r.Centre()==32*length*mark&&r.Walked==r.Pitch*mark);
                assert(std::abs(r.Offset(r.Direct))<=r.Tick*parts/2);
                assert(r.Inside(r.Direct)==(std::abs(r.Offset(r.Direct))<=r.Band()));
                assert(r.Crowded()==(32*length<parts*r.Tick));
                assert(!Describe(r).empty());
                ++checks;
            }
    auto max=Lay(MaxLength,MaxLength-1,Unit::Inches,{8,7});
    assert(max&&max->Valid()&&!Distance(*max,max->Band(),true).empty());
    assert(!Lay(0,0,Unit::Inches,p)&&!Lay(MaxLength+1,0,Unit::Inches,p)&&!Lay(10,10,Unit::Millimetres,p)&&!Lay(100,0,Unit::Metres,p));
    assert(!Lay(100,0,Unit::Inches,{9,1})&&!Lay(100,0,Unit::Inches,{2,2}));
    auto damaged=*metric;damaged.Tick=0;
    assert(!damaged.Valid()&&Describe(damaged).empty()&&TickLabel(damaged,0).empty()&&!damaged.Inside(0));
    damaged=*metric;++damaged.Walked;assert(!damaged.Valid()&&Distance(damaged,1).empty());
    assert(!metric->Inside(std::numeric_limits<Microns>::max()));
    assert(Distance(*metric,std::numeric_limits<Microns>::min()).empty());
    assert(TickLabel(*metric,-1).empty()&&TickLabel(*metric,1).empty());
    const auto crowded=Lay(10,0,Unit::Inches,{8,7});
    assert(crowded&&crowded->Crowded()&&Describe(*crowded).find("share a tick")!=std::string::npos);
    Step s;for(int i=2;i<=8;++i){s=s.Divide();assert(s.Parts==i&&s.Mark==1);}
    assert(s.Divide().Parts==2);
    for(int i=1;i<=7;++i){assert(s.Mark==i);s=s.Advance();}assert(s.Mark==1);
    std::cout<<"PASS "<<checks<<" exact rational metric/imperial strips; direct 1583mm in band, repeated 1584mm outside; malformed refusal\n";
}
