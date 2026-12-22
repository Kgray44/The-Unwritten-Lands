#include "../../Source/UnwrittenLands/Kestrel/PartExchangeCustody.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto rig=Example(Archetype::Sparrow);auto cloth=rig.Parts[2];cloth.Id=80;cloth.AreaM2+=1;
    AssemblyEdit edit{rig.World,rig.Id,rig.Revision,12,{{{3,cloth}}},1};
    EditAccess access{true,true,true,true};
    std::array<ComponentExchangeEvidence,1> e{{{rig.World,rig.Id,rig.Revision,12,600,PartRole::Cloth,{3,10},{80,11},{3,12},{80,13},true}}};
    auto bound=BindAssemblyExchange(rig,edit,access,e);
    Check(bound.Status==EditResult::Ready&&bound.Next.Parts[2].Id==80&&bound.Custody[0].ReturnedAfter.Item==3,"same removed cloth returned, actual replacement installed");
    auto bad=e;bad[0].ReturnedAfter.Item=81;
    Check(BindAssemblyExchange(rig,edit,access,bad).Status==EditResult::Invalid,"cannot remint old part under a new identity");
    bad=e;bad[0].InstalledAfter.History=bad[0].IncomingBefore.History;
    Check(BindAssemblyExchange(rig,edit,access,bad).Status==EditResult::Invalid,"new event cannot overwrite immutable incoming history");
    bad=e;bad[0].OwnerVerified=false;
    Check(BindAssemblyExchange(rig,edit,access,bad).Status==EditResult::Denied,"unverified proof refused");
    Check(BindAssemblyExchange(bound.Next,edit,access,e).Status==EditResult::Stale,"stale revision");
    std::puts("PASS Kestrel assembly change bound to exact returned/installed item history identities");
}
