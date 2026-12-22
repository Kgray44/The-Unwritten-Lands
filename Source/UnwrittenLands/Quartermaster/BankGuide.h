#pragma once
#include "DeliveryOffer.h"
namespace Quartermaster
{
struct BankGuideView{
    bool Visible=false,Blocked=false;
    const char* Caption="",*Crate="",*Rail="",*Coil="",*Fitting="";
};
inline BankGuideView BankGuide(const State& S,const DeliveryOffer& O,const DeliveryFocus& Focus)
{
    if(!Valid(S)||!O.Visible||O.Revision!=S.Revision||O.Fixture!=Focus.Fixture||O.Actor!=Focus.Actor||O.Target!=Focus.Target)return {};
    const auto Current=PresentDelivery(S,Focus,O.Frame);
    if(!Current.Visible||Current.Action!=O.Action)return {};
    const auto V=DeliveryDisplay(S);
    return {true,!Focus.Facts.TargetClear,Current.Caption,
        V.Crate==Support::Pad?"Crate on pad":V.Crate==Support::Hands?"Crate in hands":"Crate on bench",
        V.RailInstalled?"Rail installed":"Rail pending",
        V.Line==Support::Rail?"Coil on rail":"Coil on belt",
        V.Spare==Support::Drawer?"Fitting in drawer":"Fitting in crate"};
}
}
