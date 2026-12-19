#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace Verdant::Aesthetica::Litter
{
// Linear RGBA8. Row zero starts at (-512,-512) metres, inclusive.
// The owner supplies the accepted canopy's snapshot for this population.
// Never retain a pointer to the valley, its parents or an unfrozen canopy.
class Grid
{
public:
    static constexpr int Size=513;
    using Texel=std::array<std::uint8_t,4>;
    static_assert(sizeof(Texel)==4);
    enum class Result { Invalid, Partial, Complete };

private:
    std::vector<Texel> Buffer;
    std::uint64_t Token=0;
    std::uint32_t Digest=0,Producer=0;
    int Line=0;
    bool Failed=false;
    Result Invalidate()
    {
        Failed=true;
        return Result::Invalid;
    }

public:
    template<class World,class Forest>
    bool Matches(const World& W,const Forest& Trees,std::uint64_t Occupancy) const
    {
        return !Failed && Token && Token==Occupancy && Digest==W.Digest &&
               Producer==W.Producer && Trees.Current(W) && Trees.Snapshot()==Token;
    }

    // At most one row per call. The caller budgets between rows on the
    // game thread. ADL selects the producer's own Woodland::Channels.
    template<class World,class Forest>
    Result Next(const World& W,const Forest& Trees,std::uint64_t Occupancy)
    {
        if (!Token)
        {
            if (Failed || !Occupancy || !Trees.Current(W) || Trees.Snapshot()!=Occupancy) return Invalidate();
            Token=Occupancy;
            Digest=W.Digest;
            Producer=W.Producer;
            Buffer.reserve(Size*Size);
        }
        if (!Matches(W,Trees,Occupancy)) return Invalidate();
        if (Line==Size) return Result::Complete;
        for (int I=0;I<Size;++I)
        {
            const auto F=Trees.At(W,2.*I-512.,2.*Line-512.);
            if (!F) return Invalidate();
            Buffer.push_back(Channels(*F));
        }
        ++Line;
        return Line==Size ? Result::Complete : Result::Partial;
    }

    int Rows() const {return Line;}
    std::size_t CapacityBytes() const {return sizeof(Texel)*Buffer.capacity();}
    template<class World,class Forest>
    std::span<const Texel> Pixels(const World& W,const Forest& Trees,std::uint64_t Occupancy) const &
    {
        if (Line!=Size || !Matches(W,Trees,Occupancy)) return {};
        return Buffer;
    }
    template<class World,class Forest>
    std::span<const Texel> Pixels(const World&,const Forest&,std::uint64_t) const && =delete;
};
}
