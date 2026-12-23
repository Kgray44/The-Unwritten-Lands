#include "../../Source/UnwrittenLands/Artisan/MarkedTree.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
static void Check(bool v,const char* s){if(!v){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    TreeSurvey tree{1,20,3,4,100000,500000,3,{{{0,100000},{2000,75000},{4000,50000}}},true};
    HarvestOrder order{1,20,3,4,250,90,25};
    FallEvidence e{true,true,true,true,true,true};
    auto plan=PreviewHarvest(tree,order,e);
    Check(plan.Status==HarvestStatus::Ready && plan.StumpDry+plan.TrunkDry+plan.ChipsDry==tree.DryGrams,"conserved tapered trunk");
    Check(plan.StumpWater+plan.TrunkWater+plan.ChipsWater==50000,"moisture conserved");
    auto obstructed=e;obstructed.CorridorClear=false;
    Check(PreviewHarvest(tree,order,obstructed).Status==HarvestStatus::Blocked,"occupied corridor veto");
    auto stale=order;stale.Revision++;
    Check(PreviewHarvest(tree,stale,e).Status==HarvestStatus::Stale,"stale revision veto");
    const auto settled=AcceptFall(tree,order,plan,{30,4,true,true,false});
    Check(settled.Status==HarvestStatus::Ready && settled.DetachedId==30,"confirmed unique new trunk");
    Check(AcceptFall(tree,order,plan,{30,4,true,false,true}).Status==HarvestStatus::Held,"lodged remains held");
    auto changed=tree;changed.Revision++;
    Check(AcceptFall(changed,order,plan,{30,4,true,true,false}).Status!=HarvestStatus::Ready,"changed survey cannot accept");
    std::puts("PASS Artisan AT02: tapered source, cut loss, protected corridor, confirmed support and stale fall");
}
