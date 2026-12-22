#include "../../Source/UnwrittenLands/Artisan/WorkshopRecord.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
static void Check(bool v,const char* why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    RadialPattern master{7,1,4,{{{0,20},{100,18},{200,14},{300,20}}}};
    RadialPattern blank{8,1,4,{{{0,25},{100,25},{200,25},{300,25}}}};
    auto fit=FitCopy(master,blank,3,2);
    Check(fit.Valid&&fit.RemovedMm3>0,"actual profile removed");
    Check(!FitCopy(master,blank,3,10).Valid,"full registration deviation cannot fit");
    blank.Points[1].RadiusMm=10;
    Check(!FitCopy(master,blank,3,2).Valid,"cannot add missing stock");
    BatchJob job{1,2,7,1,6,0,0,0,0,900};
    MachineAccess A{true,true,true,true,true,true};
    WorkGrant g{1,2,1,7,1,300,{true,12,400,300,100}};
    auto j=AdvanceBatch(job,g,A);
    Check(j.Status==JobStatus::Advanced&&j.Job.Active&&j.Job.ProgressJ==300,"actual work advances one blank");
    Check(AdvanceBatch(j.Job,g,A).Status==JobStatus::Replay,"same energy grant cannot repeat");
    auto saved=EncodeWorkshop(j.Job);BatchJob restored;
    Check(DecodeWorkshop(saved,1,restored)&&restored.ProgressJ==300&&restored.Active,"partial work checkpoint survives validation");
    Check(AdvanceBatch(restored,g,A).Status==JobStatus::Replay,"restore does not debit work twice");
    auto corrupt=saved;corrupt[0]^=0x80;
    Check(!DecodeWorkshop(corrupt,1,restored)&&restored.ProgressJ==300,"corrupt save preserves existing job");
    auto invalid=restored;invalid.Last.MasterRevision=99;
    auto second=g;second.Sequence=2;
    Check(AdvanceBatch(invalid,second,A).Status==JobStatus::Invalid,"invalid last grant rejected before advancing");
    auto denied=A;denied.OutputSpace=false;
    auto next=g;next.Sequence=2;
    Check(AdvanceBatch(j.Job,next,denied).Status==JobStatus::Blocked,"full output blocks");
    next.Sequence=2;next.AllocatedJ=600;next.Receipt={true,12,800,600,200};
    auto complete=AdvanceBatch(j.Job,next,A);
    Check(complete.Status==JobStatus::CompletedUnit&&complete.Job.Done==1&&!complete.Job.Active,"completion once at actual work");
    auto bad=next;bad.Sequence=3;bad.Receipt.InputJ=1;
    Check(AdvanceBatch(complete.Job,bad,A).Status==JobStatus::Invalid,"unbalanced energy cannot consume");
    Check(DrumRequest(DrumPhase::Cut,{true,true,false,true,true})==DrumAction::Hold,"clamp feedback veto");
    Check(DrumRequest(DrumPhase::Cut,{true,true,true,true,true})==DrumAction::Engage,"qualified cutter request");
    std::puts("PASS Artisan AT05: master fitting, batch stop/replay, work and drum feedback interlock");
}
