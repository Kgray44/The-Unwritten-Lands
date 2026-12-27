#pragma once

#include <array>
#include <cstdint>

namespace Echoes
{
using Key=std::uint64_t;
using Guid=std::array<std::uint32_t,4>;

// Historical address only. Neither a material prescription nor a grant.
// The rest of Architect::Survey / Continuum::Bay comes from the other owners.
struct BayRef
{
    Key World, Site, SiteVersion, SiteTile, Assembly, Slot, Neighbor;
    Guid Masonry, Left, Right;
    std::uint8_t Socket, OpenSocket;

    constexpr bool Valid() const
    {
        return World && Site && SiteVersion && SiteTile && Assembly && Slot && Neighbor &&
            Slot!=Neighbor && Masonry!=Guid{} && Left!=Guid{} && Right!=Guid{} &&
            Masonry!=Left && Masonry!=Right && Left!=Right &&
            Socket<4 && OpenSocket<4 && Socket!=OpenSocket;
    }

    template<class T>
    constexpr bool Matches(const T& B) const
    {
        return Valid() && World==B.World && Site==B.Site && SiteVersion==B.SiteVersion &&
            SiteTile==B.SiteTile && Assembly==B.Assembly && Slot==B.Slot && Neighbor==B.Neighbor &&
            Masonry==B.Masonry && Left==B.Left && Right==B.Right &&
            Socket==B.Socket && OpenSocket==B.OpenSocket;
    }
    bool operator==(const BayRef&) const = default;
};

// Shared W01 dry fixture only. Real worlds supply their own pinned address.
// Homestead local datum (0,0,500) cm, yaw step 0. Original posts at
// (171,+/-171,500). The other opening at socket 1 remains broken.
inline constexpr BayRef Willowbend{91,500,6,15,501,11,12,{40},{41},{42},0,1};
static_assert(Willowbend.Valid());
}
