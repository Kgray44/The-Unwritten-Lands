#include "../../Source/UnwrittenLands/Radiance/TracingPolicy.h"
#include <cassert>
#include <cstdio>
using namespace Radiance::Tracing;
int main()
{
    unsigned Paths=0,MasterCases=0;
    for(int M=0;M<=1;++M)for(int L=-1;L<=1;++L)for(int Q=-1;Q<=4;++Q)
    for(int Method=-1;Method<=2;++Method)for(int Allow=-1;Allow<=1;++Allow)
    {assert(EffectiveLumen(M!=0,L,Q,Method,Allow)==(M==1&&L==1&&Q>=2&&Method==1&&Allow==1));++Paths;}
    assert(Paths==432);
    for(int Capable=0;Capable<=1;++Capable)for(int Saved=0;Saved<=1;++Saved)
    for(int Active=0;Active<=1;++Active)for(int Blocked=0;Blocked<=1;++Blocked)
    for(int GI=0;GI<=1;++GI)for(int Ref=0;Ref<=1;++Ref)
    {
        const auto Mode=Coverage(GI!=0,Ref!=0);
        assert(Mode==(GI?(Ref?ECoverage::Both:ECoverage::GIOnly):(Ref?ECoverage::ReflectionsOnly:ECoverage::None)));
        assert(AnyLumen(GI!=0,Ref!=0)==(GI||Ref));
        assert(MasterRestartPending(Capable!=0,Saved!=0,Active!=0,Blocked!=0)==(Capable&&Saved!=Active&&!Blocked));
        ++MasterCases;
    }
    assert(MasterCases==64);
    // Saved master OFF, actual master held ON: never hide either active path.
    for(int GI=0;GI<=1;++GI)for(int Ref=0;Ref<=1;++Ref)
    {
        assert(Status(true,false,true,true,GI!=0,Ref!=0)==EStatus::PendingOff);
        assert(MasterRestartPending(true,false,true));
        assert(!MasterRestartPending(true,false,true,true)); // external control prevents a promise
        assert(AnyLumen(GI!=0,Ref!=0)==(GI||Ref));
    }
    assert(Status(true,true,true,true,true,false)==EStatus::GIOnly);
    assert(Status(true,true,true,true,false,true)==EStatus::ReflectionsOnly);
    assert(Status(true,true,true,true,true,true)==EStatus::Both);
    assert(Status(true,true,true,true,false,false)==EStatus::LumenInactive);
    assert(Status(true,true,true,false,false,false)==EStatus::MasterOnly);
    assert(Status(true,true,false,true,false,false)==EStatus::PendingOn);
    assert(Status(false,true,false,true,false,false)==EStatus::Unavailable);
    assert(!MasterRestartPending(true,true,true)); // quality/method path disabled, not a master transition
    assert(!MasterRestartPending(false,true,false)); // unsupported
    // Existing legacy admission: request combined coverage at High or better.
    for(int GI=-1;GI<=4;++GI)for(int Ref=-1;Ref<=4;++Ref)
    {assert(CompanionGI(true,GI,Ref)==(GI>=2&&Ref>=2));assert(!CompanionGI(false,GI,Ref));}
    std::printf("Tracing coverage PASS (%u renderer paths, %u independent master/coverage permutations)\n",Paths,MasterCases);
}
