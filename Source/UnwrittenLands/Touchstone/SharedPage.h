#pragma once

#include "Companionship.h"

namespace Touchstone
{
// Only the document owner sees this witness. No journal collection, photo
// path or page bytes enter the interaction. Snapshot is a revocable handle
// to ONE approved rendering, never an index into a remote book.
struct Spread
{
    Id Book{}, Page{}, Revision{}, Snapshot{};
    Id SavedWorld{}, ContentRevision{}, Item{}, History{}; // required for a Keepsake audience
    bool Valid() const { return Book && Page && Revision && Snapshot; }
    bool operator==(const Spread&) const = default;
};

struct PageAccess
{
    Together Place; // A is the reader
    Spread Selected;
    Id Rights{};    // changed by withdrawal, scope changes or replacement
    bool Open{}, Turning{}, MayShow{}, MayView{};
    bool Allowed() const
    {
        return Place.Fits() && Rights && Open && !Turning && MayShow && MayView && Selected.Valid();
    }
};

// Separate from romantic and gesture tickets. One outgoing page per reader.
// All calls are serialized with the owning book on the authority game thread.
// Read View for the authenticated recipient only. Zero erases the viewer's
// cached image immediately. Never broadcast the return value.
class SharedPage
{
    Invitation Ask;
    Neighbours Pair{};
    Spread Page{};
    Id Ticket{}, Rights{}, Offered{}, Checked{};
    bool Joined{};

    void Clear()
    {
        Ask.Clear();
        Pair = {};
        Page = {};
        Ticket = Rights = Offered = 0;
        Joined = false;
    }
public:
    SharedPage() = default;
    SharedPage(const SharedPage&) = delete;
    SharedPage& operator=(const SharedPage&) = delete;

    void Refresh(const PageAccess& Live, Id Now)
    {
        if (!Ticket) return;
        if (!Live.Allowed() || Live.Place.Seats != Pair || Live.Selected != Page || Live.Rights != Rights ||
            Now < Checked || Now - Offered >= 30000 || (!Joined && !Ask.Active(Now)))
        {
            Clear();
            return;
        }
        Checked = Now;
    }

    bool Show(Peer Reader, const PageAccess& Live, Id NewTicket, Id Now)
    {
        if (Ticket && Now >= Checked && (Now - Offered >= 30000 || (!Joined && !Ask.Active(Now)))) Clear();
        if (Ticket || Now < Checked || !Live.Allowed() || Reader != Live.Place.Seats.A.Who ||
            !Ask.Offer(Activity::Page, Live.Place.Seats, NewTicket, Now)) return false;
        Ticket = NewTicket;
        Page = Live.Selected;
        Rights = Live.Rights;
        Pair = Live.Place.Seats;
        Offered = Checked = Now;
        return true;
    }

    bool Answer(Reply R, bool Accept, const PageAccess& Live, Id Now)
    {
        if (!Ask.Matches(R)) return false;
        if (!Accept) { Clear(); return false; }
        Refresh(Live, Now);
        if (!Ask.Matches(R)) return false;
        Ask.Clear();
        Joined = true;
        return true;
    }

    Id View(Peer Recipient, Id Requested, const PageAccess& Live, Id Now)
    {
        if (!Ticket || Requested != Ticket || Recipient != Pair.B.Who) return 0;
        Refresh(Live, Now);
        return Joined ? Page.Snapshot : 0;
    }

    void Leave(Peer Who, Id Requested)
    {
        if (Ticket == Requested && Pair.Includes(Who)) Clear();
    }

    // Called before any turn animation. Only the book owner can advance.
    // Even a cancelled turn never republishes the previously shared page.
    template<class BookOwner>
    bool BeginTurn(Peer Who, BookOwner& Book, const Spread& Seen, Id RequestId)
    {
        if (!RequestId || !Who.Valid() || Who != Book.Reader() || !Seen.Book ||
            Book.Current() != Seen || Book.Turning()) return false;
        if (Ticket && Pair.A.Who == Who && Page.Book == Seen.Book) Clear();
        return Book.BeginTurn(Who, Seen, RequestId);
    }
};
}
