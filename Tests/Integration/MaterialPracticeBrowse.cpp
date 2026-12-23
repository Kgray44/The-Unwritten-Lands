#include "Integration/MaterialPractice.h"
#include <cstdio>
#include <cstdlib>
void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto P=std::make_unique<FMaterialPracticeState>();
    using Order=FMaterialPracticeState::BrowseOrder;
    auto IDs=P->Browse(Order::Identity,false);
    Check(IDs.size()==100&&IDs.front()==100&&IDs.back()==199,"all individual identities");
    IDs=P->Browse(Order::Identity,true);
    Check(IDs.size()==98&&IDs.front()==102,"eligible excludes protected and reserved");
    auto Wet=P->Browse(Order::Driest,true),Long=P->Browse(Order::Longest,true),Quality=P->Browse(Order::BestCondition,true);
    Check(Wet.front()==102&&Long.front()==199&&Quality.front()==102,"distinct exact sorted choices");
    P->Selected=100;Check(P->SelectedMember()&&P->SelectedMember()->Protected,"protected visible");
    P->Selected=101;Check(P->SelectedMember()&&P->SelectedMember()->Reserved,"reserved visible");
    P->StepOrdered(1,Order::Longest,true);
    Check(P->Selected==199,"navigate to selected live item without an existing position");
    P->StepOrdered(1,Order::Longest,true);Check(P->Selected==198,"next measured length");
    Check(P->Craft(false)&&P->Latest.Parents[0].Item==198,"selected actual member consumed");
    Check(P->SelectedMember()&&!P->SelectedMember()->Protected&&!P->SelectedMember()->Reserved,"post-craft selection is usable");
    IDs=P->Browse(Order::Longest,true);
    Check(IDs.size()==97&&std::find(IDs.begin(),IDs.end(),198)==IDs.end(),"consumed member removed, others preserved");
    auto Bytes=P->Encode();auto R=std::make_unique<FMaterialPracticeState>();
    Check(FMaterialPracticeState::Decode(Bytes,*R)&&R->Selected==P->Selected&&R->Latest==P->Latest,"selection and history roundtrip");
    std::puts("Material browser: exact measured sorting, protected/reserved visibility, selection, craft and reload passed.");
}
