#include "Tailor/SewnOutline.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <initializer_list>
using namespace Tailor::Sewing;
// Minimal paper-hoop adapter matching the actual 7x9 owner contract.
// No cloth identity, inventory, garment or issuance in this fixture.
struct Patch {
    static constexpr int Columns=7,Rows=9;
    int Count=0,Grade=1;
    std::array<int,40> Path{};
    std::array<bool,40> Braid{};
    bool Valid() const {
        if(Grade<0||Grade>2||Count<0||Count>40)return false;
        for(int i=0;i<Count;++i)if(Path[i]<0||Path[i]>=63||(i&&Path[i-1]==Path[i]))return false;
        return true;
    }
    bool Stitch(int pin,bool accent=false){
        if(!Valid()||pin<0||pin>=63||Count==40||(Count&&Path[Count-1]==pin))return false;
        Braid[Count]=Count>0&&accent;Path[Count++]=pin;return true;
    }
    int Width()const{return 72+24*Grade;} int Height()const{return 108+36*Grade;}
    struct Hole{double X,Y;};
    Hole At(int pin)const{return {12.+(Width()-24.)*(pin%7)/6.,12.+(Height()-24.)*(pin/7)/8.};}
};
Patch make(std::initializer_list<Knot> knots,int grade=1){
    Patch p;p.Grade=grade;for(auto k:knots)assert(p.Stitch(k.X+7*k.Y));return p;
}
int main(){
    unsigned rectangles=0,areas=0;
    for(int x=0;x<6;++x)for(int y=0;y<8;++y)for(int X=x+1;X<=6;++X)for(int Y=y+1;Y<=8;++Y){
        auto p=make({{x,y},{X,y},{X,Y},{x,Y},{x,y}});
        auto r=Outline::Inspect(p);assert(r.Simple()&&r.TwiceArea==2*(X-x)*(Y-y));++rectangles;
        for(int g=0;g<3;++g){p.Grade=g;assert(r.AreaMm2(p)==(X-x)*(Y-y)*(p.Width()-24)*(p.Height()-24)/48);++areas;}
    }
    auto p=make({{0,0},{6,0},{6,8},{0,8},{0,0}});
    auto r=Outline::Inspect(p);
    assert(r.Simple()&&r.AreaMm2(p)==8640&&r.Inside({3,4})&&!r.Inside({0,4}));
    unsigned fills=0;
    for(bool along:{false,true}){
        const auto filled=Lace(p,along,true);assert(filled&&filled->Valid()&&filled->Count>p.Count);
        for(int i=0;i<p.Count;++i)assert(filled->Path[i]==p.Path[i]);
        Knot last=r.Points[0];
        for(int i=p.Count;i<filled->Count;++i){Knot next{filled->Path[i]%7,filled->Path[i]/7};assert(r.Clear(last,next)&&filled->Braid[i]);last=next;}
        ++fills;
    }
    const auto open=make({{0,0},{6,0},{6,8},{0,8}});
    assert(Outline::Inspect(open).CanClose()&&!Lace(open,false,false));
    const auto cross=make({{0,0},{6,8},{0,8},{6,0},{0,0}});
    assert(!Outline::Inspect(cross).Simple()&&!Lace(cross,false,false));
    const auto back=make({{0,0},{3,0},{1,0},{6,8},{0,0}});
    assert(Outline::Inspect(back).Error==Outline::Issue::Backtrack);
    const auto notch=make({{0,0},{6,0},{6,8},{4,8},{4,3},{2,3},{2,8},{0,8},{0,0}});
    const auto n=Outline::Inspect(notch);assert(n.Simple()&&n.Inside({1,6})&&n.Inside({5,6})&&!n.Clear({1,6},{5,6}));
    assert(r.AreaMm2(notch)==0);
    auto damaged=r;damaged.Count=100;assert(!damaged.Simple()&&!damaged.Inside({3,4}));
    assert(!r.Inside({std::numeric_limits<int>::max(),0}));
    auto invalid=p;invalid.Count=41;assert(!Outline::Inspect(invalid).Simple());
    std::cout<<"PASS "<<rectangles<<" rectangular outlines, "<<areas<<" exact areas, "<<fills<<" continuous fill directions, crossing/backtrack/concave/stale refusal\n";
}
