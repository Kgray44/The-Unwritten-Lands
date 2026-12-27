#include "Fixture.h"
#include "Hearth/Table.h"
#include <limits>
using namespace Trial;

struct Contents
{
    Arrangement CurrentItems{RecordLinks(Mill)};
    double Height=90.;
    const Arrangement& Current() const { return CurrentItems; }
    bool Matches(const Links<Guid>& Room) const { return Room==CurrentItems.Room; }
    bool Measure(ItemId Item,Shape& S) const
    {
        if (Item!=100) return false;
        S={5,8,38};
        return true;
    }
    bool Resolve(Guid,Byte,Surface&) const { return false; }
    bool Clear(const Setting&,const Placed&) const { return true; }
    double Clearance(Box,double) const { return Height; }
};

void LoadedTable()
{
    House H;
    Checks Live{H};
    Builder Host{H,11,{4}};
    Contents Items;
    Items.CurrentItems.Count=1;
    Items.CurrentItems.Items[0]={100,0,ToGuid(Mill.Table),0,Mount::Top,{31,15},-4.};
    auto& D=Host.Ghost;
    D.Kind=Kind::Table;
    D.Moving=Mill.Table;
    D.Transform={{27,11,0},6};
    D.Turn=6;
    auto Commit=[&](const Arrangement& Seen)
    {
        return ConfirmTable<Kind>(Host,H,Mill,D,Vec{},Bounds,Live,Items,Seen);
    };
    const auto Painted=Items.Current();
    assert(Commit(Painted).Why==Fit::Passage);
    D.Turn=D.Transform.Turn=12;
    Items.Height=29.;
    assert(Commit(Painted).Why==Fit::Tall && !Host.Commits);
    Items.Height=90.;
    Items.CurrentItems.Items[0].Angle=5.;
    assert(Commit(Painted).Why==Fit::Changed);
    Host.Allowed=false;
    assert(Commit(Items.Current()).Why==Fit::Protected && !Host.Commits);
    Host.Allowed=true;
    assert(Commit(Items.Current()).Ready() && Host.Commits==1 && H.Saved.Find(Mill.Table)->Turn==12);
}

int main()
{
    LoadedTable();
    House H;
    Checks Live{H};
    Builder A{H,11,{7}}, B{H,12,{8}};
    Seats Port{A,Mill,Live}, Guest{B,Mill,Live};
    auto Try=[&](Draft D){ return Confirm<Kind>(A,H,Mill,D,Vec{},Bounds,Live); };
    auto PreviewOnly=[&](){ return Moving<Kind>(H,Mill,A.Ghost,Vec{},Bounds,Live); };
    Corner Room;
    assert(Read<Kind>(H,Mill,Vec{},Bounds,Room));
    PairPreview Suggested;
    assert(ByTheFire(Room.Table,Room.Fire,0,27.,27.,Suggested));
    for (int I=0;I<2;++I)
    {
        const auto& P=H.Saved.Pieces[4+I];
        assert(P.At.X==Suggested.Chairs[I].X && P.At.Y==Suggested.Chairs[I].Y &&
            P.Turn==Suggested.Turns[I]);
    }
    auto Backwards=Room.Table;
    Backwards.Cos=-1.;
    assert(ByTheFire(Backwards,Room.Fire,12,27.,27.,Suggested) && Suggested.Turns[0]==23);
    assert(!ByTheFire(Backwards,Room.Fire,24,27.,27.,Suggested));
    const auto Original=H.Saved.Pieces[4];
    assert(PreviewOnly().Ready()); // real 18 cm grade offset
    H.Saved.Pieces[3].At.Z=-53.;
    assert(!PreviewOnly().Ready());
    H.Saved.Pieces[3].At.Z=-18.;
    auto First=A.Ghost;
    A.Ghost.Turn=A.Ghost.Transform.Turn=22;
    assert(PreviewOnly().Ready() && Try(First)==Obstacle::Changed);
    A.Ghost.Transform.At={289,0,0};
    assert(Try(A.Ghost)==Obstacle::Door);
    A.Ghost.Transform.At={-10,95,0};
    assert(Try(A.Ghost)==Obstacle::Seat);
    A.Ghost.Transform.At={-135,-123,0};
    assert(Try(A.Ghost)==Obstacle::Table);
    A.Ghost=First;
    A.Ghost.Transform.At.X=std::numeric_limits<double>::quiet_NaN();
    assert(!PreviewOnly().Ready());
    A.Ghost=First;
    Live.Table=false;
    assert(Try(First)==Obstacle::Table);
    Live.Table=true;
    Live.Exit=false;
    assert(Try(First)==Obstacle::Exit);
    Live.Exit=true;
    Live.Outside=false;
    assert(Try(First)==Obstacle::Door);
    Live.Outside=true;
    A.Allowed=false;
    assert(Try(First)==Obstacle::Changed && !A.Commits);
    assert(Port.Inspect().UseBlock==EHomeBlock::Protected);
    A.Allowed=true;
    assert(H.Saved.Serial==4 && H.Saved.Pieces[4].At.Equals(Original.At,0.));
    assert(Try(First)==Obstacle::None && Try(First)==Obstacle::Changed);
    assert(H.Saved.Pieces[4].Builder==Original.Builder && H.Saved.Pieces[4].Id==Original.Id);
    const auto T=Port.Inspect();
    assert(T.Verb==EHomeVerb::Sit && T.UseBlock==EHomeBlock::None);
    Live.Exit=false;
    Obstacle Hint{};
    assert(Port.Inspect(&Hint).UseBlock==EHomeBlock::Unavailable && Hint==Obstacle::Exit);
    assert(Port.Interact(T).Outcome==EHomeOutcome::Rejected && H.Uses.empty());
    Live.Exit=true;
    B.Selected=A.Selected;
    auto Race=Guest.Inspect();
    assert(Port.Interact(T).Outcome==EHomeOutcome::Accepted);
    assert(Guest.Interact(Race).Outcome==EHomeOutcome::Rejected && H.Uses.size()==1);
    A.Ghost.Serial=H.Saved.Serial;
    assert(Try(A.Ghost)==Obstacle::Occupied);
    B.Selected={8};
    assert(Guest.Interact(Guest.Inspect()).Outcome==EHomeOutcome::Accepted && H.Uses.size()==2);
    Live.Exit=false;
    auto Stand=Port.Inspect();
    assert(Stand.Verb==EHomeVerb::Stand && Port.Interact(Stand).Outcome==EHomeOutcome::Accepted);
    assert(Port.Interact(Stand).Outcome==EHomeOutcome::Rejected && H.Uses.size()==1);
    assert(H.Uses.front().Player==B.Player);
    assert(Guest.Interact(Guest.Inspect()).Outcome==EHomeOutcome::Accepted && H.Uses.empty());
    Support Seated{true,false,true,true,true};
    assert(!Seated.Offers(Activity::Recline) && Seated.Offers(Activity::Read));
    Seated.BackRest=true;
    assert(Seated.Offers(Activity::Recline));
    Seated.BodyFits=false;
    assert(!Seated.Offers(Activity::Recline) && Seated.Offers(Activity::Stand));
    std::puts("Mill fixture PASS | move, rotate, stale, occupied, exit, door, reach, race, independent stand, recline offer");
}
