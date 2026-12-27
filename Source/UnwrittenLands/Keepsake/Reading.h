#pragma once
#include "SpringPage.h"

namespace Keepsake
{
// Private Wayfinder journal links. No image path, EXIF, position, thumbnail
// array, media bytes or gallery query ever crosses the audience boundary.
struct Capture
{
    std::uint32_t A{}, B{}, C{}, D{};
    bool operator==(const Capture&) const = default;
    explicit operator bool() const { return A || B || C || D; }
};

enum class PrintKind : std::uint8_t { Photograph, Reproduction };
struct JournalPage
{
    Binding Book{};
    Id Page{}, Revision{};
    QM::ItemRef Reference{}; // the gathered event, not an inventory entry
    Capture Picture{};
    PrintKind Treatment{};
    bool operator==(const JournalPage&) const = default;
};

struct Bookmark
{
    Binding Book{};
    Id Page{};
};

inline Id Reopen(const Bookmark& Marked, const Binding& Book, std::span<const Id> Leaves)
{
    if (Marked.Book != Book || !Marked.Page || Marked.Page == Book.Press ||
        std::count(Leaves.begin(), Leaves.end(), Marked.Page) != 1) return 0;
    return Marked.Page;
}

// Capability lookup results, supplied afresh by Fellowship / Touchstone for
// one authenticated reader. A session ends on exit, travel or seat loss.
// Don't persist grants inside the book, or let the client supply these facts.
struct Audience
{
    Binding Book{};
    Id Reader{}, Session{}, Page{}, Layout{}, MemoryRevision{}, Epoch{};
    QM::ItemRef Subject{};
    bool operator==(const Audience&) const = default;
};
struct Permission
{
    Audience Scope{};
    bool Read{}, SeatedTogether{}, Accepted{};
    Id KnownPlace{}, CreditedActor{};
    Capture PermittedPrint{};
    bool operator==(const Permission&) const = default;
};

struct Reading
{
    Id Profile{}, Session{}, Epoch{};
    bool Open{};
    void Leave() { *this = {}; }
};

enum class Mount : std::uint8_t { Empty, Original, Reference };
enum class Picture : std::uint8_t { Empty, Unavailable, Photograph, Reproduction };

// The sole public text model. Dates are world dates. Place and credit are
// allowlisted render cues, never hidden landmark keys or account names.
struct PageView
{
    bool Open{}, Own{}, KnownMill{}, GathererCredited{};
    Mount Specimen{};
    Picture Print{};
    Id Year{}, Day{};
    Season When{};
    bool operator==(const PageView&) const = default;
};

struct Edition
{
    JournalPage Entry{};
    Audience For{};
    bool operator==(const Edition&) const = default;
};

// Host-private capability for one asynchronous frame. Re-resolve authorization
// on completion and on each subsequent presentation, including cache hits.
struct FrameTicket
{
    Edition Selected{};
    bool operator==(const FrameTicket&) const = default;
};

inline bool CanRead(const Edition& E, const Reading& Reader, const Permission& Access,
                    const Memory& M, const Flower& Gather, const Custody& View)
{
    const auto& A = E.For;
    const auto& P = E.Entry;
    if (!Reader.Open || !Reader.Profile || !Reader.Session || !Reader.Epoch || !Access.Read ||
        Access.Scope != A || A.Reader != Reader.Profile || A.Session != Reader.Session ||
        A.Epoch != Reader.Epoch || A.Book != Gather.Book || P.Book != A.Book ||
        !QM::ValidRef(A.Subject) || A.Subject != Gather.Root ||
        !P.Revision || P.Page != A.Page || P.Revision != A.Layout || M.Revision != A.MemoryRevision ||
        P.Treatment > PrintKind::Reproduction || !Leaf(View,P.Page,A.Book.Press) ||
        (A.Reader != A.Book.Owner && (!Access.SeatedTogether || !Access.Accepted))) return false;
    return M.Origin == Gather && Gather.Book.Owner && Gather.Book.World && Gather.Book.Album &&
           View.Book.World == Gather.Book.World && View.Book.Assembly == Gather.Book.Album;
}

inline FrameTicket RequestFrame(const Edition& E, const Reading& Reader, const Permission& Access,
                                const Memory& M, const Flower& Gather, const Custody& View)
{
    if (!CanRead(E,Reader,Access,M,Gather,View) || !E.Entry.Picture ||
        Access.PermittedPrint != E.Entry.Picture) return {};
    return {E};
}

// Resolve the visible page on the owner, never send Edition, Access, Memory,
// FrameTicket or the private bookmark to a peer. Replacing a view also clears
// its pixels. Mill is the reviewed place key for this route, not a default.
inline PageView Project(const Edition& E, const Reading& Reader, const Permission& Access,
                        const Memory& M, const Flower& Gather, const Custody& View,
                        Id Mill, const FrameTicket& Loaded = {})
{
    if (!CanRead(E,Reader,Access,M,Gather,View)) return {};
    PageView Out;
    Out.Open = true;
    Out.Own = Reader.Profile == E.For.Book.Owner;
    if (E.Entry.Picture)
    {
        const auto Ticket = RequestFrame(E,Reader,Access,M,Gather,View);
        Out.Print = Ticket.Selected == E && Ticket == Loaded ?
            (E.Entry.Treatment == PrintKind::Reproduction ? Picture::Reproduction : Picture::Photograph) :
            Picture::Unavailable;
    }
    const auto Here = Locate(M,Gather,View);
    if (!Here.Event) return Out;
    if (Here.Slot == E.Entry.Page && M.State == Stage::Mounted) Out.Specimen = Mount::Original;
    else if (E.Entry.Reference == Gather.Root) Out.Specimen = Mount::Reference;
    else return Out;
    Out.Year = Gather.First.Year;
    Out.Day = Gather.First.Day;
    Out.When = Gather.First.When;
    Out.KnownMill = Mill && Mill == Gather.First.Place && Access.KnownPlace == Mill;
    Out.GathererCredited = Access.CreditedActor == Gather.Book.Owner;
    return Out;
}
}
