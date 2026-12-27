#pragma once

#include "Intent.h"
#include <array>

namespace Touchstone
{
// A readback of an accepted Hearth slot or Explorer sit. The connection,
// support version and deliberate sitting generation must all still match.
struct Sitting
{
    Id World{}; // live world incarnation, not just a persistent save ID
    Peer Who;
    Id Slot{}, Version{}, Intent{};
    bool Valid() const { return World && Who.Valid() && Slot && Version && Intent; }
    bool operator==(const Sitting&) const = default;
};
struct Neighbours
{
    Sitting A, B;
    bool Valid() const
    {
        return A.Valid() && B.Valid() && A.World == B.World && A.Slot != B.Slot &&
               A.Who.Identity != B.Who.Identity;
    }
    bool Includes(Peer P) const { return P == A.Who || P == B.Who; }
    bool operator==(const Neighbours&) const = default;
};

// Supplied afresh by the seat, peer rights and posture owners. Never infer
// permission from geometry. No pose here can reposition either player.
struct Together
{
    Neighbours Seats;
    double AcrossCm{}, DepthCm{}, HeightCm{}, FacingDot{};
    bool BothSettled{}, ClearBetween{}, SafeExits{}, Available{};
    bool Fits() const
    {
        return Seats.Valid() && BothSettled && ClearBetween && SafeExits && Available &&
            std::abs(AcrossCm) >= 45. && std::abs(AcrossCm) <= 155. &&
            std::abs(DepthCm) <= 45. && std::abs(HeightCm) <= 25. &&
            FacingDot >= .70 && FacingDot <= 1.;
    }
};

enum class Permission { Off, Ask, Automatic };
// Only for the private provider. Neither individual choice belongs in the
// meeting, a replicated state or a reply. An unresolved match returns Off.
constexpr Permission Intersection(bool MasterA, Permission A, bool MasterB, Permission B)
{
    if (!MasterA || !MasterB || A <= Permission::Off || B <= Permission::Off ||
        A > Permission::Automatic || B > Permission::Automatic) return Permission::Off;
    return A == Permission::Automatic && B == Permission::Automatic ? Permission::Automatic : Permission::Ask;
}

// Only a fresh, confidential provider result for *seated shoulder rest*.
// The ordinary listen server has no such provider and must pass {}.
// Time throughout is monotonic session milliseconds. Changes issue new IDs.
struct ShoulderGrant
{
    Neighbours Seats;
    Id Policy{}, Issued{}, Until{};
    Permission Mutual{};
    bool Verified{};
    bool Allows(Neighbours Pair, Id Now, bool Invited) const
    {
        return Verified && Policy && Seats == Pair && Issued <= Now && Now < Until &&
            Until - Issued <= 30000 && (Mutual == Permission::Automatic ||
                (Invited && Mutual == Permission::Ask));
    }
};

enum class Activity { None, Shoulder, Page };
struct Reply
{
    Activity Kind{};
    Id Ticket{};
    Peer From, To;
    bool operator==(const Reply&) const = default;
};

// One transient ticket per channel. Numbers come from the existing session
// request sequence. The caller resolves From from the replying connection.
class Invitation
{
    Reply Expected{};
    Id Last{}, Start{};
public:
    bool Open() const { return Expected.Ticket != 0; }
    bool Active(Id Now) const { return Open() && Now >= Start && Now - Start < 8000; }
    bool Offer(Activity Kind, Neighbours Pair, Id Ticket, Id Now)
    {
        if (!Pair.Valid() || Kind == Activity::None || Ticket <= Last || Active(Now) ||
            (Last && (Now < Start || Now - Start < 1000))) return false;
        Start = Now;
        Last = Ticket;
        Expected = {Kind, Ticket, Pair.B.Who, Pair.A.Who};
        return true;
    }
    bool Matches(Reply Answer) const { return Open() && Answer == Expected; }
    void Clear() { Expected = {}; }
};

enum class Pose : unsigned { Separate, Outlook, WarmHands, Shoulder };
constexpr unsigned Bit(Pose P) { return 1u << unsigned(P); }

// Embodiment supplies fit INCLUDING the transition and both roles. Zero
// common support means independent rest. No vendor animation is required.
struct Scene
{
    Together Place;
    unsigned Common{}, Reversed{};
    Hand BusyA{}, BusyB{};
    bool Friendly{}, Fire{};
    ShoulderGrant Close;

    bool Fits(Pose P, bool Swap) const
    {
        if (!Place.Fits() || !((Swap ? Reversed : Common) & Bit(P))) return false;
        switch (P)
        {
        case Pose::Outlook: return Friendly;
        case Pose::WarmHands: return Friendly && Fire && Free(Swap ? BusyB : BusyA, Hand::Both);
        case Pose::Shoulder: return std::abs(Place.AcrossCm) <= 78. && std::abs(Place.DepthCm) <= 15. &&
            std::abs(Place.HeightCm) <= 10. && Place.FacingDot >= .90;
        default: return false;
        }
    }
};

struct Presentation
{
    Id Ticket{}, Start{};
    Pose Variation{};
    bool Swap{};
    bool operator==(const Presentation&) const = default;
};

// One handle attached to each accepted sit for its lifetime. A fresh sit,
// never a camera change, restart of animation or a nearby third person,
// creates a new opportunity. No seat/grip authority is stored here.
class Rest
{
    friend class Companionship;
    Sitting At;
    bool Used{};
public:
    explicit Rest(Sitting Seat) : At(Seat) {}
    Rest(const Rest&) = delete;
    Rest& operator=(const Rest&) = delete;
};

// Run on the authority game thread. Keep the presentation only. Resolve
// rights before each transition/sustain and clear locally on Cancel too.
class Companionship
{
    Neighbours Pair{};
    Presentation Current{};
    Invitation Ask;
    Id Policy{}, Expiry{}, LastTime{}, LastTicket{};
    bool Manual{};

