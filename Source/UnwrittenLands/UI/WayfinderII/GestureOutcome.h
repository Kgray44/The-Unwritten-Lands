#pragma once

namespace WayfinderII
{
enum class EObserved { Waiting, Matched, Unavailable, Replaced };

// Read only the replicated expression. A matching offer means the invitation
// exists, never that its recipient has agreed. Only the receiver can reply.
template<class Gesture,class Pair>
EObserved ObserveGesture(Gesture Previous,Gesture Solo,Pair Offering,Pair Answer,
    Gesture Now,Pair Kind,bool SameTicket,bool LiveTicket,bool SamePartner,bool Authority)
{
    if (Previous==Now && SameTicket)
        return Authority ? EObserved::Unavailable : EObserved::Waiting;
    if (Previous==Gesture::Idle)
    {
        if (SameTicket || !LiveTicket) return EObserved::Replaced;
        if (Offering!=Pair::None)
            return Now==Gesture::Offered && Kind==Offering && SamePartner ?
                EObserved::Matched : EObserved::Replaced;
        return Now==Solo && Solo!=Gesture::Idle && Kind==Pair::None ?
            EObserved::Matched : EObserved::Replaced;
    }
    if (Answer==Pair::None)
        return Now==Gesture::Idle && Kind==Pair::None && !SameTicket && !LiveTicket ?
            EObserved::Matched : EObserved::Replaced;
    if (Previous!=Gesture::Invited || !SameTicket || !LiveTicket || Kind!=Answer || !SamePartner)
        return EObserved::Replaced;
    const bool Paired=(Answer==Pair::Greeting && Now==Gesture::Greeting) ||
        (Answer==Pair::Portrait && Now==Gesture::Portrait) ||
        (Answer==Pair::SharedView && Now==Gesture::Look) ||
        (Answer==Pair::HighFive && Now==Gesture::HighFive) ||
        (Answer==Pair::Handshake && Now==Gesture::Handshake);
    return Paired ? EObserved::Matched : EObserved::Replaced;
}
}
