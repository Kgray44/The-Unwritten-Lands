#include "../../Source/UnwrittenLands/Kestrel/MovementBoundary.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto R=StockRig();auto s=Equipped(1,2,3);s.Mode=Phase::Loaded;s.Open=1;
    FrameInput f{1,2,3,1,7,0,.01,{1200,0,-100},{0,0,0},1.2,{true,true,true,true,true,false},{0,0,1}};
    MovementState state{s,{},0,0};
    auto p=ProposeMovement(R,state,f);
    Check(p.Valid&&p.Next.LastFrame==1&&p.AccelerationCmS2.z>0,"physical acceleration in cm, no gravity added");
    Check(!ProposeMovement(R,p.Next,f).Valid,"same movement frame no reapplication");
    auto blocked=f;blocked.Allowed.Clear=false;
    auto q=ProposeMovement(R,state,blocked);
    Check(q.Valid&&q.Next.Equipment.Open==0&&q.AccelerationCmS2.Length()==0,"blocked sweep removes wing force");
    auto wrong=f;wrong.RigRevision++;
    Check(!ProposeMovement(R,state,wrong).Valid,"wrong assembly revision");
    auto view=Present(p.Next,R,p.Forces);
    Check(view.Valid&&view.SpanM==R.SpanM&&view.HarnessLoadN>=0,"accepted physical presentation");
    auto save=MakeRecovery(p.Next,123,true);
    Check(save.Valid&&save.Rig==2,"persistent rig identity");
    auto recovered=RestoreFolded(save,1,true);
    Check(recovered.Valid&&recovered.Equipment.Mode==Phase::Folded&&recovered.Equipment.Open==0,"safe recovery no midair respawn");
    Check(!RestoreFolded(save,2,true).Valid&&!RestoreFolded(save,1,false).Valid,"wrong world or invalid support rejects");
    std::puts("PASS Kestrel movement boundary, stale-frame rejection, presentation, safe folded recovery");
}
