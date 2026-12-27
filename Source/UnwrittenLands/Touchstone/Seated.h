#pragma once

#include "SharedPage.h"
#include "../Character/ExplorerSeat.h"

namespace Touchstone
{
// Borrow a live Fellowship visit. Observation only establishes site access.
// A book disclosure or a shoulder grant still needs its own authorization.
template<class Visit, class Link, class World, class Grant, class Right>
bool Present(const Sitting& Seat, const Visit& Session, Link Source, const World& Live,
             const Grant& Current, Right Observe, Id Site)
{
    return Seat.Valid() && Source.Incarnation == Seat.World && Source.Actor == Seat.Who.Identity &&
        Source.Serial == Seat.Who.Connection && Session.Allows(Source, Live, Current, Observe, Site);
}

// Fallback posture offsets on the existing ExplorerInteraction::FSeat input.
// Apply to a fresh copy each evaluation. Never move anchors, root or camera.
// Only pass the result of Observe for this seat pair. A zero ticket restores
// the independent pose immediately. The rig still solves all contacts.
template<class SeatPose>
void RestingPose(SeatPose& PoseIn, Presentation Accepted, bool Second, double AcrossCm, Id Now, bool Reduced)
{
    if (!Accepted.Ticket || Now < Accepted.Start || !(std::abs(AcrossCm) >= 45. && std::abs(AcrossCm) <= 155.)) return;
    const bool Lead = Second == Accepted.Swap;
    const double Toward = (Second == (AcrossCm > 0.)) ? -1. : 1.;
    const double Age = double(Now - Accepted.Start) / 1000.;
    const double Weight = Reduced ? 1. : ExplorerSeat::Ease((Age - (Lead ? .0 : .37)) / .86);
    switch (Accepted.Variation)
    {
    case Pose::Outlook:
        PoseIn.Lean += Weight * (Lead ? -4. : 2.);
        PoseIn.Turn -= Weight * Toward * (Lead ? 3. : 5.);
        break;
    case Pose::WarmHands:
        PoseIn.Lean += Weight * (Lead ? 8. : -2.);
        PoseIn.Turn += Weight * Toward * (Lead ? 2. : 7.);
        break;
    case Pose::Shoulder:
        PoseIn.Roll += Weight * Toward * (Lead ? 6. : 2.);
        break;
    default: break;
    }
}

enum class ReadingPose { Unavailable, Lap, BoundBook };
// Busy describes OTHER claims. A lap fallback has no two-hand mesh.
// Never start a late animation from somebody else's seat or book.
template<class Cue>
ReadingPose ReadingCue(Cue& Out, const Sitting& Expected, const Sitting& Current, Hand Busy,
                       double Begin, double Turn, bool Reduced)
{
    Out = {};
    if (!Current.Valid() || Current != Expected || Busy >= Hand::Both || !std::isfinite(Begin + Turn) ||
        Begin < 0. || (Turn != -1. && Turn < Begin)) return ReadingPose::Unavailable;
    if (Busy != Hand::None) return ReadingPose::Lap;
    Out.Begin = Begin;
    Out.Turn = Turn;
    Out.FreeLeft = Out.FreeRight = true;
    Out.Reduced = Reduced;
    return ReadingPose::BoundBook;
}

// One authenticated viewer, checked again before displaying any pixels.
// Borrow Keepsake::Permission by value. Leave its own field/print filters
// intact. The recipient gets only Keepsake::Project's sanitized result.
template<class PermissionType, class Edition>
PermissionType Audience(SharedPage& Share, Peer Guest, const Edition& Page, Id Snapshot,
                        const PageAccess& Now, Id Clock, PermissionType Rights)
{
    // Keepsake's session is the share ticket. The authenticated connection
    // generation remains in Peer. Revoke even when the new edition fails the
    // owner's prefilter before it gets as far as SharedPage::View.
    if (Guest != Now.Place.Seats.B.Who) return {};
    Share.Refresh(Now, Clock);
    const auto& Scope = Rights.Scope;
    const auto& Chosen = Now.Selected;
    if (!Rights.Read || Scope != Page.For || !Chosen.SavedWorld || !Chosen.ContentRevision ||
        !Chosen.Item || !Chosen.History || Scope.Subject.Item != Chosen.Item || Scope.Subject.History != Chosen.History ||
        Scope.Book.World != Chosen.SavedWorld || Scope.MemoryRevision != Chosen.ContentRevision ||
        !SeatedView(Share, Guest, Now, Page, Snapshot, Clock)) return {};
    Rights.SeatedTogether = Rights.Accepted = true;
    return Rights;
}
}
