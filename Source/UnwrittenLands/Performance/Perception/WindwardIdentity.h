#pragma once
#include <cstdint>

namespace Unwritten::Perception
{
// Only the two reviewed reference worlds. A digest alone is insufficient
// for the bed, nor can this substitute for the build/route evidence.
class FWindwardIdentity
{
    std::int32_t Version{};
public:
    bool Observe(std::int32_t InVersion, std::int32_t Seed, double Radius, double Relief,
                 std::uint32_t Digest)
    {
        if (Seed!=1166 || Radius!=512. || Relief!=84. ||
            (Version && Version!=InVersion) ||
            !((InVersion==5 && Digest==0x84252641u) || (InVersion==7 && Digest==0x84a44bd3u)))
            return false;
        Version=InVersion;
        return true;
    }
    bool Current() const { return Version==7; }
};
}
