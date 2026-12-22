#include "../../Source/UnwrittenLands/Kestrel/ExchangeReceipt.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto rig=Example(Archetype::Sparrow);auto cloth=rig.Parts[2];cloth.Id=80;cloth.AreaM2+=1;
    AssemblyEdit edit{rig.World,rig.Id,rig.Revision,12,{{{3,cloth}}},1};
    const std::array<ComponentExchangeEvidence,1> e{{{rig.World,rig.Id,rig.Revision,12,600,PartRole::Cloth,{3,10},{80,11},{3,12},{80,13},true}}};
    auto r=MakeExchangeReceipt(rig,edit,{true,true,true,true},e,777);
    Check(ValidExchangeReceipt(r),"actual exchange receipt");
    const auto packet=EncodeExchangeReceipt(r);ExchangeReceipt restored;
    Check(DecodeExchangeReceipt(packet,rig.World,rig.Id,restored)&&restored.Custody[0].InstalledAfter.Item==80&&restored.Transaction==777,"durable assembly and exact custody history references");
    Check(ReadExchangeReceipt(restored,r.Next,true)==ExchangeReadback::Exact,"same current state");
    auto conflict=r.Next;conflict.Parts[2].AreaM2+=.1;
    Check(ReadExchangeReceipt(restored,conflict,true)==ExchangeReadback::Conflict,"same revision geometry mismatch");
    ++conflict.Revision;
    Check(ReadExchangeReceipt(restored,conflict,true)==ExchangeReadback::Historical,"older receipt cannot overwrite newer assembly");
    Check(ReadExchangeReceipt(restored,r.Next,false)==ExchangeReadback::Denied,"unconfirmed owner receipt");
    auto corrupt=packet;corrupt[155]^=1;
    Check(!DecodeExchangeReceipt(corrupt,rig.World,rig.Id,restored)&&restored.Transaction==777,"corrupt record refused");
    std::puts("PASS Kestrel atomic exchange receipt, exact identities and historical readback");
}
