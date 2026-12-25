// Standalone portable actual field test. Native/portable compiler not run yet.
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRockShelfRelief.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){
    using WildwoodStudio::StudioRockShelfRelief;
    assert(StudioRockShelfRelief(0.2,9,40,1,1,1)==0);
    assert(StudioRockShelfRelief(1.2,9,40,1,1,1)==0);
    assert(StudioRockShelfRelief(.6,2,40,1,1,1)==0);
    assert(StudioRockShelfRelief(.6,9,8,1,1,1)==0);
    assert(std::abs(StudioRockShelfRelief(.6,9,40,1,1,1)-.24)<1.e-12);
    for(int g=0;g<150;++g)for(int w=0;w<16;++w)for(int d=0;d<40;++d){
        double q=StudioRockShelfRelief(g*.01,w*.5,d,1,1,1);
        assert(std::isfinite(q)&&q>=0&&q<=.24);
    }
    std::cout<<"bounded physical dry shelf helper pass; whole domain still required\n";
}
