#pragma once
#include <cstdint>
#include <limits>

namespace WayfinderII
{
// Local continuity of the offer actually seen by this player. Only the
// host can issue or execute a quote. Never compare formatted distances.
struct SectionQuote
{
    std::uint64_t Binding=0,Revision=0,Item=0;
    double Metres=0.;
    int Clips=0;

    constexpr bool Valid() const
    {
        return Binding && Item && Clips>=0 && Metres>0. && Metres<=std::numeric_limits<double>::max();
    }
    constexpr bool Matches(const SectionQuote& Live) const
    {
        return Valid() && Binding==Live.Binding && Item==Live.Item && Revision==Live.Revision &&
            Metres==Live.Metres && Clips==Live.Clips;
    }
};
}
