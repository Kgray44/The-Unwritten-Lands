#include "../../Source/UnwrittenLands/Radiance/TracingPolicy.h"
#include <cassert>
#include <cstdio>
using namespace Radiance::Tracing;
int main()
{
    for (int gi=-1;gi<=4;++gi)
        for (int ref=-1;ref<=4;++ref)
        {
            assert(CompanionGI(true,gi,ref)==(gi>=2 && ref>=2));
            assert(!CompanionGI(false,gi,ref));
        }
    int checks=0;
    for(int master=0;master<=1;++master)
        for(int lumen=-1;lumen<=1;++lumen)
            for(int quality=-1;quality<=4;++quality)
                for(int method=-1;method<=2;++method)
                    for(int allow=-1;allow<=1;++allow)
                    {
                        assert(EffectiveLumen(master!=0,lumen,quality,method,allow)==
                               (master==1 && lumen==1 && quality>=2 && method==1 && allow==1));
                        ++checks;
                    }
    assert(Status(false,true,false,true,false,false)==EStatus::Unavailable);
    assert(Status(true,true,false,true,false,false)==EStatus::PendingOn);
    assert(Status(true,false,true,true,true,true)==EStatus::PendingOff);
    assert(Status(true,false,false,false,false,false)==EStatus::Off);
    assert(Status(true,true,true,true,true,true)==EStatus::Both);
    assert(Status(true,true,true,true,true,false)==EStatus::GIOnly);
    assert(Status(true,true,true,true,false,true)==EStatus::ReflectionsOnly);
    assert(Status(true,true,true,true,false,false)==EStatus::LumenInactive);
    assert(Status(true,true,true,false,false,false)==EStatus::MasterOnly);
    std::printf("Radiance tracing policy PASS (%d renderer control permutations, 72 companion choices, 9 status cases)\n",checks);
}
