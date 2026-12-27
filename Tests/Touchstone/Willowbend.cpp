// Optional combined test. See docs/Touchstone/Willowbend.md for the owner
// headers and fixture include paths. Standalone Intent and Evening need none.
#include "../../Source/UnwrittenLands/Touchstone/FieldActions.h"
#include "../../Source/UnwrittenLands/Touchstone/Seated.h"
#include "Hearth/Fixture.h"
#include "Keepsake/Outing.h"
#include "Keepsake/JournalLink.h"
#include "Keepsake/BookControls.h"
#include "Character/ExplorerReading.h"
#include "Traverse/TravellingGesture.h"
#include "Fellowship/Visit.h"

namespace T = Touchstone;
namespace F = Fellowship;
namespace K = Keepsake;

struct Angles { double Lean = 5., Turn{}, Roll{}; };
struct Journal
{
    T::Peer Owner;
    T::Spread At;
    T::Id Turn{};
    K::Desk Desk{};
    K::Turn Edge{};
    T::Peer Reader() const { return Owner; }
    T::Spread Current() const { return At; }
    bool Turning() const { return Turn != 0; }
    bool BeginTurn(T::Peer P, T::Spread Page, T::Id Command)
    {
        if (P != Owner || Page != At || Turn) return false;
        if (K::Command(Desk, K::Intent::Next) != K::Choice::Forward) return false;
        Edge.Begin(1, false);
        Turn = Command;
        return true;
    }
};

