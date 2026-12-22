#include "Integration/MaterialPractice.h"
#include <cstdio>
#include <cstdlib>
void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto P=std::make_unique<FMaterialPracticeState>();using Order=FMaterialPracticeState::BrowseOrder;
    const auto first=P->BrowsePage(Order::Identity,false,0);Check(first.Page==0&&first.Pages==13&&first.Items.size()==8&&first.Items.front()==100,"first exact page");
    const auto last=P->BrowsePage(Order::Identity,false,999);Check(last.Page==12&&last.Items.size()==4&&last.Items.back()==199,"last page clamped");
    const auto available=P->BrowsePage(Order::Longest,true,0);Check(available.Items.front()==199&&available.Items[1]==198,"available measures sorted");
    Check(!P->ChooseMember(100,true)&&P->Selected==142,"available filter blocks protected selection");
    Check(P->ChooseMember(100,false)&&P->SelectedMember()->Protected,"protected can still be inspected");
    Check(P->ChooseMember(198,true)&&P->Inspect()->NaturalSource==4098,"pick exact live member and history by row");
    Check(P->Craft(false)&&P->Latest.Parents[0].Item==198,"row choice becomes exact consumed twig");
    const auto Before=P->Selected;Check(!P->ChooseMember(198,false)&&P->Selected==Before,"stale clicked consumed item rejected");
    auto Bytes=P->Encode();auto R=std::make_unique<FMaterialPracticeState>();
    Check(FMaterialPracticeState::Decode(Bytes,*R)&&R->Latest==P->Latest&&R->Selected==P->Selected,"history survives reload");
    const auto consumed=R->ConsumedOrigins();
    Check(consumed.size()==3&&std::find(consumed.begin(),consumed.end(),std::uint64_t(198))!=consumed.end(),"exact twig and both fibers remain browsable after consumption and reload");
    const auto traced=R->TraceSource(198);
    Check(traced.Status==Quartermaster::HistoryStatus::Complete&&traced.Events.size()==2&&traced.Events.front().NaturalSource==4098&&traced.Events.back()==R->Latest,"reverse trace exact source to basket after reload");
    const auto unrelated=R->TraceSource(197);
    Check(unrelated.Status==Quartermaster::HistoryStatus::Complete&&unrelated.Events.size()==1,"unconsumed sibling not incorrectly attached to basket");
    std::puts("Paged stock browser: actual measured rows, stable exact selected member, stale rejection and lineage passed.");
}
