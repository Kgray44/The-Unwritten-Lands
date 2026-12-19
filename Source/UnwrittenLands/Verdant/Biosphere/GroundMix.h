#pragma once
#include "Colonies.h"
#include "Ecology.h"

namespace Verdant::Biosphere::Woodland
{
// Read-only revision 1 summaries for Wildlife and already recorded groves.
// Build from authoritative post-edit acceptances. Never read HISM buffers,
// palette substitutions, camera cells or the current display distance.
class GroundMix
{
    static constexpr int Half=43,Side=86;
    static constexpr unsigned FloorSlots=144*144*8;
    static constexpr unsigned Span=2*Wildwood::Limit;
    static constexpr unsigned ParentSlots=Span*Span*16;
    static constexpr unsigned BankSlots=512*8;
    std::vector<HerbMix> Cells;
    std::vector<std::uint64_t> Seen;
    std::uint64_t Token{},Snapshot{};
    unsigned Seed{},Digest{},Producer{};
    std::size_t Expected{},Total{};
    bool Failed=false,Ready=false;
    bool Stop(){Failed=true;return false;}
    static bool InBounds(double x,double y){return x>=-512. && x<512. && y>=-512. && y<512.;}
    static int Cell(double x,double y)
    {
        return (int(std::floor(y/12.))+Half)*Side+int(std::floor(x/12.))+Half;
    }
    bool Add(unsigned index,double x,double y,Mosaic::Herb kind)
    {
        if (!Token || Ready || Failed || Total>=Expected || !InBounds(x,y) ||
            int(kind)<0 || int(kind)>=int(Mosaic::Herb::Count)) return Stop();
        auto& word=Seen[index/64];
        const auto bit=std::uint64_t(1)<<(index%64);
        auto& count=Cells[Cell(x,y)].Counts[int(kind)];
        if ((word&bit) || count==65535u) return Stop();
        word|=bit;
        ++count;
        ++Total;
        return true;
    }
    bool Same(const Canopy& canopy,const World& w,std::uint64_t token) const
    {
        return !Failed && Token && Token==token && w.Digest==Digest && w.Field.Seed==Seed &&
            w.Producer==Producer && canopy.Current(w) && canopy.Snapshot()==Snapshot;
    }
public:
    // The token covers world, rebuild and persistent edits. A complete
    // admission may include zero roots. The count includes hidden groups.
    bool Begin(const Canopy& canopy,const World& w,std::uint64_t token,std::size_t accepted)
    {
        if (!token || Token || Failed || !canopy.Current(w) ||
            accepted>FloorSlots+RegrowthLimit+BankSlots) return Stop();
        Seed=w.Field.Seed;
        Producer=w.Producer;
        Digest=w.Digest;
        Expected=accepted;
        Token=token;
        Snapshot=canopy.Snapshot();
        Cells.resize(Side*Side);
        Seen.resize((FloorSlots+ParentSlots+BankSlots+63)/64);
        return true;
    }
    // Supply the original Kind and K from WoodlandFloor exactly once
    // per accepted plant, including lupines. Never infer food from art.
    bool Root(int i,int j,int ordinal,double x,double y,Mosaic::Herb kind)
    {
        if (i< -72 || i>=72 || j< -72 || j>=72 || ordinal<0 || ordinal>=8) return Stop();
        return Add(unsigned(((j+72)*144+i+72)*8+ordinal),x,y,kind);
    }
    // Supply supplemental grants only after the owner's full contact
    // and persistence checks. Never pass a candidate or visible subset.
    bool Accepted(const Bud& b)
    {
        using H=Mosaic::Herb;
        if (!Token || (b.Id>>32)!=Seed) return Stop();
        unsigned index;
        H kind;
        if (b.Parent)
        {
            if ((b.Parent>>32)!=Seed) return Stop();
            const auto i=unsigned(b.Parent&65535),j=unsigned((b.Parent>>16)&65535);
            if (!i || !j || i>Span || j>Span ||
                (unsigned(b.Id)&~15u)!=(0xb0000000u|((512*j+i)<<4))) return Stop();
            const unsigned k=unsigned(b.Id)&15u;
            index=FloorSlots+((j-1)*Span+i-1)*16+k;
            if (k<6 && b.Code>=401 && b.Code<=410) kind=H::Litter;
            else if ((k==12 || k==13) && b.Code==411) kind=H::Moss;
            else if (k>=14 && b.Code>=412 && b.Code<=414) kind=H::Sapling;
            else if (k>=6 && k<12 && (b.Code==503 || b.Code==504)) kind=H::Fern;
            else if (k>=6 && k<12 && b.Code==518) kind=H::Fescue;
            else return Stop();
        }
        else
        {
            const unsigned k=unsigned(b.Id);
            if ((k&~4095u)!=0xb2000000u || (k&3u)==3u) return Stop();
            index=FloorSlots+ParentSlots+(k&4095u);
            if (b.Code==516) kind=H::Sedge;
            else if (b.Code==503) kind=H::Fern;
            else if (b.Code==518) kind=H::Fescue;
            else return Stop();
        }
        return Add(index,b.X,b.Y,kind);
    }
    bool Finish(const Canopy& canopy,const World& w,std::uint64_t token)
    {
        if (Ready || Total!=Expected || !Same(canopy,w,token)) return Stop();
        Ready=true;
        return true;
    }
    std::optional<HerbMix> At(const Canopy& canopy,const World& w,std::uint64_t token,double x,double y) const
    {
        if (!Ready || !Same(canopy,w,token) || !InBounds(x,y)) return {};
        auto result=Cells[Cell(x,y)];
        result.Revision=1;
        return result;
    }
    std::size_t Bytes() const
    {
        return sizeof(*this)+Cells.capacity()*sizeof(HerbMix)+Seen.capacity()*sizeof(std::uint64_t);
    }
private:
    static constexpr std::size_t RegrowthLimit=Colonies::MaxParents*16;
};
}
