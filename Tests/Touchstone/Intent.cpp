#include "../../Source/UnwrittenLands/Touchstone/FieldActions.h"
#include "../../Source/UnwrittenLands/Homestead/HomePhysics.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Touchstone;
namespace Q = Quartermaster;
enum class Key { None, E, Remap, Pad };
struct Token
{
    Id Value{};
    bool IsValid() const { return Value != 0; }
    bool operator==(const Token&) const = default;
};
// No UObjects in this fixture. Exercise HomeIntent's real target, reach and
// chair checks. Only the last builder call and its world are substituted.
struct Observed
{
    Token World{5}, Id{7}, Builder{2}, Walker{8};
    int Serial = 6, Kind = 1, Session = 4;
    bool Active{}, Shared{};
    EHomeVerb Verb = EHomeVerb::Open;
    EHomeBlock UseBlock{};
    double SeatStart{}, DistanceCm = 115.;
};
struct Builder
{
    Observed Current;
    int Commits{};
    Observed Inspect() const { return Current; }
    struct Reply { EHomeOutcome Outcome; };
    Reply Interact(const Observed& Seen)
    {
        assert(HomeIntent::SameTarget(Seen, Current));
        ++Commits;
        return {EHomeOutcome::Accepted};
    }
};

int main()
{
    constexpr Id Box = 200, Door = 100, Chair = 300;
    Context C{5, {8, 3}, 7, 0, 0, Hand::None, true, false};
    Builder Home;
    auto H = Home.Inspect(), Seat = H;
    Seat.Id = {9};
    Seat.Verb = EHomeVerb::Sit;
    Seat.UseBlock = HomePhysics::AtSeat(75., 0., 92., 1.) ? EHomeBlock::None : EHomeBlock::AlignSeat;
    auto Bank = Q::MakeFirstDelivery();
    Q::DeliveryFocus Crate{11, 8, Q::DeliveryTarget::Crate, {true, true, true}};
    Candidate Sweep[]{HomeChoice(Door, H, .955, C.Busy),
        CrateChoice(Box, Bank, Crate, 10, .98, 105., true), HomeChoice(Chair, Seat, .94, C.Busy)};
    UseFocus<Key> Focus;
    auto Twin = Sweep[0];
    ++Twin.Key.Object;
    const Candidate Tied[]{Twin, Sweep[0]};
    assert(Choose(C, Tied).Key.Object == Door);
    const Candidate Ambiguous[]{Sweep[0], Sweep[0]};
    assert(!Choose(C, Ambiguous, {}, Door).Ready());
    auto InUse = Sweep[2];
    InUse.AimDot = 1.;
    InUse.Occupied = true;
    const Candidate Behind[]{Sweep[1], InUse};
    assert(Choose(C, Behind).Issue == Block::Occupied);
    assert(Focus.Draw(10, Key::Remap, C, Sweep).Key.Object == Box);
    Sweep[0].AimDot = .985;
    assert(Focus.Draw(11, Key::Remap, C, Sweep).Key.Object == Box); // small jitter
    assert(Focus.Press(11, Key::E, Key::Remap, 1, C, Sweep) == Edge::Pass);
    assert(Focus.Press(11, Key::Remap, Key::Remap, 1, C, Sweep) == Edge::Locked);
    auto Changed = C;
    Changed.FirstPerson = true;
    assert(!Focus.Finish(Key::Remap, Key::Remap, Changed, Sweep).Command);
    assert(!Focus.Finish(Key::Remap, Key::Remap, C, Sweep).Command);
    auto Start = [&](Id Object)
    {
        auto P = Focus.Draw(20, Key::Pad, C, Sweep, Object);
        assert(P.Ready() && P.Key.Object == Object);
        assert(Focus.Press(21, Key::Pad, Key::Pad, 42, C, Sweep) == Edge::Locked);
    };
    Start(Door);
    assert(!Focus.Track(C, std::span{Sweep}.subspan(1)));
    assert(!Focus.Finish(Key::Pad, Key::Pad, C, Sweep).Command);
    Start(Chair);
    assert(!Focus.Finish(Key::Pad, Key::Remap, C, Sweep).Command);
    Start(Box);
    Changed = C;
    Changed.Epoch++;
    assert(!Focus.Track(Changed, Sweep));
    Focus.Draw(4, Key::Pad, C, Sweep);
    assert(Focus.Press(6, Key::Pad, Key::Pad, 2, C, Sweep) == Edge::Suppress);
    Start(Door);
    auto R = Focus.Finish(Key::Pad, Key::Pad, C, Sweep);
    assert(!Focus.Finish(Key::Pad, Key::Pad, C, Sweep).Command);
    for (int i = 0; i < 11; ++i)
    {
        auto Bad = Sweep[0];
        auto Live = C;
        switch (i)
        {
        case 0: Bad.BodyCm = 220.01; break;
        case 1: Bad.Clear = false; break;
        case 2: Bad.Occupied = true; break;
        case 3: Bad.Allowed = false; break;
        case 4: Bad.Key.Revision++; break;
        case 5: Bad.Key.Action = Verb::Close; break;
        case 6: Live.Actor.Connection++; break;
        case 7: Bad.BodyCm = std::numeric_limits<double>::quiet_NaN(); break;
        case 8: Live.OwnsUse = false; break;
        case 9: Live.Busy = Hand::Right; break;
        case 10: Bad.Needs = Hand::Left; break;
        }
        assert(Validate(R, Live, Bad) != Block::None);
    }
    Home.Current.Id = {99}; // even another door with the same serial
    assert(!SubmitHome(R, C, Home, Door, H));
    Home.Current = H;
    assert(SubmitHome(R, C, Home, Door, H) && Home.Commits == 1);
    C.Busy = Hand::Right;
    assert(Choose(C, Sweep, {}, Box).Issue == Block::Hands);
    assert(GestureHand(C.Busy, Hand::Right) == Hand::Left);
    assert(GestureHand(Hand::Left, Hand::Right, Hand::Left) == Hand::None);
    assert(HomeChoice(Door, H, 1., C.Busy).Needs == Hand::Left);
    C.Busy = Hand::None;
    Start(Box);
    R = Focus.Finish(Key::Pad, Key::Pad, C, Sweep);
    const auto Offer = Q::PresentDelivery(Bank, Crate, 20);
    assert(Validate(R, C, Sweep[1]) == Block::None);
    assert(Q::SubmitDelivery(Bank, Offer, Crate, 21, R.Command) == Q::Result::Applied);
    assert(Q::SubmitDelivery(Bank, Offer, Crate, 21, R.Command) == Q::Result::Stale);
    C.Held = Box;
    C.Busy = Carried(Bank);
    assert(C.Busy == Hand::Both && GestureHand(C.Busy, Hand::Right) == Hand::None);
    Crate.Target = Q::DeliveryTarget::Cradle;
    const auto Put = CrateChoice(Box, Bank, Crate, 22, 1., 130., true);
    assert(Check(C, Put) == Block::None && Put.Key.Action == Verb::SetDown);
    assert(Q::SubmitDelivery(Bank, Q::PresentDelivery(Bank, Crate, 22), Crate, 22, 43) == Q::Result::Applied);
    assert(Carried(Bank) == Hand::None && Bank.Revision == 2);
    C.Busy = Hand::None;
    C.Held = 0;
    Start(Chair);
    R = Focus.Finish(Key::Pad, Key::Pad, C, Sweep);
    Home.Current = Seat;
    Home.Current.UseBlock = EHomeBlock::Occupied;
    assert(!SubmitHome(R, C, Home, Chair, Seat));
    Home.Current = Seat;
    assert(SubmitHome(R, C, Home, Chair, Seat));
    C.OwnSeat = 51;
    Seat.Verb = EHomeVerb::Stand;
    Seat.SeatStart = 5.;
    Home.Current = Seat;
    Sweep[2] = HomeChoice(Chair, Seat, -1., C.Busy, 51);
    assert(Choose(C, Sweep).Key.Action == Verb::Stand);
    C.Busy = Hand::Both;
    assert(!Choose(C, Sweep, {}, 999).Ready() && OwnExit(C, Sweep).Key.Slot == 51);
    assert(!*Hint({}));
    Start(Chair);
    R = Focus.Finish(Key::Pad, Key::Pad, C, Sweep);
    Home.Current.SeatStart++;
    assert(!SubmitHome(R, C, Home, Chair, Seat, 51));
    Home.Current = Seat;
    assert(SubmitHome(R, C, Home, Chair, Seat, 51));
    std::puts("PASS Use: 3 targets, remap/pad, 11 commit faults, exact chair exit, Quartermaster revision 2");
}
