#pragma once
#include "VisitingMill.h"
#include "UnwrittenLands/Touchstone/Seated.h"

namespace Headway
{
// Only opaque seating and permission state crosses the owner boundary.
// Rebuild on the authority whenever either player or the selection changes,
// before showing, answering and on every read. Visit grants no text rights.
struct SeatedVisitor
{
    const Fellowship::Visit& Session;
    Fellowship::Link From;
    const Fellowship::Grant& Current;

    bool Present(const Touchstone::Sitting& Seat,const Fellowship::Descriptor& Live) const
    {
        return Touchstone::Present(Seat,Session,From,Live,Current,Fellowship::Right::Visit,0);
    }
};

class ReadingAccess
{
    // Borrow for the duration of one synchronous action. Never cache an
    // authorization bit across a withdrawal or a connection change.
    const Touchstone::PageAccess& Page;
    const Fellowship::Descriptor& Island;
    SeatedVisitor Author, Guest;
public:
    ReadingAccess(const Touchstone::PageAccess& Now,const Fellowship::Descriptor& World,
                  SeatedVisitor A,SeatedVisitor B) : Page(Now),Island(World),Author(A),Guest(B) {}

    Touchstone::PageAccess Live() const
    {
        auto Current=Page;
        Current.MayShow=Page.MayShow && Page.Selected.SavedWorld==Island.World &&
            Author.Present(Page.Place.Seats.A,Island);
        Current.MayView=Page.MayView && Guest.Present(Page.Place.Seats.B,Island);
        return Current;
    }
    const Fellowship::Island& Land() const { return Island.Land; }
    bool Matches(const Scope& Who) const
    {
        return AddressOf(Island.Land,Page.Place.Seats.A.Who.Identity).Matches(Who);
    }
};

// Author-local selection. Never serialize this object or pass the Book to
// the host. The opaque snapshot must be fresh for every choice, including
// another line on the same page. Display Preview to the author before Offer.
// This synchronous adapter requires the owner's live Share and authenticated
// PageAccess. Without them leave shared reading disabled.
class SharedLine
{
    Touchstone::SharedPage& Share;
    Touchstone::Id PreviousSnapshot{};
    Fellowship::Island Land;
    Scope Owner;
    Print Photo;
    size_t Index{};
    std::string Words;
    Touchstone::Neighbours Pair;
    Touchstone::Spread Selected;
    Touchstone::Id Rights{}, Ticket{};

    bool Current(const Reader& Local,const Book& Journal,const ReadingAccess& Check) const
    {
        const auto& Live=Check.Live();
        if (!Rights || !Local.Allows(Owner) || Journal.Owner()!=Owner ||
            Journal.Revision()!=Selected.Revision || !Live.Allowed() || Land!=Check.Land() ||
            Live.Selected!=Selected || Live.Rights!=Rights || Live.Place.Seats!=Pair) return false;
        const auto* Page=Journal.Find(Photo.PhotoId);
        return Page && Page->Original==Photo && Index<Page->Lines.size() && Page->Lines[Index]==Words;
    }

public:
    explicit SharedLine(Touchstone::SharedPage& Channel) : Share(Channel) {}
    ~SharedLine() { Withdraw(); }
    SharedLine(const SharedLine&)=delete;
    SharedLine& operator=(const SharedLine&)=delete;

    // Cancelling or withdrawing consumes the choice. A new one needs a
    // new snapshot, a new invitation and another affirmative answer.
    void Withdraw()
    {
        if (Ticket) Share.Leave(Pair.A.Who,Ticket);
        Ticket=Rights=0;
        Owner={};
        Photo={};
        Words.clear();
        Pair={};
        Selected={};
    }

    std::string Preview(const Reader& Local,const Book& Journal,const std::string& Id,size_t Line,
                        const ReadingAccess& Check)
    {
        // The author's choice ends the last view, even on failure. Touchstone
        // alone decides expiry. A pending and an expired view both return zero.
        Withdraw();
        const auto& Live=Check.Live();
        const auto& Choice=Live.Selected;
        if (!Live.Allowed() || !Local.Allows(Journal.Owner()) || !Check.Matches(Journal.Owner()) ||
            Choice.Revision!=Journal.Revision() || !Choice.SavedWorld || Choice.Snapshot==PreviousSnapshot ||
            Choice.ContentRevision || Choice.Item || Choice.History) return {};
        const auto* Page=Journal.Find(Id);
        if (!Page || Line>=Page->Lines.size()) return {};
        PreviousSnapshot=Choice.Snapshot;
        Land=Check.Land();
        Owner=Journal.Owner();
        Photo=Page->Original;
        Index=Line;
        Words=Page->Lines[Line];
        Pair=Live.Place.Seats;
        Selected=Choice;
        Rights=Live.Rights;
        return Words;
    }

    bool Offer(const Reader& Local,const Book& Journal,
               const ReadingAccess& Check,Touchstone::Id Request,Touchstone::Id Now)
    {
        if (Ticket || !Rights) return false;
        if (!Current(Local,Journal,Check) || !Share.Show(Pair.A.Who,Check.Live(),Request,Now))
        {
            Withdraw();
            return false;
        }
        Ticket=Request;
        return true;
    }

    bool Answer(Touchstone::Reply Reply,bool Accept,const ReadingAccess& Check,Touchstone::Id Now)
    {
        if (!Ticket || Reply!=Touchstone::Reply{Touchstone::Activity::Page,Ticket,Pair.B.Who,Pair.A.Who})
            return false;
        const bool Joined=Share.Answer(Reply,Accept,Check.Live(),Now);
        if (!Accept) Withdraw();
        return Joined;
    }

    // Supply only the requested text for this single draw. Empty means the
    // recipient must clear the view immediately, including during invitation.
    std::string View(const Reader& Local,const Book& Journal,
                     Touchstone::Peer Recipient,Touchstone::Id Request,
                     const ReadingAccess& Check,Touchstone::Id Now)
    {
        if (!Ticket || Ticket!=Request || Recipient!=Pair.B.Who) return {};
        if (!Current(Local,Journal,Check))
        {
            Withdraw();
            return {};
        }
        if (Share.View(Recipient,Ticket,Check.Live(),Now)!=Selected.Snapshot) return {};
        return Words;
    }
};
}
