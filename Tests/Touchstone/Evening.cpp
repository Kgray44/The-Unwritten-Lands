#include "../../Source/UnwrittenLands/Touchstone/SharedPage.h"
#include "../../Source/UnwrittenLands/Character/ExplorerSeat.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace Touchstone;

static Scene Fireside(Peer Reader, Peer Visitor)
{
    const Neighbours Two{{15, Reader, 301, 6, 81}, {15, Visitor, 302, 7, 82}};
    constexpr unsigned Library = Bit(Pose::Outlook) | Bit(Pose::WarmHands) | Bit(Pose::Shoulder);
    return {{Two, 60., 6., 2., .98, true, true, true, true}, Library, Library,
            Hand::None, Hand::None, true, true, {}};
}

static void Policies(Scene S)
{
    const auto Pair = S.Place.Seats;
    S.Common = Bit(Pose::Shoulder);
    S.Reversed = 0;
    int Automatic = 0, Invited = 0;
    for (int A = 0; A < 6; ++A)
    for (int B = 0; B < 6; ++B)
    {
        // Synthetic confidential provider. No profile information is returned.
        S.Close = {Pair, 11, 100, 10000, Intersection(A >= 3, Permission(A%3), B >= 3, Permission(B%3)), true};
        Rest First(Pair.A), Second(Pair.B);
        Companionship Ambient;
        const bool Settled = Ambient.Settle(First, Second, S, 123, 101);
        assert(Settled == (A == 5 && B == 5));
        Automatic += Settled;
        Rest Left(Pair.A), Right(Pair.B);
        Companionship Direct;
        const bool Asked = Direct.Invite(Left, Right, S, 124, 101);
        assert(Asked == (A >= 4 && B >= 4));
        assert(!Direct.Observe(S, 102).Ticket);
        if (!Asked) continue;
        const Reply Yes{Activity::Shoulder, 124, Pair.B.Who, Pair.A.Who};
        auto Old = Yes;
        --Old.Ticket;
        assert(!Direct.Answer(Old, true, S, 103));
        assert(Direct.Answer(Yes, true, S, 104));
        assert(!Direct.Answer(Yes, true, S, 105));
        assert(Direct.Observe(S, 106).Variation == Pose::Shoulder);
        ++Invited;
    }
    assert(Automatic == 1 && Invited == 4);
    assert(Intersection(true, Permission(99), true, Permission::Automatic) == Permission::Off);
    for (int I = 0; I < 15; ++I)
    {
        Rest First(Pair.A), Second(Pair.B);
        Companionship Link;
        assert(Link.Settle(First, Second, S, 150, 500));
        Scene Other = S;
        Id Time = 501;
        switch (I)
        {
        case 0: Other.Close.Verified = false; break;
        case 1: Other.Close.Policy++; break;
        case 2: Other.Place.Seats.B.Who.Connection++; break;
        case 3: Other.Place.Seats.A.Version++; break;
        case 4: Other.Place.Seats.B.Intent++; break;
        case 5: Other.Place.AcrossCm = 80.; break;
        case 6: Other.Place.SafeExits = false; break;
        case 7: Other.Place.Available = false; break;
        case 8: Other.Place.ClearBetween = false; break;
        case 9: Other.Common = 0; break;
        case 10: Other.Close.Mutual = Permission::Ask; break;
        case 11: Other.Close.Seats.B.Who.Identity++; break;
        case 12: Time = 10000; break;
        case 13: Link.End(Pair.B.Who, 150); break;
        case 14: Other.Place.FacingDot = std::numeric_limits<double>::quiet_NaN(); break;
        }
        assert(!Link.Observe(Other, Time).Ticket);
        assert(!Link.Observe(S, Time+1).Ticket);
        assert(!Link.Settle(First, Second, S, 151, Time+2));
    }
    Rest First(Pair.A), Second(Pair.B);
    Companionship Direct;
    const Reply ReplyToA{Activity::Shoulder, 200, Pair.B.Who, Pair.A.Who};
    assert(Direct.Invite(First, Second, S, 200, 100));
    assert(!Direct.Answer(ReplyToA, false, S, 110));
    assert(!Direct.Answer(ReplyToA, true, S, 111) && !Direct.Observe(S, 112).Ticket);
    ++S.Place.Seats.A.Intent;
    ++S.Place.Seats.B.Intent;
    S.Close.Seats = S.Place.Seats;
    Rest NextA(S.Place.Seats.A), NextB(S.Place.Seats.B);
    assert(!Direct.Settle(NextA, NextB, S, 200, 1500));
    assert(Direct.Invite(NextA, NextB, S, 201, 1500));
    ++S.Place.Seats.A.Intent;
    ++S.Place.Seats.B.Intent;
    S.Close.Seats = S.Place.Seats;
    Rest LastA(S.Place.Seats.A), LastB(S.Place.Seats.B);
    assert(Direct.Settle(LastA, LastB, S, 202, 9500));
    Direct.End(Pair.A.Who, 201);
    assert(Direct.Observe(S, 9501).Ticket == 202);
}

