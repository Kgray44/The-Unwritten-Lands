#include "../../Source/UnwrittenLands/Kestrel/AssemblyEdit.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto a=Example(Archetype::Sparrow);
    auto fabric=a.Parts[2];fabric.Id=80;fabric.AreaM2+=2;fabric.Kg+=.5;
    auto s=AssemblyEdit{a.World,a.Id,a.Revision,1,{{{a.Parts[2].Id,fabric}}},1};
    const EditAccess access{true,true,true,true};
    auto p=PlanAssemblyEdit(a,s,access);
    Check(p.Status==EditResult::Ready&&p.Next.Revision==2&&p.Next.Parts[2].Id==80,"replace cloth on bench");
    Check(Derive(p.Next).R.AreaM2>Derive(a).R.AreaM2,"actual aerodynamic property changes");
    Check(p.Removed[0]==3&&p.Installed[0]==80,"exact custody delta");
    Check(PlanAssemblyEdit(p.Next,s,access).Status==EditResult::Stale,"old command cannot reinstall");
    auto denied=access;denied.Folded=false;
    Check(PlanAssemblyEdit(a,s,denied).Status==EditResult::Denied,"no midflight edits");
    denied=access;denied.OwnsParts=false;
    Check(PlanAssemblyEdit(a,s,denied).Status==EditResult::Denied,"no foreign parts");
    auto mismatch=s;mismatch.Replacements[0].Replacement.SpanM+=1;
    Check(PlanAssemblyEdit(a,mismatch,access).Status==EditResult::Incompatible,"cannot stretch cloth to fit");
    auto reuse=s;reuse.Replacements[0].Replacement.Id=4;
    Check(PlanAssemblyEdit(a,reuse,access).Status==EditResult::Invalid,"existing part cannot duplicate");
    auto wide=Example(Archetype::Albatross);
    auto group=s;group.Count=3;
    for(std::size_t i=0;i<3;++i){auto q=wide.Parts[i];q.Id=90+i;group.Replacements[i]={a.Parts[i].Id,q};}
    auto upgraded=PlanAssemblyEdit(a,group,access);
    Check(upgraded.Status==EditResult::Ready&&Derive(upgraded.Next).R.SpanM==10,"atomic three-piece upgrade");
    const auto bytes=EncodeAssembly(upgraded.Next);Assembly restored;
    Check(DecodeAssembly(bytes,a.World,a.Id,2,restored)&&Derive(restored).R.SpanM==10,"exact revision restore");
    Check(EncodeAssembly(restored)==bytes,"exact stable packet roundtrip");
    Check(!DecodeAssembly(bytes,99,a.Id,2,restored),"wrong world rejected");
    auto tampered=bytes;tampered[14]=17;
    tampered.back()=SnapshotChecksum({tampered.data(),tampered.size()-1});
    Check(!DecodeAssembly(tampered,a.World,a.Id,2,restored),"invalid curve count rejected even with valid checksum");
    auto corrupt=bytes;corrupt[9]^=1;
    Check(!DecodeAssembly(corrupt,a.World,a.Id,2,restored)&&Derive(restored).R.SpanM==10,"corrupt restore does not mutate");
    Check(!DecodeAssembly(bytes,a.World,a.Id,1,restored),"stale revision rejected");
    std::puts("PASS Kestrel bench assembly: coherent component upgrades, custody, permission, persistence and revision");
}
