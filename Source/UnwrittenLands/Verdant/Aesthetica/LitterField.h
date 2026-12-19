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

    // Yield within expensive refined rows. Preserve the three-row ceiling
    // and never expose a partial grid. No world or canopy borrow survives
    // the call. ADL selects the producer's own Woodland::Channels.
    template<int Batch=57,class World,class Forest,class Deadline>
    Result Advance(const World& W,const Forest& Trees,std::uint64_t Occupancy,Deadline Expired)
    {
        static_assert(Batch>0 && Size%Batch==0);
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
        for (int Block=0;Block<3*Size/Batch;++Block)
        {
            const int First=int(Buffer.size())-Line*Size;
            const int End=First+Batch<Size ? First+Batch : Size;
            for (int I=First;I<End;++I)
            {
                const auto F=Trees.At(W,2.*I-512.,2.*Line-512.);
                if (!F) return Invalidate();
                Buffer.push_back(Channels(*F));
            }
            if (End==Size && ++Line==Size) return Result::Complete;
            if (Expired()) break;
        }
        return Result::Partial;
    }

    template<class World,class Forest>
    Result Next(const World& W,const Forest& Trees,std::uint64_t Occupancy)
    {
        return Advance<Size>(W,Trees,Occupancy,[]{return true;});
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