static void Friends(Scene S)
{
    const auto Pair = S.Place.Seats;
    Rest First(Pair.A), Second(Pair.B);
    Companionship Friends, Third;
    Scene Invalid = S;
    Invalid.Place.BothSettled = false;
    assert(!Friends.Settle(First, Second, Invalid, 30, 100));
    Invalid = S;
    Invalid.Friendly = false;
    assert(!Friends.Settle(First, Second, Invalid, 31, 101));
    Invalid = S;
    Invalid.Place.Seats.B.Slot = Pair.A.Slot;
    assert(!Invalid.Place.Fits());
    assert(Friends.Settle(First, Second, S, 32, 102));
    const auto Chosen = Friends.Observe(S, 103);
    assert(Chosen.Variation != Pose::Shoulder && Chosen.Ticket == 32);
    Scene Nearby = S;
    Nearby.Place.Seats.B = {15, {300, 3}, 303, 1, 84};
    Nearby.Place.AcrossCm = 50.;
    Rest Newcomer(Nearby.Place.Seats.B);
    assert(!Third.Settle(First, Newcomer, Nearby, 33, 104));
    Friends.End(Nearby.Place.Seats.B.Who, 32);
    Friends.End(Pair.B.Who, 31);
    assert(Friends.Observe(S, 200) == Chosen);
    Friends.End(Pair.A.Who, 32);
    assert(!Friends.Observe(S, 201).Ticket);

    S.BusyA = Hand::Right;
    S.Common = S.Reversed = Bit(Pose::WarmHands);
    Rest Left(Pair.A), Right(Pair.B);
    assert(Friends.Settle(Left, Right, S, 35, 203));
    assert(Friends.Observe(S, 204).Swap);
    S.BusyB = Hand::Left;
    assert(!Friends.Observe(S, 205).Ticket);

    S = Fireside(Pair.A.Who, Pair.B.Who);
    int Warm = 0, RecentWarm = 0;
    for (Id I = 1; I <= 112; ++I)
    {
        auto Draw = [&](Pose Recent)
        {
            Rest A(Pair.A), B(Pair.B);
            Companionship Link;
            assert(Link.Settle(A, B, S, I, 500, Recent));
            return Link.Observe(S, 550);
        };
        const auto P = Draw(Pose::Separate);
        assert(P == Draw(Pose::Separate) && P.Variation != Pose::Shoulder);
        Warm += P.Variation == Pose::WarmHands;
        RecentWarm += Draw(Pose::WarmHands).Variation == Pose::WarmHands;
    }
    assert(Warm > RecentWarm && Warm < 112 && RecentWarm > 0);
    S.Fire = false;
    Rest SummitA(Pair.A), SummitB(Pair.B);
    assert(Friends.Settle(SummitA, SummitB, S, 230, 600));
    assert(Friends.Observe(S, 650).Variation == Pose::Outlook);
    std::printf("Friendly warmth %d/112, after warmth %d/112, summit outlook\n", Warm, RecentWarm);
}

