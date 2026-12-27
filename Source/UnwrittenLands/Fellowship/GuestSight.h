#pragma once
#include "Channel.h"
#include "Echoes/Observer.h"

namespace Fellowship
{
// Host-only first inspection of a visible site. An authorized receipt retry
// is a different operation. It cannot discover a site or restore a view.
// Owner is the actual controller binding, never a field sent by a guest.
template<class Look>
std::optional<Echoes::Sighting> InspectGuest(Link Owner,const Request& R,const Echoes::Site& Pin,
                                             const Echoes::Observer& Peer,const Look& Read)
{
    const auto& B=Pin.Past.Bay;
    if (Owner!=Peer.From || R.What!=Action::Observe || !R.Sequence ||
        R.Site!=B.Site || R.Slot!=B.Slot || R.Operation || R.Item || R.History ||
        R.Generation!=Peer.Live.Generation) return {};
    const auto Seen=Peer.Inspect(Pin,Read);
    if (R.Generation!=Peer.Live.Generation || Owner!=Peer.From) return {};
    return Seen;
}
}
