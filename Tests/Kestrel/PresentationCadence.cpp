#include "../../Source/UnwrittenLands/Kestrel/PresentationCadence.h"
#include <cassert>
using Kestrel::Mechanical::PresentationCadence;
int main(){
    for(int fps:{30,60,120,165,240}){
        PresentationCadence c;int count=0;int longest=0,age=0;
        for(int i=0;i<fps*3;++i){++age;if(c.Due(1./fps,60.,true)){++count;longest=std::max(longest,age);age=0;}}
        assert(count>=3*std::min(60,fps)-1&&count<=3*std::min(60,fps));
        assert(longest<=int(std::ceil(double(fps)/60.))+1);
    }
    PresentationCadence c;
    assert(c.Due(0.,60.,false,true));
    for(int i=0;i<100;++i)assert(!c.Due(1./60.,60.,false));
    assert(c.Due(.5,60.,true)); // one update, never a burst
    assert(!c.Due(0.,60.,true));
    assert(c.Due(0.,60.,false,true)); // final fully folded pose is immediate
    assert(!c.Due(0.,60.,false));
    int count=0;for(int i=0;i<165;++i)if(c.Due(1./165.,30.,true))++count;
    assert(count>=29&&count<=30);
}