// Fixture for Keepsake's own book. Only this owner has a page index, turn
// command, hand and private next spread. No journal data lives in a pose.
struct BookFixture
{
    Peer Owner;
    Spread Open{70, 7, 5, 400};
    Id Pending{};
    Hand Grip = Hand::Left;
    Peer Reader() const { return Owner; }
    Spread Current() const { return Open; }
    bool Turning() const { return Pending != 0; }
    bool BeginTurn(Peer P, Spread Seen, Id Request)
    {
        if (P != Owner || Open != Seen || Pending) return false;
        Pending = Request;
        return true;
    }
    bool Finish(Peer P, Id Request)
    {
        if (Owner != P || !Pending || Pending != Request) return false;
        Pending = 0;
        Open = {70, 8, 6, 401};
        return true;
    }
};

static void Pages(Scene S)
{
    const auto Pair = S.Place.Seats;
    const auto Reader = Pair.A.Who, Guest = Pair.B.Who;
    constexpr Peer Observer{300, 3};
    const PageAccess Initial{S.Place, BookFixture{Reader}.Open, 40, true, false, true, true};
    const Reply Join{Activity::Page, 101, Guest, Reader};
    static_assert(!std::is_copy_constructible_v<Companionship> && !std::is_copy_constructible_v<SharedPage>);
    SharedPage Expired;
    assert(Expired.Show(Reader, Initial, 101, 100));
    assert(Expired.Show(Reader, Initial, 102, 8100)); // no intervening tick
    assert(!Expired.Answer(Join, true, Initial, 8101));
    assert(Expired.Answer({Activity::Page, 102, Guest, Reader}, true, Initial, 8102));
    assert(Expired.Show(Reader, Initial, 103, 38100));
    for (int I = 0; I < 8; ++I)
    {
        SharedPage Active;
        auto Live = Initial;
        assert(Active.Show(Reader, Live, 101, 100));
        assert(Active.Answer(Join, true, Live, 101));
        assert(Active.View(Guest, 101, Live, 102) == 400);
        switch (I)
        {
        case 0: Active.Leave(Reader, 101); break;
        case 1: Active.Leave(Guest, 101); break;
        case 2: Live.Place.BothSettled = false; break;
        case 3: Live.Place.Seats.B.Who.Connection = 0; break;
        case 4: Live.Place.ClearBetween = false; break;
        case 5: Live.Selected.Page++; break;
        case 6: Live.MayShow = false; break;
        case 7: Live.Rights++; break;
        }
        assert(!Active.View(Guest, 101, Live, 103));
        assert(!Active.View(Guest, 101, Initial, 104));
    }

    for (int I = 0; I < 11; ++I)
    {
        auto Live = Initial;
        SharedPage Page;
        assert(!Page.Show(Guest, Live, 101, 100));
        assert(Page.Show(Reader, Live, 101, 100));
        assert(!Page.View(Guest, 101, Live, 101));
        assert(!Page.Show(Reader, Live, 102, 102));
        auto Other = Join;
        Other.From = Observer;
        assert(!Page.Answer(Other, true, Live, 103));
        Other = Join;
        Other.Kind = Activity::Shoulder;
        assert(!Page.Answer(Other, true, Live, 104));
        Id Time = 110;
        switch (I)
        {
        case 0: Time = 8100; break;
        case 1: Live.Place.Seats.B.Who.Connection++; break;
        case 2: Live.Place.AcrossCm = 160.; break;
        case 3: Live.Rights++; break;
        case 4: Live.MayView = false; break;
        case 5: Live.Selected.Revision++; break;
        case 6: Live.Selected.Snapshot++; break;
        case 7: Live.Place.Seats.A.Intent++; break;
        case 8: Live.Place.Seats.B.World++; break;
        case 9: Live.Turning = true; break;
        case 10: assert(!Page.Answer(Join, false, Live, 105)); break;
        }
        assert(!Page.Answer(Join, true, Live, Time));
        assert(!Page.Answer(Join, true, Initial, Time+1));
        assert(!Page.View(Guest, 101, Initial, Time+2));
        assert(Page.Show(Reader, Initial, 102, Time+1100));
        assert(!Page.Answer(Join, true, Initial, Time+1101));
        assert(Page.Answer({Activity::Page,102,Guest,Reader}, true, Initial, Time+1102));
        Page.Leave(Guest, 101); // a delayed exit cannot steal the next share
        assert(Page.View(Guest, 102, Initial, Time+1103) == 400);
        assert(!Page.View(Guest, 102, Initial, Time+31100));
    }

    for (int I = 0; I < 5; ++I)
    {
        BookFixture Book{Reader};
        SharedPage Page;
        auto Live = Initial;
        Rest A(Pair.A), B(Pair.B);
        Companionship Link;
        Scene Close = S;
        Close.Close = {Pair, 10, 90, 9000, Permission::Automatic, true};
        Close.Common = Close.Reversed = Bit(Pose::Shoulder);
        Close.BusyA = Book.Grip;
        assert(Link.Settle(A, B, Close, 50, 100));
        assert(Page.Show(Reader, Live, 101, 100));
        assert(Page.Answer(Join, true, Live, 102));
        assert(!Page.Answer(Join, true, Live, 102)); // concurrent duplicate, serialized on authority
        Page.Leave(Observer, 101);
        assert(!Page.View(Observer, 101, Live, 103));
        assert(Page.View(Guest, 101, Live, 104) == 400);
        assert(!Page.BeginTurn(Guest, Book, Live.Selected, 66));
        assert(Page.BeginTurn(Reader, Book, Live.Selected, 66));
        assert(!Page.View(Guest, 101, Live, 105)); // before owner advances
        Live.Turning = true;
        switch (I)
        {
        case 0: Close.Place.BothSettled = false; break; // stand
        case 1: Close.Place.Seats.B.Who.Connection = 0; break; // disconnect
        case 2: Close.Close.Verified = false; break; // withdraw
        case 3: Close.Place.AcrossCm = 200.; break; // distance
        case 4: Page.Leave(Guest, 101); break; // leave only the page
        }
        assert(bool(Link.Observe(Close, 106).Ticket) == (I == 4));
        assert(Book.Grip == Hand::Left && Book.Current().Page == 7 && Book.Pending == 66);
        assert(!Book.Finish(Guest, 66) && Book.Finish(Reader, 66) && !Book.Finish(Reader, 66));
        assert(Book.Current().Book == 70 && Book.Current().Page == 8 && Book.Reader() == Reader);
        Live.Selected = Book.Current();
        Live.Turning = false;
        assert(!Page.View(Guest, 101, Live, 107) && !Page.View(Observer, 101, Live, 107));
        assert(!Page.Answer(Join, true, Live, 108));
    }

    // Solo return. Same book and furniture, fresh world incarnation and no old ticket.
    BookFixture Solo{Reader};
    SharedPage Empty;
    assert(Empty.BeginTurn(Reader, Solo, Solo.Current(), 67) && Solo.Finish(Reader, 67));
    assert(!Empty.View(Guest, 101, Initial, 200));
    assert(ExplorerSeat::Phase(2., 4.) == 1.);
}

int main()
{
    constexpr Peer One{1, 10}, Two{2, 20};
    for (bool Swap : {false, true})
    {
        auto S = Swap ? Fireside(Two, One) : Fireside(One, Two);
        Policies(S);
        Friends(S);
        Pages(S);
    }
    std::puts("PASS synthetic peers both orders: 72 permissions, 30 pose faults, 22 stale/declined offers, 10 mid-turn exits");
}
