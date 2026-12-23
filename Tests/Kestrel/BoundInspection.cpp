#include "../../Source/UnwrittenLands/Kestrel/BoundInspection.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto a=Example(Archetype::Sparrow);InstalledRigView v{a.World,a.Id,a.Revision,6};
    for(std::size_t I=0;I<a.Parts.size();++I)v.Parts[I]={a.Parts[I].Role,{a.Parts[I].Id,100+I,1.,true}};
    auto r=InspectInstalledRig(a,v,6,1200,true);
    Check(r.Status==BoundInspectionStatus::Ready&&r.Inspection.Parts[2].History==102,"committed physical role links");
    auto bad=v;bad.Parts[2].Observation.Item=80;
    Check(InspectInstalledRig(a,bad,6,1200,true).Status==BoundInspectionStatus::Invalid,"mismatched installed identity");
    Check(InspectInstalledRig(a,v,7,1200,true).Status==BoundInspectionStatus::Stale,"stale custody revision");
    bad=v;++bad.AssemblyRevision;
    Check(InspectInstalledRig(a,bad,6,1200,true).Status==BoundInspectionStatus::Stale,"stale engineering revision");
    bad=v;bad.Parts[2].Observation.Known=false;
    Check(InspectInstalledRig(a,bad,6,1200,true).Inspection.Status==InspectionStatus::Unknown,"unknown physical condition stays unknown");
    std::puts("PASS Kestrel bound inspection checks both assembly and custody revisions");
}