    void Clear()
    {
        Ask.Clear();
        Current = {};
        Pair = {};
        Policy = Expiry = 0;
        Manual = false;
    }
    bool Available(Rest& A, Rest& B, const Scene& S, Id Now, Id Ticket)
    {
        if (Ask.Open() && Now >= LastTime && !Ask.Active(Now)) Clear();
        return Ticket > LastTicket && !Current.Ticket && !Ask.Open() && Now >= LastTime &&
            !A.Used && !B.Used && S.Place.Seats == Neighbours{A.At, B.At} && S.Place.Fits();
    }
    void Bind(Rest& A, Rest& B, const Scene& S, Id Now, Presentation Chosen)
    {
        A.Used = B.Used = true;
        Pair = S.Place.Seats;
        LastTime = Now;
        Current = Chosen;
        LastTicket = Chosen.Ticket;
        if (Chosen.Variation == Pose::Shoulder)
        {
            Policy = S.Close.Policy;
            Expiry = S.Close.Until;
        }
    }
public:
    Companionship() = default;
    Companionship(const Companionship&) = delete;
    Companionship& operator=(const Companionship&) = delete;

    // Seed with a single authority draw and both sit generations. Prefer
    // fire-facing warmth or an open view. Reduce the previous variation's
    // weight. Retain this draw for the entire meeting.
    bool Settle(Rest& A, Rest& B, const Scene& S, Id Ticket, Id Now, Pose Recent = Pose::Separate)
    {
        if (!Available(A, B, S, Now, Ticket)) return false;
        struct Option { Pose Kind; bool Reverse; unsigned End; };
        std::array<Option, 6> Options{};
        unsigned Total = 0, Count = 0;
        for (auto P : {Pose::Outlook, Pose::WarmHands, Pose::Shoulder})
        {
            if (P == Pose::Shoulder && !S.Close.Allows(S.Place.Seats, Now, false)) continue;
            for (bool Swap : {false, true})
            {
                if (!S.Fits(P, Swap)) continue;
                const unsigned Weight = P == Pose::Shoulder ? 24 : P == Pose::WarmHands ? 20 : S.Fire ? 8 : 20;
                Total += Recent == P ? Weight / 4 : Weight;
                Options[Count++] = {P, Swap, Total};
            }
        }
        if (!Count) return false;
        const Id Draw = (Ticket ^ (A.At.Intent * 31) ^ (B.At.Intent * 101)) % Total;
        for (unsigned I = 0; I < Count; ++I)
        {
            const auto& Pick = Options[I];
            if (Draw >= Pick.End) continue;
            Bind(A, B, S, Now, {Ticket, Now, Pick.Kind, Pick.Reverse});
            return true;
        }
        return false;
    }

    // An explicit invitation always needs a matching reply, even for two
    // Automatic choices. No visible contact before that reply.
    bool Invite(Rest& A, Rest& B, const Scene& S, Id Ticket, Id Now)
    {
        if (!Available(A, B, S, Now, Ticket) || !S.Close.Allows(S.Place.Seats, Now, true) ||
            !(S.Fits(Pose::Shoulder, false) || S.Fits(Pose::Shoulder, true)) ||
            !Ask.Offer(Activity::Shoulder, S.Place.Seats, Ticket, Now)) return false;
        Bind(A, B, S, Now, {Ticket, Now, Pose::Shoulder, !S.Fits(Pose::Shoulder, false)});
        Manual = true;
        return true;
    }

    Presentation Observe(const Scene& S, Id Now)
    {
        if (!Current.Ticket) return {};
        if (Now < LastTime || S.Place.Seats != Pair || !S.Fits(Current.Variation, Current.Swap) ||
            (Ask.Open() && !Ask.Active(Now)) ||
            (Current.Variation == Pose::Shoulder && (Now >= Expiry || Policy != S.Close.Policy ||
                !S.Close.Allows(Pair, Now, Manual))))
        {
            Clear();
            return {};
        }
        LastTime = Now;
        return Ask.Open() ? Presentation{} : Current;
    }

    bool Answer(Reply R, bool Accept, const Scene& S, Id Now)
    {
        if (!Ask.Matches(R)) return false;
        if (!Accept) { Clear(); return false; }
        Observe(S, Now);
        if (!Ask.Matches(R)) return false;
        Ask.Clear();
        Current.Start = Now;
        return true;
    }

    void End(Peer Who, Id Ticket)
    {
        if (Pair.Includes(Who) && Ticket == Current.Ticket) Clear();
    }
};
}
