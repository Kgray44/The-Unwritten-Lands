#include "Hearth/Evening.h"
#include <cassert>
#include <cstdio>

using namespace Hearth;
namespace Q=Quartermaster;

int main()
{
    // Existing food and fuel are fixture items. Exercise actual stock and
    // custody APIs without manufacturing a cooking or thermal result.
    const Links<Guid> Room{{1},{2},{3},{4},{5},{6},{{{7},{8}}}};
    Q::PackGraph Stock{71,4,6};
    const Q::PackLimits Limit{5000,5000,{300,300,300},{300,300,300}};
    for (unsigned I=0;I<4;++I) Stock.Nodes[I]={11+I,0,{900,900,{400,400,400}},Limit,true};
    Stock.Nodes[4]={21,11,{600,800,{60,60,190}}};
    Stock.Nodes[5]={22,11,{220,300,{70,60,50}}};
    assert(Q::ValidateGraph(Stock)==Q::PackResult::Ready);

    Delivery Fire{Room.Fire,71,4,21,11,12,Purpose::Fuel};
    Service Host{Fire,true,true,true,true,true};
    auto Refused=Host;
    Refused.Suitable=false;
    assert(Offer(Room,Stock,Fire,Refused).Status==Q::PackResult::Denied);
    auto Feed=Offer(Room,Stock,Fire,Host);
    assert(Feed.Status==Q::PackResult::Ready && Feed.Graph.Nodes[4].Parent==12);
    assert(Offer(Room,Feed.Graph,Fire,Host).Status==Q::PackResult::Stale);
    // A cancelled approach discards a plan. Owner commits once on contact.
    assert(Stock.Nodes[4].Parent==11);
    Stock=Feed.Graph;
    assert(Q::LoadOf(Stock,12).Contents.MassGrams==600);

    Delivery Last{Room.Table,71,5,22,11,13,Purpose::Supper},Other=Last;
    Other.To=14;
    Service A{Last,true,true,true,true,true},B{Other,true,true,true,true,true};
    B.ReceiverAllows=false;
    assert(Offer(Room,Stock,Other,B).Status==Q::PackResult::Denied);
    B.ReceiverAllows=true;
    const auto Supper=Offer(Room,Stock,Last,A);
    assert(Supper.Status==Q::PackResult::Ready);
    const auto Second=Offer(Room,Supper.Graph,Other,B);
    assert(Second.Status==Q::PackResult::Stale && Second.Graph==Supper.Graph);
    assert(Q::LoadOf(Second.Graph,13).Contents.MassGrams==220 && !Q::LoadOf(Second.Graph,14).Contents.MassGrams);

    Q::StockView Fuel[]{ {21,81,12,71,600,Q::StockUnit::Gram,Q::StockState::Free,5,true,true} };
    const auto Start=Observe({Room.World,Room.Fire,71,12,81,400,5,0,true},Fuel);
    assert(Start.Grams==600);
    assert(Compare(Start,Start,{400,400,0,0,0,true,true})==Comparison::Balanced);
    assert(Compare(Start,Start,{})==Comparison::Pending);
    // Only a supplied, verified receipt can attribute the missing 90 g
    // to consumption. These are synthetic quantities and simulation ticks.
    Fuel[0].Revision=9;
    Fuel[0].Quantity=510;
    auto End=Observe({Room.World,Room.Fire,71,12,81,700,9,0,true},Fuel);
    assert(Compare(Start,End,{400,700,0,0,90,false,true})==Comparison::Balanced);
    assert(Compare(Start,End,{400,700,0,0,89,false,true})==Comparison::Mismatch);
    assert(Compare(Start,End,{400,700,0,0,90,true,true})==Comparison::Mismatch);
    Fuel[0].Protected=true;
    assert(!Observe(End,Fuel).Revision);
    std::puts("Supper fixture PASS | 600 g staged, 220 g served once, paused and +300 ticks checked, heat and cooking NOT RUN");
}
