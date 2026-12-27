#pragma once
#include "Reading.h"
#include <string_view>

namespace Keepsake
{
// Private journal adapter. Match all 128 bits of the selected Field Camera
// GUID, never the gallery position or a similarly named file.
inline Capture PhotoId(std::string_view Digits)
{
    if (Digits.size() != 32) return {};
    Capture C;
    for (auto* Word : {&C.A,&C.B,&C.C,&C.D})
    {
        for (int I = 0; I < 8; ++I)
        {
            const char Ch = Digits.front();
            Digits.remove_prefix(1);
            if (Ch >= '0' && Ch <= '9') *Word = *Word * 16 + (Ch - '0');
            else if (Ch >= 'a' && Ch <= 'f') *Word = *Word * 16 + (Ch - 'a' + 10);
            else return {};
        }
    }
    return C;
}

// Headway owns verification against the precise local reader, generation,
// photo ID, digest and selected leaf. Only the opaque identity is linked.
template<class Book, class Reader, class Verified>
inline Capture MatchJournal(const Book& Journal, const Reader& Local, const Verified& Print)
{
    const auto& Key = Print.Original.PhotoId;
    return Journal.Matches(Local,Key,Print) ? PhotoId(Key) : Capture{};
}

// Touchstone owns consent and expiry. The authority supplies the reader's
// exact incarnation and the non-recycled snapshot for the current edition.
template<class Share, class Peer, class Access>
inline bool SeatedView(Share& Page, const Peer& Recipient, const Access& Live,
                       const Edition& E, Id Snapshot, Id Now)
{
    const auto& A = E.For;
    const auto& Seats = Live.Place.Seats;
    const auto& S = Live.Selected;
    const Id Visible = Page.View(Recipient,A.Session,Live,Now);
    return Snapshot && S.Snapshot == Snapshot && S.Book == A.Book.Album && S.Page == A.Page &&
           S.Revision == A.Layout && Live.Rights == A.Epoch && Seats.A.Who.Identity == A.Book.Owner &&
           Seats.B.Who == Recipient && Recipient.Identity == A.Reader &&
           Visible == Snapshot;
}

// Wayfinder stores this fragment with the local profile only. It never
// enters a shared generation. Re-check the selected edition on every read.
struct Ribbon
{
    Bookmark Last{};
    JournalPage Link{};
};
using RibbonRecord = std::array<std::uint8_t,4+9*8+16+1>;
inline RibbonRecord PackRibbon(const Ribbon& R)
{
    const auto& L = R.Link;
    const auto& B = L.Book;
    if (R.Last.Book != B || !R.Last.Page || !L.Page || !L.Revision) return {};
    QM::RecordDetail::Writer<RibbonRecord{}.size()> W;
    W.Put(0x31524b55,4);
    for (Id V : {B.World,B.Owner,B.Album,B.Press,R.Last.Page,L.Page,L.Revision,L.Reference.Item,L.Reference.History})
        W.Put(V);
    for (auto V : {L.Picture.A,L.Picture.B,L.Picture.C,L.Picture.D}) W.Put(V,4);
    W.Put(static_cast<unsigned>(L.Treatment),1);
    return W.Finish();
}

inline bool ReadRibbon(std::span<const std::uint8_t> Data, const Binding& Local, std::span<const Id> Leaves,
                       Ribbon& Out)
{
    if (Data.size() != RibbonRecord{}.size() || !Local.World || !Local.Owner || !Local.Album || !Local.Press)
        return false;
    QM::RecordDetail::Reader R{Data};
    if (R.Get(4) != 0x31524b55) return false;
    const Binding B{R.Get(),R.Get(),R.Get(),R.Get()};
    Ribbon Temp{{B,R.Get()},{B,R.Get(),R.Get(),{R.Get(),R.Get()}}};
    auto& P = Temp.Link;
    for (auto* V : {&P.Picture.A,&P.Picture.B,&P.Picture.C,&P.Picture.D})
        *V = static_cast<std::uint32_t>(R.Get(4));
    P.Treatment = static_cast<PrintKind>(R.Get(1));
    if (!R.Finish() || B != Local || !Reopen(Temp.Last,Local,Leaves) || !Reopen({B,P.Page},Local,Leaves) ||
        !P.Revision || bool(P.Reference.Item) != bool(P.Reference.History) || P.Treatment > PrintKind::Reproduction ||
        (P.Treatment == PrintKind::Reproduction && !P.Picture)) return false;
    Out = Temp;
    return true;
}
}
