#include "../../../Source/UnwrittenLands/Verdant/Zephyr/FernWitnessGeometry.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace Verdant::Zephyr::FernWitness;
int main()
{
    const Triangle sloped{{{0,0,0},{10,0,2},{0,10,2}}};
    const auto basal=Basal(sloped,0,20);
    assert(basal.size()>4);
    for(auto p:basal){
        assert(p.X>=0&&p.Y>=0&&p.X+p.Y<=10.);
        assert(p.Z>=0&&p.Z<=.8+1.e-7);
        assert(std::abs(p.Z-.2*(p.X+p.Y))<1.e-8);
    }
    const Triangle raised{{{0,0,5},{1,0,5},{0,1,5}}};
    assert(Basal(raised,0,20).empty());
    const Triangle lateral{{{5,0,4},{10,0,4},{5,5,4}}};
    const auto fronds=Frond(lateral,{0,0,0},20,0,30);
    assert(fronds.size()==4);
    for(auto p:fronds)assert(p.Z==4.&&p.X>=5.&&p.Y>=0.&&p.X+p.Y<=10.);
    const Triangle central{{{0,0,4},{.1,0,4},{0,.1,4}}};
    assert(Frond(central,{0,0,0},20,0,30).empty());
    const Triangle invalid{{{0,0,0},{0,1,1},{std::numeric_limits<double>::quiet_NaN(),0,0}}};
    assert(Basal(invalid,0,20).empty());
    assert(Frond(invalid,{0,0,0},20,0,30).empty());
    std::cout<<"PASS actual source triangle clipping, basal 4 percent, lateral interior sampling, finite geometry\n";
}
