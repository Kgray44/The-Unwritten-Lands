#pragma once

#include "Dog.h"

namespace Menagerie
{
// Borrowed on the Wilds game thread. Sequence is the host residency epoch,
// shared by both observers, never a client-generated spawn request.
struct Window
{
    Home At;
    Key Sequence{};
    bool Authority{},Enabled{};
};

enum class Admission { Denied, Occupied, Held, Entered };
enum class Update { Stale, Suspended, Advanced };

// One of these transient attachments per admitted Wilds site. No actor,
// tick source, file store or ownership table. Life continues in the original
// Residents object. Only Wilds dismisses the combined interest window.
class Meeting
{
    Residents& Saved;
    Key Latest{};
    bool Active{};
    std::array<Dog,2> Live{};
    double Last{};

    bool Matches(const Window& W) const
    {
        return W.Authority && W.At==Saved.At && W.Sequence && W.Sequence==Latest;
    }
    void Suspend()
    {
        Live={};
        Active=false;
    }

public:
    explicit Meeting(Residents& Source) : Saved(Source) {}
    Meeting(const Meeting&)=delete;
    Meeting& operator=(const Meeting&)=delete;

    const Dog* Find(Word Id) const
    {
        if (Active)
            for (int I=0; I<2; ++I) if (Id==Saved.Dogs[I].Id) return &Live[I];
        return nullptr;
    }

    template<class Probe>
    Admission Enter(const Window& W,double Now,const Room& R,std::span<const Visitor> People,Probe&& Support)
    {
        if (!W.Authority || !W.Enabled || !W.Sequence || W.At!=Saved.At || W.Sequence<Latest ||
            !std::isfinite(Now) || Now<Last) return Admission::Denied;
        if (Active) return Matches(W) ? Admission::Occupied : Admission::Denied;
        if (W.Sequence==Latest || !Valid(Saved) || !Valid(R,People)) return Admission::Denied;
        std::array<Dog,2> Both{};
        for (int I=0; I<2; ++I)
        {
            Dog& D=Both[I];
            Lane<Probe> Path{R,People,I ? &Both[0].Feet : nullptr,Support,D.Queries};
            D.Bed=FindBed(R,I,Saved.Dogs[I].Favorite,nullptr,Path,D.Feet);
            if (D.Bed==Place::None) return Admission::Held;
            D.Revision=R.Revision;
            D.Age=1.1; // the first sensed event can orient immediately
        }
        Live=Both;
        Last=Now;
        Latest=W.Sequence;
        Active=true;
        return Admission::Entered;
    }

    bool Leave(const Window& W)
    {
        if (!Active || !Matches(W)) return false;
        Suspend();
        return true;
    }

    // Hearth checks this before confirming a new footprint. A new layout
    // elsewhere still invalidates hand contact and the prior route.
    bool CanFurnish(const Room& Proposed) const
    {
        if (!Valid(Proposed,{})) return false;
        if (Active)
            for (const auto& L : Live) if (!Fits(Proposed,L.Feet,L.Feet)) return false;
        return true;
    }

    template<class Probe>
    Update Advance(const Window& W,double Now,const Room& R,std::span<const Visitor> People,Probe&& Support)
    {
        if (!Active || !Matches(W)) return Update::Stale;
        if (Now<=Last || R.Revision<Live[0].Revision) return Update::Stale;
        if (!W.Enabled || !Valid(R,People) || !std::isfinite(Now))
        {
            Suspend();
            return Update::Suspended;
        }
        // Never simulate a backlog or resume an old offer across a gap.
        if (Now-Last>.5)
        {
            Suspend();
            return Update::Suspended;
        }
        // Preflight both before changing either. A chair, removed floor
        // or flooded room must invalidate even a stationary greeting.
        for (auto& L : Live)
        {
            L.Queries=0;
            Lane<Probe> Path{R,People,nullptr,Support,L.Queries};
            if (!Fits(R,L.Feet,L.Feet) || !Path.Supported(L.Feet,L.Feet))
            {
                Suspend();
                return Update::Suspended;
            }
        }
        const double Dt=std::min(.1,Now-Last);
        Last=Now;
        for (int I=0; I<2; ++I)
        {
            auto& L=Live[I];
            auto& D=Saved.Dogs[I];
            const Guid Previous=L.Contact;
            const bool Edited=L.Revision!=R.Revision;
            L.Revision=R.Revision;
            Lane<Probe> Path{R,People,&Live[1-I].Feet,Support,L.Queries};
            const auto S=Sense(I,D,L,People);
            Choose(L,D,S,R.Disturbed,Now,Dt);
            Travel(L,D,R,I,S,Path,Dt);
            Express(L,D,S,Now,Dt);
            Respond(L,D,S,Edited,Previous);
        }
        return Update::Advanced;
    }
};
}
