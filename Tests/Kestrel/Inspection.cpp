#include "../../Source/UnwrittenLands/Kestrel/Inspection.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto A=Example(Archetype::Sparrow);
    std::array<PartObservation,6> observations{};
    for(std::size_t I=0;I<A.Parts.size();++I)observations[I]={A.Parts[I].Id,100+I,1.,true};
    auto normal=InspectRig(A,observations,1200,true);
    Check(normal.Status==InspectionStatus::Ready&&normal.Parts[0].History==100&&normal.Parts[2].Item==3,"each installed part retains own history reference");
    auto worn=observations;worn[0].Condition=.3;
    auto weak=InspectRig(A,worn,1200,true);
    Check(weak.Status==InspectionStatus::OverLimit&&weak.Parts[0].ForceMargin<1&&weak.Parts[1].ForceMargin>1,"worn spar identified separately");
    auto uncertain=observations;uncertain[2].Known=false;
    Check(InspectRig(A,uncertain,1200,true).Status==InspectionStatus::Unknown,"unknown condition not certified");
    auto duplicate=observations;duplicate[2].Item=duplicate[1].Item;
    Check(InspectRig(A,duplicate,1200,true).Status==InspectionStatus::Invalid,"wrong part identity rejected");
    Check(InspectRig(A,observations,1200,false).Status==InspectionStatus::Denied,"no private history read without access");
    Check(InspectRig(A,observations,NAN,true).Status==InspectionStatus::Invalid,"invalid load");
    std::puts("PASS Kestrel individual installed component inspection: condition, history links and structural margins");
}
