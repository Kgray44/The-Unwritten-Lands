#include "Architect/Repair.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Architect;
static Survey Mill()
{
    return {91,4,500,6,501,11,12,14,15,90,7,8,70,3,8,4,1,1,{100,1003},{3240,80,80},
            {{1500,1620,0,100,2600},{1500,1620,0,100,2600},80,60,100,100},
            {{0,0,500},0},0,1,{40},{41},{42}};
}
int main()
{
    const auto S=Mill();
    Fieldbook F;
    F.Select(S);
    Block Space=Block::Clear;
    const auto Show=[&]{return Inspect(F.View(),S,9,[&](Pose){return Space;});};
    const auto Good=Show();
    assert(Good.Fit.Ready() && Good.Fit.Left.Along==120 && Good.Fit.Right.Along==120);
    assert(Same(Good.Left,{171,156,760}) && Same(Good.Right,{171,-156,760}));
    assert(!F.Input(Action::Length,1) && !F.Drag(0,0,-1));
    assert(F.Input(Action::Turn,-1) && Show().Fit.Reason==Block::Turn && Show().CanAlign);
    assert(Show().Fit.Left.Along==0 && Show().Fit.Right.Along==0);
    assert(F.Input(Action::Undo) && Show().Fit.Ready() && F.Input(Action::Redo) && !Show().Fit.Ready());
    assert(F.Input(Action::Align) && F.Input(Action::Length,-100));
    assert(Show().Fit.Reason==Block::Left && Show().CanAlign);
    assert(F.Input(Action::Length,20) && Show().Fit.Reason==Block::Cut);
    F.Input(Action::Align);
    assert(F.Drag(19,-18,3240) && Show().Fit.Ready());
    assert(F.Input(Action::HoldFree) && F.Drag(10,9,3240) && Show().Fit.Reason==Block::Datum);
    assert(F.Drag(10,0,3240) && Show().Fit.Ready() && Same(Show().Centre,{172,0,760}));
    F.Input(Action::HoldFree,0);
    F.Input(Action::ToggleFree);
    assert(F.Drag(31,0,3240) && Show().Fit.Left.Across==59 && Show().Fit.Right.Across==59 && !Show().Fit.Ready());
    assert(F.Drag(0,41,3240) && Show().Fit.Reason==Block::Right);
    assert(F.Drag(0,-41,3240) && Show().Fit.Reason==Block::Left);
    Space=Block::Collision;
    assert(!Show().CanAlign);
    F.Input(Action::Align);
    assert(Show().Fit.Reason==Block::Collision);
    Space=Block::Passage;
    assert(Show().Fit.Reason==Block::Passage);
    Space=Block::Clear;
    assert(Inspect(F.View(),S,1,[](Pose){return Block::Clear;}).Fit.Reason==Block::Post);
    // A projected roof has no cover. Sample only the confirmed Homestead
    // footprint against its adjacent opening after all four pads can bear.
    assert(!RoofHolds(5,9,80) && RoofHolds(5,9,0) && RoofHolds(0,15,80));
    assert(UnderRoof(120,0,-160) && !UnderRoof(180,0,-160) && !UnderRoof(0,0,1));
    assert(!UnderRoof(360,0,-160));
    auto Live=S;
    ++Live.HomeSerial;
    assert(Inspect(F.View(),Live,9,[](Pose){return Block::Clear;}).Fit.Reason==Block::Stale);
    for (int I=0;I<60;++I) F.Input(Action::Turn);
    int Count=0;
    while (F.Input(Action::Undo)) ++Count;
    assert(Count==31 && F.Input(Action::Length,-60) && !F.Input(Action::Redo));
    assert(F.Input(Action::Cancel) && !F.Open() && !F.Bypass() && F.View()==Intent{});
    for (int T=0;T<24;++T)
    {
        auto V=S; V.Datum.Turn=T;
        F.Select(V);
        const auto P=Inspect(F.View(),V,9,[](Pose){return Block::Clear;});
        assert(P.Fit.Ready() && std::abs(std::hypot(P.Left.X-P.Right.X,P.Left.Y-P.Right.Y)-312.)<1e-6);
    }
    Live=S;
    Live.Datum.Base.X=std::numeric_limits<double>::infinity();
    assert(!Inspect({Live,{Live.Stock}},Live,9,[](Pose){return Block::Clear;}).Fit.Ready());
    std::puts("PASS mill 24 orientations, 120/120 mm seat contact, blocked, stale, cut, bypass, cancel and undo");
}
