#pragma once

#include <cstdint>

namespace Hearth
{
// Use authenticated profile identities at the Touchstone/Keepsake join.
// The host resolves the selected snapshot to an exact edition. Ask the
// same owners before requesting a frame and again on asynchronous return.
// Only a sanitized view may leave the host. An empty view clears the mount.
template<class Channel,class Peer,class Page,class Edition,class Reading,class Permission,
         class Memory,class Flower,class Custody,class Frame>
auto GuestPage(Channel& Shared,Peer Visitor,const Page& Live,std::uint64_t Now,
               std::uint64_t Snapshot,const Edition& E,const Reading& Reader,const Permission& Access,
               const Memory& M,const Flower& Original,const Custody& Items,std::uint64_t Mill,const Frame& Loaded)
{
    // ADL resolves Touchstone::Audience and Keepsake::Project only in
    // a build with both owners. No independent grant or persistence.
    const auto Rights=Audience(Shared,Visitor,E,Snapshot,Live,Now,Access);
    return Project(E,Reader,Rights,M,Original,Items,Mill,Loaded);
}
}
