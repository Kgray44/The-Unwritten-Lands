#include "../../Source/UnwrittenLands/Quartermaster/PracticeResume.h"
#include <cstdio>
#include <cstdlib>
#include <array>
#include <string_view>
using namespace Quartermaster;
void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    using Name=std::string_view;
    const std::array<Name,3> Names={"003-newest.delivery","002-middle.delivery","001-oldest.delivery"};
    const auto Equal=[](Name A,Name B){return A==B;};
    Check(SelectPracticeReceipt(Names,Name{},false,Equal)==&Names[0],"implicit latest selection");
    Check(SelectPracticeReceipt(Names,Names[2],true,Equal)==&Names[2],"explicit older selection");
    Check(!SelectPracticeReceipt(Names,Name{"missing.delivery"},true,Equal),"missing never substitutes latest");
    Check(!SelectPracticeReceipt(Names,Name{"../001-oldest.delivery"},true,Equal),"no path traversal");
    Check(!SelectPracticeReceipt(Names,Name{},true,Equal),"explicit empty refused");
    Check(!SelectPracticeReceipt(std::array<Name,0>{},Name{},false,Equal),"empty journal");
    State S=MakeFirstDelivery(),Recovered;
    Check(RecoverPractice(Encode(S),Recovered).Accepted&&Recovered==S,"fresh record");
    Check(Apply(S,{10,0,Operation::PickUp},{true,true,true})==Result::Applied,"pickup");
    Check(Apply(S,{25,1,Operation::Deliver},{true,true,true})==Result::Applied,"place");
    Check(Apply(S,{36,2,Operation::BuildRail},{true,true,true})==Result::Applied,"rail");
    Check(Apply(S,{42,3,Operation::HangLine},{true,true,true})==Result::Applied,"coil");
    Check(Apply(S,{43,4,Operation::PutAway},{true,true,true})==Result::Applied,"drawer");
    const auto Timeline=PracticeReceiptTimeline(S);
    Check(Timeline.Valid&&Timeline.Count==5&&Timeline.Omitted==0&&Timeline.Events[0].Id==10&&Timeline.Events[4].Id==43,"chronological retained custody");
    Check(Timeline.Events[2].Expected==2&&Timeline.Events[2].Action==Operation::BuildRail,"exact installed event");
    State Long=S;
    for(std::uint64_t I=0;I<40;++I)Check(Apply(Long,{44+I,5+I,(I%2)?Operation::HangLine:Operation::TakeLine},{true,true,true})==Result::Applied,"extend receipt ring");
    const auto Tail=PracticeReceiptTimeline(Long);
    Check(Tail.Valid&&Tail.Count==32&&Tail.Omitted==13&&Tail.Events[0].Expected==13&&Tail.Events[31].Expected==44,"bounded honest retained history order");
    auto Broken=S;Broken.Receipts[2].Expected=99;
    Check(!PracticeReceiptTimeline(Broken).Valid,"invalid history never displayed");
    const auto Save=Encode(S);const auto R=RecoverPractice(Save,Recovered);
    Check(R.Accepted&&R.LastCommand==43&&Recovered==S,"exact custody and last accepted id");
    Check(Apply(Recovered,{44,5,Operation::TakeLine},{true,true,true})==Result::Applied,"resume next command");
    const auto Before=Recovered;
    Check(!RecoverPractice(std::span(Save).first(20),Recovered).Accepted&&Recovered==Before,"truncated leaves state intact");
    auto Invalid=Save;Invalid[0]=0;
    Check(!RecoverPractice(Invalid,Recovered).Accepted&&Recovered==Before,"corrupt leaves state intact");
    State Max=MakeFirstDelivery();Check(Apply(Max,{UINT64_MAX,0,Operation::PickUp},{true,true,true})==Result::Applied,"terminal id setup");
    Check(!RecoverPractice(Encode(Max),Recovered).Accepted&&Recovered==Before,"exhausted id cannot wrap");
    std::puts("Practice recovery: exact real custody, id gaps, continuation, corrupt receipts and exhausted ids passed.");
}