int main()
{
    Trial::House House;
    Trial::Checks Check{House};
    Trial::Builder A{House,7,{7}}, B{House,8,{7}};
    Hearth::Seats Host{A, Trial::Mill, Check}, Guest{B, Trial::Mill, Check};
    T::Context First{15,{7,6},1,0,0,T::Hand::None,true,true};
    T::Context Second{15,{8,9},1,0,0,T::Hand::None,true,false};
    auto Use = [](auto& Seats, const T::Context& C, T::Id Command)
    {
        const auto Seen = Seats.Inspect();
        const auto Choice = T::HomeChoice(Seen.Id.N, Seen, 1., C.Busy, C.OwnSeat);
        T::UseFocus<int> Focus;
        const std::array Sweep{Choice};
        assert(Focus.Draw(10, 25, C, Sweep).Ready());
        assert(Focus.Press(10, 25, 25, Command, C, Sweep) == T::Edge::Locked);
        return std::pair{Seen, Focus.Finish(25, 25, C, Sweep)};
    };
    auto Commit = [](auto& Seats, const T::Context& C, auto Locked)
    {
        return T::SubmitHome(Locked.second, C, Seats, Locked.first.Id.N, Locked.first, C.OwnSeat);
    };
    const auto SeatA = Use(Host, First, 1), Race = Use(Guest, Second, 2);
    Check.Exit = false;
    assert(!Commit(Host, First, SeatA) && House.Uses.empty());
    Check.Exit = true;
    assert(Commit(Host, First, Use(Host, First, 3)));
    assert(!Commit(Guest, Second, Race) && House.Uses.size() == 1);
    B.Selected = {8};
    assert(Commit(Guest, Second, Use(Guest, Second, 4)) && House.Uses.size() == 2);
    First.OwnSeat = 3;
    Second.OwnSeat = 4;
    const auto& Chairs = House.State().Pieces;
    const auto Offset = Chairs[5].At - Chairs[4].At;
    const T::Neighbours Pair{{15, First.Actor, 7, 4, 3}, {15, Second.Actor, 8, 4, 4}};
    const auto Dot = Chairs[4].Facing().Vector() | Chairs[5].Facing().Vector();
    T::Together Place{Pair, Offset.Y, Offset.X, Offset.Z, Dot, House.Uses.size()==2, true, true, true};
    T::Scene Room{Place, T::Bit(T::Pose::Outlook), 0, {}, {}, true, true, {}};
    T::Rest Left(Pair.A), Right(Pair.B);
    T::Companionship Friends;
    assert(Friends.Settle(Left, Right, Room, 30, 100));
    auto Public = Friends.Observe(Room, 200);
    Angles One, Two;
    T::RestingPose(One, Public, false, Offset.Y, 200, false);
    T::RestingPose(Two, Public, true, Offset.Y, 200, false);
    assert(One.Lean < 5. && Two.Lean == 5.);
    T::RestingPose(Two, Public, true, Offset.Y, 200, true);
    assert(Two.Lean > 5. && Two.Roll == 0. && One.Roll == 0.);

    F::Visit Visit(15,8);
    const F::Link Connection{15,9,8};
    const F::Descriptor Island{{{1,2,3,4},1,33},91,1,1,1,1};
    F::Grant Grant{91,8,1,2,true,true};
    assert(Visit.Begin(Connection, Island, Grant, 1, 100) == F::Admission::Waiting);
    assert(Visit.Finish(Connection, Island, Island, Grant, 2, true) == F::Admission::Ready);
    const auto Admitted = [&] { return T::Present(Pair.B, Visit, Connection, Island, Grant, F::Right::Observe, 2); };
    assert(Admitted());
    Grant.Observe = false;
    assert(!Admitted());
    Grant.Observe = true;

    Outing::Host Album;
    Album.Gather();
    Album.Step(1, K::Action::Start, 600);
    Album.Step(2, K::Action::Mount, 640, 620);
    const auto Before = Album.Image();
    const K::JournalPage Leaf{Outing::Book,620,1,Album.Receipt.Root,{1,2,3,4},K::PrintKind::Photograph};
    const K::Edition Edition{Leaf,{Leaf.Book,8,31,620,1,Album.Saved.Revision,2,Album.Receipt.Root}};
    const K::Reading Visitor{8,31,2,true};
    const K::Permission Rights{Edition.For,true,false,false,500,0,{}};
    Journal Book{First.Actor,{Leaf.Book.Album,Leaf.Page,Leaf.Revision,12,Leaf.Book.World,Album.Saved.Revision,
                              Album.Receipt.Root.Item,Album.Receipt.Root.History}};
    const K::Edition Mine{Leaf,{Leaf.Book,7,6,620,1,Album.Saved.Revision,1,Album.Receipt.Root}};
    Book.Desk.Page = K::Project(Mine, {7,6,1,true}, {Mine.For,true,false,false},
                                Album.Saved,Album.Receipt,Album.View(),500);
    Book.Desk.Next = Book.Desk.MayInvite = true;
    assert(K::Command(Book.Desk, K::Intent::Share) == K::Choice::Offer);
    T::PageAccess Live{Place,Book.At,2,true,false,true,Admitted()};
    T::SharedPage Share;
    auto Project = [&](K::Permission Access, T::Id Now)
    {
        auto Allowed = T::Audience(Share, Second.Actor, Edition, 12, Live, Now, Access);
        return K::Project(Edition,Visitor,Allowed,Album.Saved,Album.Receipt,Album.View(),500);
    };
    assert(Share.Show(First.Actor, Live, 31, 200));
    assert(!Project(Rights, 250).Open);
    assert(Share.Answer({T::Activity::Page,31,Second.Actor,First.Actor}, true, Live, 251));
    auto WrongAlbum = Rights;
    ++WrongAlbum.Scope.Book.Album;
    assert(!Project(WrongAlbum, 252).Open);
    auto OtherItem = Rights;
    ++OtherItem.Scope.Subject.Item;
    assert(!Project(OtherItem, 252).Open);
    auto View = Project(Rights, 252);
    assert(View.Open && View.Specimen == K::Mount::Original && View.KnownMill && View.Day == 1);
    assert(View.Print == K::Picture::Unavailable && !View.GathererCredited);
    auto Viewer = Book.Desk;
    Viewer.Page = View;
    assert(K::Command(Viewer, K::Intent::Next) == K::Choice::None);
    assert(K::Command(Viewer, K::Intent::Leave) == K::Choice::Exit);
    auto Wrong = Rights;
    Wrong.Scope.Page = 630;
    assert(!Project(Wrong, 253).Open);
    assert(T::GestureHand(T::Hand::Right, T::Hand::Right) ==
        T::Hand(Traverse::WaveHand(Traverse::Hand::Right)));
    ExplorerReading::Cue Cue;
    assert(T::ReadingCue(Cue, Pair.A, Pair.A, T::Hand::Both, 2., 4., true) == T::ReadingPose::Unavailable);
    assert(T::ReadingCue(Cue, Pair.A, Pair.A, T::Hand::Right, 2., 4., true) == T::ReadingPose::Lap);
    assert(T::ReadingCue(Cue, Pair.A, Pair.A, T::Hand::None, 2., 4., true) == T::ReadingPose::BoundBook);
    assert(Share.BeginTurn(First.Actor, Book, Book.At, 32));
    Book.Edge.Advance(.13f);
    assert(Book.Edge.Moving() && !Project(Rights, 254).Open);
    const auto Mid = ExplorerReading::Evaluate(Cue,4.8,7.2);
    assert(Mid.State == ExplorerReading::Result::Turning && Mid.Page > 0. && Mid.Page < 1.);
    Check.Exit = false;
    B.Allowed = false;
    Second.Busy = T::Hand::Both;
    const auto Stand = Use(Guest, Second, 33);
    assert(Commit(Guest, Second, Stand) && House.Uses.size() == 1);
    assert(!Commit(Guest, Second, Stand) && House.Uses.front().Player == A.Player);
    Room.Place.BothSettled = false;
    assert(!Friends.Observe(Room, 260).Ticket);
    assert(Visit.End(Connection, [&](F::Link) { Share.Leave(Second.Actor,31); }));
    assert(!Admitted() && Book.Turn == 32 && Book.Owner == First.Actor);
    assert(ExplorerReading::Evaluate(Cue,5.8,6.2).Page == 1.);
    Book.Edge.Advance(.26f);
    assert(!Book.Edge.Moving());
    Book.At.Page = 630; // fixture owner commits exactly one turn
    Book.Turn = 0;
    assert(!Project(Rights, 300).Open && Album.Image() == Before);
    assert(Commit(Host, First, Use(Host, First, 34)) && House.Uses.empty());

    Outing::Host Morning;
    Morning.Receipt = Album.Receipt;
    assert(Morning.Load(Before) && Morning.Find().Slot == 620);
    const auto Saved = K::PackRibbon({{Outing::Book,Book.At.Page},Leaf});
    K::Ribbon Local;
    auto OtherReader = Outing::Book;
    OtherReader.Owner = Second.Actor.Identity;
    assert(!K::ReadRibbon(Saved,OtherReader,Outing::Leaves,Local));
    assert(K::ReadRibbon(Saved,Outing::Book,Outing::Leaves,Local));
    assert(K::Reopen(Local.Last,Outing::Book,Outing::Leaves) == 630 && Local.Link.Page == 620);
    Trial::House Return{House.Saved,{}};
    Hearth::Corner RoomAgain;
    assert(Hearth::Read<Trial::Kind>(Return,Trial::Mill,Trial::Vec{},Trial::Bounds,RoomAgain));
    assert(!RoomAgain.Claims[0].Held && !RoomAgain.Claims[1].Held);
    T::SharedPage Fresh;
    assert(!Fresh.View(Second.Actor,31,Live,310));
    std::puts("PASS portable Willowbend: chair race, two rests, masked print, mid-turn stand, reader 620 -> 630, mounted leaf 620 restored");
}
