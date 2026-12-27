#include "Architect/Repair.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <vector>

using namespace Architect;
static Survey Mill()
{
    return {91,4,500,6,501,11,12,14,15,90,7,8,70,3,8,4,1,1,{100,1003},{3240,80,80},
            {{1500,1620,0,100,2600},{1500,1620,0,100,2600},80,60,100,100},
            {{0,0,500},0},0,1,{40},{41},{42}};
}
// Recreate the native geometry projection independently of the writer.
static void CheckStoredShape(Survey S)
{
    const Id Beam{43};
    constexpr int Across=10;
    for (int Turn=0;Turn<24;++Turn) for (unsigned Socket=0;Socket<4;++Socket)
    {
        S.Datum.Turn=Turn;
        S.Socket=Socket;
        S.OpenSocket=(Socket+1)%4;
        std::vector<MeasuredPiece> Parts;
        const auto Add=[&](Id Token,int Kind,Point At,int Facing,unsigned Slot)
        {
            Parts.push_back({Token,Kind==6 ? Id{} : S.Masonry,{At.X,At.Y,At.Z},Kind,Facing,Slot,false});
        };
        const auto Post=[&](unsigned Step,Id Token)
        {
            auto Frame=S.Datum;
            Frame.Turn=(Turn+6*int(Step))%24;
            Add(Token,15,Frame.Local(Edge,Edge,0),Frame.Turn,(Socket+Step)%4);
        };
        const auto Holds=[&]{return MatchesInstalled(S,Parts,Beam,Across);};
        Add(S.Masonry,6,S.Datum.Base,(Turn+24-6*int(Socket))%24,0);
        Post(0,S.Left);
        Post(3,S.Right);
        Add(Beam,16,S.Datum.Member({S.Stock,Across}),Turn,Socket);
        Parts.back().Member=S.Stock;
        Parts.back().AcrossMm=Across;
        assert(Holds());
        ++Parts.back().Member.Width;
        assert(!Holds());
        Parts.back().Member=S.Stock;
        ++Parts.back().SeatDropMm;
        assert(!Holds());
        --Parts.back().SeatDropMm;
        --Parts.back().AcrossMm;
        assert(!Holds());
        ++Parts.back().AcrossMm;
        Add({48},10,S.Datum.Local(0,0,BearingHeight),Turn,Socket);
        Parts.back().CurbMm=S.Stock.Depth;
        assert(!Holds());
        Post(1,{46});
        assert(!Holds());
        Post(2,{47});
        assert(Holds());
        --Parts[4].CurbMm;
        assert(!Holds());
        ++Parts[4].CurbMm;
        ++Parts[4].Turn;
        assert(!Holds());
        --Parts[4].Turn;
        Parts.back().At[0]+=.1;
        assert(!Holds());
        Parts.back().At[0]-=.1;
        assert(Holds());
        Parts.push_back(Parts[5]);
        assert(!Holds());
        Parts.back()=Parts[4];
        assert(!Holds());
    }
    std::puts("PASS fitted geometry in 96 socket frames, 1 mm drift and missing, displaced or repeated supports rejected");
}
int main()
{
    const auto S=Mill();
    CheckStoredShape(S);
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
    int Queries=0;
    const auto Occupied=[&](Pose P)
    {
        ++Queries;
        return P.X<10 ? Block::Collision : Block::Clear;
    };
    const auto Suggest=Inspect(F.View(),S,9,Occupied,true);
    assert(Suggest.CanAlign && Suggest.Alternative.X==10 && F.View().Draft.X==0 && Queries==3);
    assert(F.AlignChecked(Suggest) && F.View().Draft.X==10);
    Queries=0;
    assert(Inspect(F.View(),S,9,Occupied,true).Fit.Ready() && Queries==1);
    assert(F.Input(Action::Undo) && F.View().Draft.X==0);
    const auto Blocked=Inspect(F.View(),S,9,[](Pose){return Block::Collision;},true);
    assert(!Blocked.CanAlign && !F.AlignChecked(Blocked));
    auto Denied=Inspect(F.View(),S,9,[](Pose){return Block::Rights;},true);
    assert(!Denied.CanAlign && !F.AlignChecked(Denied));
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
        assert(F.Input(Action::ToggleFree));
        const auto Target=V.Datum.Local(Edge+10,-1620,BearingHeight);
        // First-person eye below the ledge and a trailing camera above it.
        assert(F.Aim({Target.X-120,Target.Y,Target.Z-90},{.8,0,.6}));
        const auto Seated=F.View();
        assert(Seated.Draft.X==10 && Seated.Draft.Size.Length==3240);
        assert(F.Aim({Target.X,Target.Y-240,Target.Z+180},{0,.8,-.6}) && F.View()==Seated);
        assert(!F.Aim(Target,{1,0,0}) && !F.Aim(Target,{0,0,1}));
        assert(!F.Aim({0,0,Target.Z+10},{0,0,1}) && !F.Aim({0,0,Target.Z-1300},{0,0,1}));
        assert(F.View()==Seated);
        const auto Mark=V.Datum.Local(Edge,-1450,BearingHeight);
        assert(F.Aim({Mark.X,Mark.Y,Mark.Z-120},{0,0,1}));
        assert(F.View().Draft.Size.Length==3070 && F.View().Draft.Y==85);
        assert(F.Input(Action::Undo) && F.View()==Seated);
        const auto P=Inspect(F.View(),V,9,[](Pose){return Block::Clear;});
        assert(P.Fit.Ready() && std::abs(std::hypot(P.Left.X-P.Right.X,P.Left.Y-P.Right.Y)-312.)<1e-6);
    }
    Live=S;
    Live.Datum.Base.X=std::numeric_limits<double>::infinity();
    assert(!Inspect({Live,{Live.Stock}},Live,9,[](Pose){return Block::Clear;}).Fit.Ready());
    std::puts("PASS mill 24 orientations, upper/lower rays, bounded seat alternatives, 120/120 mm seat contact, blocked, stale, cut, bypass, cancel and undo");
}
