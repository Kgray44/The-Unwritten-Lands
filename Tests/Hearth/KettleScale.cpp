#include "Hearth/KettleScale.h"
#include <array>
#include <cassert>
#include <iostream>
#include <limits>
using namespace Hearth::Tea;
int main(){
    for (int n:{1,3,5})for(double x:{-5.,0.,5.})assert(Minute(x,Track(n*60),30.)==n);
    assert(!Minute(5.1,4.,30.)&&!Minute(0.,10.1,30.)&&!Minute(0.,1.,29.)&&!Minute(0.,0.,30.26));
    assert(!Minute(std::numeric_limits<double>::quiet_NaN(),1.,30.));
    assert(Left(10.,9.,60)==-1&&Left(-1.,0.,60)==-1&&Left(0.,1.,59)==-1);
    unsigned samples=0;
    for(int seconds:{60,180,300})for(bool still:{false,true}){
        int prior=seconds;
        for(int tick=0;tick<seconds*8+5;++tick){
            const auto remain=Left(9323.25,9323.25+tick/8.,seconds);
            assert(remain==std::max(0,seconds-tick/8));
            const auto display=Position(remain,still);
            assert(display>=0&&display<=prior&&(!still||display%60==0)&&Track(display)>=-7.&&Track(display)<=7.);
            prior=display;++samples;
        }
        assert(prior==0&&Left(44.,44.,seconds)==seconds&&Left(44.,9999.,seconds)==0);
    }
    assert(Position(std::numeric_limits<int>::max(),true)==300);
    assert(Position(std::numeric_limits<int>::min(),true)==0);
    assert(Track(std::numeric_limits<int>::max())==7.&&Track(std::numeric_limits<int>::min())==-7.);
    unsigned plate=0,hand=0,placements=0;
    auto validate=[](V a,V b,V c,double slide){
        for(auto p:{a,b,c})assert(std::isfinite(p.X+p.Y+p.Z)&&std::abs(p.X)<2.5&&std::abs(p.Y+slide)<9.&&p.Z>0.&&p.Z<1.);
        const V u{b.X-a.X,b.Y-a.Y,b.Z-a.Z},v{c.X-a.X,c.Y-a.Y,c.Z-a.Z};
        const V cross{u.Y*v.Z-u.Z*v.Y,u.Z*v.X-u.X*v.Z,u.X*v.Y-u.Y*v.X};
        assert(cross.X*cross.X+cross.Y*cross.Y+cross.Z*cross.Z>1.e-14);
    };
    std::array<unsigned,4> tones{};
    Dial(false,[&](Tone t,V a,V b,V c){validate(a,b,c,0.);++plate;++tones[static_cast<unsigned>(t)];});
    assert(plate==138);for(auto n:tones)assert(n>0);
    tones={};
    Dial(true,[&](Tone t,V a,V b,V c){
        ++hand;++tones[static_cast<unsigned>(t)];
        for(int i=0;i<=300;++i){validate(a,b,c,Track(i));++placements;}
    });
    assert(hand==14&&placements==4214);for(auto n:tones)assert(n>0);
    std::cout<<"PASS "<<samples<<" game-clock displays, "<<plate<<" dial and "<<hand<<" slider triangles, "<<placements<<" bounded slider seats, reduced motion and malformed refusal\n";
}
