#include "../../Source/UnwrittenLands/Quartermaster/DeliveryOffer.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    auto s=MakeFirstDelivery();
    const DeliveryFocus crate{11,22,DeliveryTarget::Crate,{true,true,true}};
    auto shown=PresentDelivery(s,crate,100);
    Check(shown.Visible&&shown.Action==Operation::PickUp&&std::strcmp(shown.Caption,"Pick up crate")==0,"one contextual action");
    Check(SubmitDelivery(s,shown,crate,102,1)==Result::Stale&&s.Revision==0,"stale display cannot act");
    auto different=crate;different.Fixture=12;
    Check(SubmitDelivery(s,shown,different,100,1)==Result::Denied,"another fixture cannot act");
    auto blocked=crate;blocked.Facts.TargetClear=false;
    Check(SubmitDelivery(s,shown,blocked,100,1)==Result::Blocked,"fresh clearance required");
    Check(SubmitDelivery(s,shown,crate,100,1)==Result::Applied,"pickup");
    Check(DeliveryDisplay(s).CrateContents==4&&DeliveryDisplay(s).Crate==Support::Hands,"carry sealed crate");
    const DeliveryFocus cradle{11,22,DeliveryTarget::Cradle,{true,true,true}};
    Check(!PresentDelivery(s,crate,101).Visible,"no repeated pickup");
    Check(SubmitDelivery(s,PresentDelivery(s,cradle,101),cradle,101,2)==Result::Applied,"deliver context");
    const DeliveryFocus wall{11,22,DeliveryTarget::WallBay,{true,true,true}};
    Check(SubmitDelivery(s,PresentDelivery(s,wall,102),wall,102,3)==Result::Applied,"build rail context");
    Check(DeliveryDisplay(s).CrateContents==1&&DeliveryDisplay(s).RailInstalled,"consumed only board and pegs");
    const DeliveryFocus rail{11,22,DeliveryTarget::Rail,{true,true,true}};
    Check(SubmitDelivery(s,PresentDelivery(s,rail,103),rail,103,4)==Result::Applied,"hang line context");
    Check(PresentDelivery(s,crate,104).Action==Operation::PutAway,"aim at open crate to put away supplies");
    const DeliveryFocus drawer{11,22,DeliveryTarget::Drawer,{true,true,true}};
    Check(SubmitDelivery(s,PresentDelivery(s,drawer,104),drawer,104,5)==Result::Applied,"put away fitting");
    Check(DeliveryDisplay(s).CrateContents==0&&DeliveryDisplay(s).Spare==Support::Drawer&&DeliveryDisplay(s).Line==Support::Rail,"visible final state");
    Check(PresentDelivery(s,rail,105).Action==Operation::TakeLine,"retrieve line when aimed at rail");
    std::puts("PASS Quartermaster DeliveryOffer: contextual First Delivery actions, visible custody and stale input refusal");
}
