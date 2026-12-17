#pragma once

#include "SeedStage.h"
#include <algorithm>
#include <memory>

namespace Unwritten::Meadow
{
// Game-thread owner per island. The worker never holds this object or a
// pointer into it. Membership in this cache does not imply tile residency.
class FSeedCache
{
public:
    static constexpr int MaxEntries = 160;
    enum class ELookup { Rejected, Hit, Miss };
    enum class ECapacity { Small, Dense };

    explicit FSeedCache(int Entries, ECapacity Capacity = ECapacity::Small)
        : Limit(std::clamp(Entries, 0, MaxEntries)),
          PageLimit(Limit ? (std::max)(PagesPerTile, Limit * (Capacity == ECapacity::Dense ? 10 : 5)) : 0),
          Pool(PageLimit ? new FPage[PageLimit] : nullptr)
    {}

    FSeedCache(const FSeedCache&) = delete;
    FSeedCache& operator=(const FSeedCache&) = delete;

    // Invalidate before teardown even when the next Build might fail.
    // Keep the high water mark so a late completion cannot resurrect data.
    void Invalidate()
    {
        Active = false;
        Pending.reset();
        Used = 0;
        Free = PageLimit;
        Head = Free ? 0 : -1;
        for (int I = 0; I < PageLimit; ++I)
            Pool[I].Next = I+1 < PageLimit ? I+1 : -1;
    }

    bool Open(std::uint64_t Epoch)
    {
        if (Epoch <= LastEpoch) return false;
        Invalidate();
        LastEpoch = Epoch;
        LastSerial = 0;
        Active = true;
        return true;
    }

    // One nonblocking miss in flight in this experiment. The owner rechecks
    // interest and readiness before Begin and again at completion. A hit
    // returns a private copy, rebound to an unused serial for this request.
    ELookup Begin(FSeedRequest Key, FSeedBatch& Out)
    {
        if (!Active || Pending || Key.Epoch != LastEpoch || !Key.Supported()
            || Key.Serial <= LastSerial) return ELookup::Rejected;
        LastSerial = Key.Serial;
        for (int I = 0; I < Used; ++I)
        {
            auto& Entry = Slots[I];
            auto Match = Entry.Key;
            Match.Serial = Key.Serial;
            if (Match != Key) continue;
            Entry.Key = Key;
            Out.Request = Key;
            Out.Count = Entry.Count;
            int Offset = 0;
            for (int P = Entry.First; P >= 0; P = Pool[P].Next)
            {
                const int Take = (std::min)(PageSize, Entry.Count-Offset);
                std::copy_n(Pool[P].Data, Take, Out.Plants.begin()+Offset);
                Offset += Take;
            }
            return ELookup::Hit;
        }
        Pending = Key;
        return ELookup::Miss;
    }

    bool Cancel(const FSeedRequest& Key)
    {
        if (!Pending || *Pending != Key) return false;
        Pending.reset();
        return true;
    }

    // Only accept an exact outstanding ticket. Cancel also when worker
    // preparation fails. A valid batch containing zero plants is cacheable.
    bool Complete(const FSeedBatch& Result)
    {
        if (!Active || !Pending || !Result.Matches(*Pending, LastEpoch)) return false;
        Pending.reset();
        if (Result.Count < 0 || Result.Count > SiteCount) return false;
        if (!Limit) return true;
        const int Needed = (Result.Count + PageSize - 1) / PageSize;
        while (Used == Limit || Free < Needed) Evict();
        auto& Entry = Slots[Used++];
        Entry = {Result.Request, Result.Count, -1};
        int* Link = &Entry.First;
        for (int Offset = 0; Offset < Result.Count; Offset += PageSize)
        {
            *Link = Head;
            auto& Page = Pool[Head];
            Head = Page.Next;
            --Free;
            Link = &Page.Next;
            const int Take = (std::min)(PageSize, Result.Count-Offset);
            std::copy_n(Result.Plants.begin()+Offset, Take, Page.Data);
        }
        *Link = -1;
        return true;
    }

    int Count() const { return Used; }
    std::size_t Bytes() const { return sizeof(*this) + sizeof(FPage) * PageLimit; }

private:
    // Five or ten pages per slot on average. Always fit one maximum tile.
    // Pressure can evict multiple older entries. No allocation after setup.
    static constexpr int PageSize = 8;
    static constexpr int PagesPerTile = (SiteCount + PageSize - 1) / PageSize;
    struct FPage { FSeed Data[PageSize]; int Next; };
    struct FEntry { FSeedRequest Key; int Count, First; };
    const int Limit, PageLimit;
    std::unique_ptr<FPage[]> Pool;
    FEntry Slots[MaxEntries]{};
    int Free = 0, Head = -1;
    int Used = 0;
    std::uint64_t LastEpoch = 0, LastSerial = 0;
    std::optional<FSeedRequest> Pending;
    bool Active = false;

    void Evict()
    {
        int Oldest = 0;
        for (int I = 1; I < Used; ++I)
            if (Slots[I].Key.Serial < Slots[Oldest].Key.Serial) Oldest = I;
        for (int P = Slots[Oldest].First; P >= 0;)
        {
            const int Next = Pool[P].Next;
            Pool[P].Next = Head;
            Head = P;
            ++Free;
            P = Next;
        }
        Slots[Oldest] = Slots[--Used];
    }
};
}
