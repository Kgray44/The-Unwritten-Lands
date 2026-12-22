#include "../../Source/UnwrittenLands/Quartermaster/BankGuide.h"
#include <cstdio>
#include <cstdlib>
#include <string_view>
using namespace Quartermaster;
void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    State S=MakeFirstDelivery();DeliveryFocus F{1,2,DeliveryTarget::Crate,{true,true,true}};
    const auto O=PresentDelivery(S,F,1);auto G=BankGuide(S,O,F);
    Check(G.Visible&&!G.Blocked&&std::string_view(G.Crate)=="Crate on pad"&&std::string_view(G.Coil)=="Coil on belt","initial custody");
    auto Blocked=F;Blocked.Facts.TargetClear=false;
    Check(BankGuide(S,O,Blocked).Blocked,"blocked placement shown");
    Check(Apply(S,{1,0,Operation::PickUp},{true,true,true})==Result::Applied,"pick up");
    Check(!BankGuide(S,O,F).Visible,"stale offer not shown");
    F.Target=DeliveryTarget::Cradle;G=BankGuide(S,PresentDelivery(S,F,2),F);
    Check(G.Visible&&std::string_view(G.Crate)=="Crate in hands","carried custody");
    Check(Apply(S,{2,1,Operation::Deliver},{true,true,true})==Result::Applied,"deliver");
    Check(Apply(S,{3,2,Operation::BuildRail},{true,true,true})==Result::Applied,"build");
    Check(Apply(S,{4,3,Operation::HangLine},{true,true,true})==Result::Applied,"hang");
    Check(Apply(S,{5,4,Operation::PutAway},{true,true,true})==Result::Applied,"fitting");
    F.Target=DeliveryTarget::Rail;G=BankGuide(S,PresentDelivery(S,F,6),F);
    Check(G.Visible&&std::string_view(G.Coil)=="Coil on rail"&&std::string_view(G.Fitting)=="Fitting in drawer"&&std::string_view(G.Rail)=="Rail installed","actual complete custody guide");
    F.Actor=9;Check(!BankGuide(S,PresentDelivery(S,{1,2,DeliveryTarget::Rail,{true,true,true}},6),F).Visible,"foreign focus cannot display");
    std::puts("Bank guide: actual custody, blocked placement, stale and foreign focus rejected.");
}
