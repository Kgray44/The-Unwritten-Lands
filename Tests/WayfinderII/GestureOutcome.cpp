// ExpressionKinds.h contains the two enum declarations from ExplorerExpression.h.
#include "ExpressionKinds.h"
#include "GestureOutcome.h"
#include <cassert>
#include <initializer_list>

int main()
{
    using G=EExplorerGesture;
    using P=EExplorerInvitation;
    using namespace WayfinderII;
    for (auto Want : {G::Wave,G::Point,G::Look,G::Portrait,G::Rest,G::Sit})
    {
        auto Solo=[&](G Current,bool Server=false){
            return ObserveGesture(G::Idle,Want,P::None,P::None,Current,P::None,
                Current==G::Idle,Current!=G::Idle,false,Server);
        };
        assert(Solo(G::Idle)==EObserved::Waiting);
        assert(Solo(G::Idle,true)==EObserved::Unavailable);
        assert(Solo(Want)==EObserved::Matched && Solo(Want,true)==EObserved::Matched);
        assert(Solo(G::Invited)==EObserved::Replaced);
    }
    for (auto Kind : {P::Greeting,P::HighFive,P::Portrait,P::SharedView,P::Handshake})
    {
        assert(ObserveGesture(G::Idle,G::Idle,Kind,P::None,G::Offered,Kind,false,true,true,false)==EObserved::Matched);
        assert(ObserveGesture(G::Idle,G::Idle,Kind,P::None,G::Offered,Kind,false,true,false,false)==EObserved::Replaced);
        const auto Result=Kind==P::Greeting ? G::Greeting : Kind==P::Portrait ? G::Portrait :
            Kind==P::HighFive ? G::HighFive : Kind==P::SharedView ? G::Look : G::Handshake;
        auto Reply=[&](G Next,bool SameTicket,bool Peer){
            return ObserveGesture(G::Invited,G::Idle,P::None,Kind,Next,Kind,SameTicket,true,Peer,false);
        };
        assert(Reply(G::Invited,true,true)==EObserved::Waiting);
        assert(Reply(Result,true,true)==EObserved::Matched);
        assert(Reply(Result,false,true)==EObserved::Replaced);
        assert(Reply(Result,true,false)==EObserved::Replaced);
        assert(Reply(G::Point,true,true)==EObserved::Replaced);
        assert(ObserveGesture(G::Invited,G::Idle,P::None,Kind,G::Idle,P::None,false,false,false,false)==EObserved::Replaced);
    }
    for (auto Before : {G::Invited,G::Offered,G::Sit,G::Rest})
        assert(ObserveGesture(Before,G::Idle,P::None,P::None,G::Idle,P::None,false,false,false,false)==EObserved::Matched);
}
