#pragma once

#include "Visit.h"

namespace Fellowship
{
// Only the private channel of the owning controller receives these fields.
// The opaque serial is bound to the connection by Core. No player ID,
// authority flags, reach, inventory, personal data or save image on input.
struct Stamp
{
    Key Incarnation=0, Serial=0;
    bool operator==(const Stamp&) const = default;
};
inline Stamp AddressOf(Link Bound) { return {Bound.Incarnation,Bound.Serial}; }

enum class Action : std::uint8_t { Observe, Offer, Accept, Reserve, Fit, Withdraw, Recover };
struct Request
{
    Action What=Action::Observe;
    Key Sequence=0, Generation=0, Site=0, Slot=0, Item=0, History=0, Operation=0;
    bool operator==(const Request&) const = default;
};

// An authorized view of one public repair. No Waymark bytes, unrelated
// inventory, coordinates, user profile, photo or relationship payload.
struct Observation
{
    Key Generation=0, Site=0, Slot=0, Neighbor=0, Transfer=0, Operation=0, Item=0;
    Key Origin=0, Shaped=0, Delivered=0, Installed=0, StockRevision=0, AssemblyRevision=0;
    Guid Piece{};
    bool operator==(const Observation&) const = default;
};

inline bool WellFormed(const Observation& V)
{
    return V.Generation && V.Site && V.Slot && V.Neighbor && V.Slot!=V.Neighbor &&
        V.Transfer && V.Item && V.Origin && V.Shaped && V.Delivered &&
        V.StockRevision && V.AssemblyRevision && V.Operation!=V.Transfer &&
        bool(V.Operation)==bool(V.Installed) && bool(V.Operation)==(V.Piece!=Guid{});
}

enum class Outcome : std::uint8_t { Denied, Refresh, Conflict, Pending, Committed };
struct Answer
{
    Outcome Status=Outcome::Denied;
    Observation View{};
};

// At most one outstanding command per owning client. An explicit resend
// reuses its original sequence, so the server can only read the receipt.
// No pending command survives a new connection.
class Outbox
{
    Request Last{};
    bool Waiting=false;
    Key Floor=0;
    Answer Reply{};
public:
    const Answer& Latest() const { return Reply; }

    bool Prepare(Request& R)
    {
        if (Waiting)
        {
            R.Sequence=Last.Sequence;
            return R==Last;
        }
        if (Last.Sequence==UINT64_MAX) return false;
        R.Sequence=Last.Sequence+1;
        Last=R;
        Waiting=true;
        Reply={Outcome::Pending};
        return true;
    }

    bool Receive(Key Sequence,const Answer& Incoming)
    {
        if (!Waiting || Sequence!=Last.Sequence) return false;
        Waiting=false;
        Reply={Incoming.Status};
        if (Incoming.Status!=Outcome::Committed) return true;
        const auto& V=Incoming.View;
        if (!WellFormed(V) || V.Generation<Floor || V.Generation<Last.Generation ||
            V.Site!=Last.Site || V.Slot!=Last.Slot || (Last.What!=Action::Observe &&
            (V.Item!=Last.Item || (Last.Operation!=V.Transfer && Last.Operation!=V.Operation))))
        {
            Reply={Outcome::Conflict};
            return false;
        }
        Floor=V.Generation;
        Reply=Incoming;
        return true;
    }
};

// Only the server constructs this dispatch decision. Recover is a read
// against Core's original binding, including on a new link after cold start.
enum class Path { Refuse, Refresh, Conflict, Inspect, Recover, Execute };
class Inbox
{
    Request Previous{};
    bool Readable=false;
public:
    Path Route(const Visit& Session,Link Owner,Stamp Envelope,const Descriptor& Live,
               const Grant& Policy,const Request& R)
    {
        if (Envelope!=AddressOf(Owner) || !R.Sequence ||
            !Session.Allows(Owner,Live,Policy,Right::Visit)) return Path::Refuse;
        if (R.Sequence==Previous.Sequence)
        {
            if (R!=Previous) return Path::Conflict;
            if (!Readable || !Session.Allows(Owner,Live,Policy,Right::Observe,R.Site)) return Path::Refuse;
            return R.What==Action::Observe ? Path::Inspect : Path::Recover;
        }
        if (R.Sequence<Previous.Sequence || R.Sequence-Previous.Sequence!=1) return Path::Refresh;

        // Consume even a refused request on this reliable ordered channel.
        // A later grant must neither revive it nor leave the next request stuck.
        Previous=R;
        Readable=false;
        if (!R.Generation || !R.Site || !R.Slot || !Session.Allows(Owner,Live,Policy,Right::Observe,R.Site))
            return Path::Refuse;
        if (R.Generation>Live.Generation) return Path::Refresh;
        if (R.What==Action::Observe)
        {
            if (R.Operation || R.Item || R.History) return Path::Conflict;
        }
        else if (!R.Operation || !R.Item || !R.History) return Path::Conflict;

        Right Required;
        switch (R.What)
        {
        case Action::Offer: Required=Right::Supply; break;
        case Action::Accept: Required=Right::Receive; break;
        case Action::Reserve: case Action::Fit: Required=Right::Fit; break;
        case Action::Withdraw: case Action::Observe: case Action::Recover: Required=Right::Observe; break;
        default: return Path::Refuse;
        }
        if (!Session.Allows(Owner,Live,Policy,Required,R.Site)) return Path::Refuse;
        Readable=true;
        if (R.What==Action::Observe) return Path::Inspect;
        if (R.What==Action::Recover || R.Generation<Live.Generation) return Path::Recover;
        return Path::Execute;
    }
};

// Apply the current grant a second time after a synchronous owner callback.
// No result can carry another bay's data or report an unpublished generation.
inline Answer ProjectAnswer(const Visit& Session,Link Owner,const Descriptor& Live,
                            const Grant& Policy,const Request& R,const Answer& Result)
{
    if (!Session.Allows(Owner,Live,Policy,Right::Observe,R.Site)) return {};
    if (Result.Status!=Outcome::Committed) return {Result.Status};
    const auto& V=Result.View;
    if (!WellFormed(V) || V.Generation!=Live.Generation || V.Site!=R.Site || V.Slot!=R.Slot)
        return {Outcome::Conflict};
    if (R.What!=Action::Observe)
    {
        const bool Transfer=R.Operation==V.Transfer && R.History==V.Shaped;
        const bool Fit=R.Operation==V.Operation && R.History==V.Delivered;
        if (R.Item!=V.Item || !R.Operation || (!Transfer && !Fit) ||
            ((R.What==Action::Offer || R.What==Action::Accept) && !Transfer) ||
            ((R.What==Action::Reserve || R.What==Action::Fit) && !Fit))
            return {Outcome::Conflict};
    }
    return Result;
}
}
