#include "../../Source/UnwrittenLands/Traverse/TravellingGesture.h"
#include <cassert>
#include <cstdio>
#include <limits>
#ifdef TRAVERSE_TOUCHSTONE
#include "Touchstone/FieldActions.h"
#endif

using namespace Traverse;

// Substitute only the transport and physical seat. Keep the live action signatures.
struct LocalHands
{
    Action Current{};
    Hand Busy{}, Locked{};
    int Ticket=0;
    bool Allowed=true, Supported=true;
    double Speed=0.;
    bool RequestWave()
    {
        if (!Allowed || !Supported || !WalkPace(Speed,430.) || WaveHand(Busy)==Hand::None) return false;
        Locked=WaveHand(Busy);
        Current=Action::Wave;
        ++Ticket;
        return true;
    }
    bool RequestSit()
    {
        if (!Allowed || !Supported || Speed>=4. || Busy!=Hand::None) return false;
        Current=Action::Sit;
        ++Ticket;
        return true;
    }
    bool EndExpression(int Seen)
    {
        if (!Seen || Seen!=Ticket) return false;
        Current=Action::None;
        Locked=Hand::None;
        return true;
    }
    bool RequestStand(int Seen) { return Current==Action::Sit && EndExpression(Seen); }
};

int main()
{
    for (unsigned char B=0; B<5; ++B)
    for (unsigned char L=0; L<4; ++L)
    {
        const auto Chosen=WaveHand(Hand(B),Hand(L));
        assert(Chosen==Hand::None || (!(B & unsigned(Chosen)) && (!L || L==unsigned(Chosen))));
#ifdef TRAVERSE_TOUCHSTONE
        assert(unsigned(Chosen)==unsigned(Touchstone::GestureHand(
            Touchstone::Hand(B),Touchstone::Hand::Right,Touchstone::Hand(L))));
#endif
    }
    assert(!WalkPace(std::numeric_limits<double>::quiet_NaN(),430.));
    assert(!WalkPace(760.,430.) && WalkPace(431.,430.) && !WalkPace(431.01,430.));
    LocalHands A,B;
    A.Speed=430.;
    A.Busy=Hand::Right;
    Press Remap;
    assert(Remap.Update(Action::Wave,true,false)==Action::None);
    assert(Remap.Update(Action::Wave,true,true)==Action::None);
    Remap.Update(Action::Wave,false,true);
    assert(QuickExpression(A,Remap.Update(Action::Wave,true,true),A.Current,A.Ticket));
    assert(A.Locked==Hand::Left && A.Busy==Hand::Right);
    const int Old=A.Ticket;
    assert(Remap.Update(Action::Wave,true,true)==Action::None);
    assert(WaveHand(Hand::None,A.Locked)==Hand::Left && WaveHand(Hand::Left,A.Locked)==Hand::None);
    assert(QuickExpression(A,Action::Cancel,A.Current,Old));
    assert(A.Current==Action::None && A.Speed==430. && A.Busy==Hand::Right);
    A.Busy=Hand::Both;
    assert(!QuickExpression(A,Action::Wave,A.Current,A.Ticket));
    A.Busy=Hand::Left;
    assert(QuickExpression(A,Action::Wave,A.Current,A.Ticket) && A.Locked==Hand::Right);
    assert(!QuickExpression(A,Action::Cancel,A.Current,Old));
    assert(QuickExpression(A,Action::Wave,A.Current,A.Ticket));
    A.Busy=Hand::None;
    assert(!QuickExpression(A,Action::Sit,A.Current,A.Ticket));
    A.Speed=0.;
    B.Allowed=false;
    assert(!QuickExpression(B,Action::Sit,B.Current,B.Ticket));
    B.Allowed=true;
    assert(QuickExpression(A,Action::Sit,A.Current,A.Ticket));
    assert(QuickExpression(B,Action::Sit,B.Current,B.Ticket));
    assert(!QuickExpression(A,Action::Cancel,A.Current,Old));
    assert(QuickExpression(A,Action::Cancel,A.Current,A.Ticket));
    assert(A.Current==Action::None && B.Current==Action::Sit);
    assert(QuickExpression(B,Action::Sit,B.Current,B.Ticket));
    puts("PASS hand selection, walking, focus, immediate exit, stale cancel, independent fire seats (transport fixture)");
}
