#pragma once

#include <cstdint>

namespace Hearth
{
// Translate transient Touchstone handles via the live Fellowship session.
// A world incarnation or connection ID is not a persistent book ID.
struct AudienceLink
{
    std::uint64_t Incarnation{},World{},Host{},Author{},Visitor{},Profile{},Connection{},Session{};
};

// Host-side rendezvous for one selected print. The caller must resolve
// the recipient from the live connection and obtain a fresh authorized
// edition from the document owner, including the mapping of Snapshot to
// that exact edition. No raw book, invitation or image ID in the result.
// Call again at asynchronous completion. An empty result clears the mount.
template<class Channel,class Peer,class Page,class Edition,class Reading,class Permission,
         class Memory,class Flower,class Custody,class Frame>
auto GuestPage(Channel& Shared,Peer Visitor,std::uint64_t Ticket,const Page& Live,std::uint64_t Now,
               const AudienceLink& Map,std::uint64_t Snapshot,const Edition& E,const Reading& Reader,const Permission& Access,
               const Memory& M,const Flower& Original,const Custody& Items,std::uint64_t Mill,const Frame& Loaded)
{
    // ADL resolves Keepsake::Project for the admitted document types.
    using Mount=decltype(Project(E,Reader,Access,M,Original,Items,Mill,Loaded));
    const auto Visible=Shared.View(Visitor,Ticket,Live,Now);
    if (!Visible || Visible!=Snapshot || Visitor.Identity!=Map.Visitor ||
        Visitor.Connection!=Map.Connection || Reader.Profile!=Map.Profile || Reader.Session!=Map.Session ||
        Live.Place.Seats.A.World!=Map.Incarnation || Live.Place.Seats.A.Who.Identity!=Map.Host ||
        E.For.Book.Owner!=Map.Author || Map.Author==Map.Profile || E.For.Book.World!=Map.World ||
        E.For.Book.Album!=Live.Selected.Book || E.For.Page!=Live.Selected.Page ||
        E.For.Layout!=Live.Selected.Revision)
        return Mount{};
    return Project(E,Reader,Access,M,Original,Items,Mill,Loaded);
}
}
