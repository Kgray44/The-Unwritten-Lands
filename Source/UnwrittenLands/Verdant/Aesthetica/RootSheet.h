#pragma once
#include "RootCollar.h"
#include <cstddef>

// Borrow only completed V3 CPU patches for the same presentation that
// supplies the ground. No new grid, upload, stamp authority or GPU readback.
namespace Verdant::Aesthetica::RootCollar
{
enum class Transfer : unsigned char {Unavailable,Raw,Retained};
struct Sheet
{
    std::uint64_t Generation{};
    std::uint32_t Checksum{};
    Transfer Mode{};
    bool operator==(const Sheet&) const=default;
    bool Valid() const
    {
        // Zero is a possible checksum. Generation and the explicit mode
        // convey validity. The owner verifies the checksum at publication.
        return Generation && (Mode==Transfer::Raw || Mode==Transfer::Retained);
    }
};

// Attach immutable world, tile and presentation receipts when the patch
// is completed. Resolve(ticket) alone cannot identify these coordinates.
template<class Ticket,class Patch>
struct Borrow
{
    Ticket Key;
    Sheet Binding;
    int X,Y;
    const Patch* Field;
};

struct Axis
{
    int Tile,Index;
    static constexpr std::optional<Axis> Owner(int x)
    {
        if (x< -1024 || x>1024 || x%2!=0) return {};
        const int c=(x+1024)/2,i=std::min(31,c/32);
        return Axis{i-16,c-32*i};
    }
};
static_assert(Axis::Owner(-1024)->Tile==-16 && Axis::Owner(-1024)->Index==0);
static_assert(Axis::Owner(-64)->Tile==-1 && Axis::Owner(-64)->Index==0);
static_assert(Axis::Owner(-2)->Tile==-1 && Axis::Owner(-2)->Index==31);
static_assert(Axis::Owner(0)->Tile==0 && Axis::Owner(0)->Index==0);
static_assert(Axis::Owner(1024)->Tile==15 && Axis::Owner(1024)->Index==32);

// Lookup(xTile,yTile) returns a pointer to Borrow or null. One patch
// type per sampler. No fallback to a halo duplicate or another transfer.
// Keep source, borrows and patches pinned for the entire packing call.
template<class Lookup>
struct SheetReader
{
    Sheet Binding;
    Lookup Find;
    template<class Ticket>
    std::optional<Pixel> operator()(const Ticket& key,std::uint64_t generation,int x,int y) const
    {
        if (!key.Valid() || !Binding.Valid() || Binding.Generation!=generation) return {};
        const auto a=Axis::Owner(x),b=Axis::Owner(y);
        if (!a || !b) return {};
        const auto* p=Find(a->Tile,b->Tile);
        if (!p || p->Key!=key || p->Binding!=Binding || p->X!=a->Tile || p->Y!=b->Tile ||
            !p->Field) return {};
        const auto span=p->Field->Resolve(key);
        if (!span || span->size()!=33u*33u) return {};
        return (*span)[std::size_t(33*b->Index+a->Index)];
    }
};
template<class Lookup> SheetReader(Sheet,Lookup)->SheetReader<Lookup>;
}
