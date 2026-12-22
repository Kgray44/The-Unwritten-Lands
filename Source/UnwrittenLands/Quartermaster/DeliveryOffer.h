#pragma once
#include "FirstDelivery.h"
#include "../UI/WayfinderII/FieldOffer.h"

namespace Quartermaster
{
// Input arbitration stays in the existing Wayfinder action router. One offer
// is drawn for the host-resolved focus; it never grants reach, permission or
// creates extra controls. The host must bind fixture and actor IDs.
enum class DeliveryTarget : std::uint8_t { None,Crate,Cradle,WallBay,Rail,Drawer };
struct DeliveryFocus
{
    std::uint64_t Fixture=0, Actor=0;
    DeliveryTarget Target=DeliveryTarget::None;
    Access Facts{};
};
struct DeliveryOffer
{
    bool Visible=false;
    const char* Caption="";
    std::uint64_t Fixture=0,Actor=0,Revision=0,Frame=0;
    DeliveryTarget Target=DeliveryTarget::None;
    Operation Action=Operation::PickUp;
};
struct DeliveryVisual
{
    Support Crate=Support::Pad,Spare=Support::Crate,Line=Support::Belt;
    int CrateContents=0;
    bool Sealed=false,RailInstalled=false;
};
inline DeliveryVisual DeliveryDisplay(const State& S)
{
    if(!Valid(S))return {};
    return {S.Crate,S.Spare,S.Line,(S.Inputs?3:0)+(S.Spare==Support::Crate?1:0),S.Sealed,S.Rail};
}
inline DeliveryOffer PresentDelivery(const State& S,const DeliveryFocus& F,std::uint64_t Frame)
{
    if(!Valid(S)||!F.Fixture||!F.Actor||!Frame||!F.Facts.Authorized||!F.Facts.Reachable)return {};
    const char* Caption=nullptr;Operation Action=Operation::PickUp;
    switch(F.Target) {
        case DeliveryTarget::Crate:
            if(S.Crate==Support::Pad){Caption="Pick up crate";Action=Operation::PickUp;}
            else if(!S.Sealed&&S.Spare==Support::Crate){Caption="Put away supplies";Action=Operation::PutAway;}
            break;
        case DeliveryTarget::Cradle:
            if(S.Crate==Support::Hands){Caption="Set crate on bench";Action=Operation::Deliver;}break;
        case DeliveryTarget::WallBay:
            if(S.Crate==Support::Bench&&S.Inputs&&!S.Rail){Caption="Use crate to build peg rail";Action=Operation::BuildRail;}break;
        case DeliveryTarget::Rail:
            if(S.Rail&&S.Line==Support::Belt){Caption="Hang coil";Action=Operation::HangLine;}
            else if(S.Line==Support::Rail){Caption="Take coil";Action=Operation::TakeLine;}
            break;
        case DeliveryTarget::Drawer:
            if(!S.Sealed&&S.Spare==Support::Crate){Caption="Put away fitting";Action=Operation::PutAway;}break;
        default:break;
    }
    if(!Caption)return {};
    return {true,Caption,F.Fixture,F.Actor,S.Revision,Frame,F.Target,Action};
}
inline Result SubmitDelivery(State& S,const DeliveryOffer& Seen,const DeliveryFocus& Fresh,
    std::uint64_t Frame,std::uint64_t CommandId)
{
    if(!Seen.Visible||Seen.Fixture!=Fresh.Fixture||Seen.Actor!=Fresh.Actor||Seen.Target!=Fresh.Target)
        return Result::Denied;
    const WayfinderII::FieldOffer Router{Seen.Frame,Seen.Visible,false,true};
    if(Router.Check(Frame,false,true,false,true)!=WayfinderII::FieldOffer::Route::Submit||
        Seen.Revision!=S.Revision)return Result::Stale;
    const auto Current=PresentDelivery(S,Fresh,Frame);
    if(!Current.Visible||Current.Action!=Seen.Action)return Result::Denied;
    return Apply(S,{CommandId,Seen.Revision,Seen.Action},Fresh.Facts);
}
}
