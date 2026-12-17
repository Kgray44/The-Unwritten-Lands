#pragma once

#include "SeedStage.h"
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

    explicit FSeedCache(int Entries)
        : Limit(std::clamp(Entries, 0, MaxEntries)),
          Slots(Limit ? new FSeedBatch[Limit] : nullptr)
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
            auto Match = Keys[I];
            Match.Serial = Key.Serial;
            if (Match != Key) continue;
            Keys[I] = Key;
            Out = Slots[I];
            Out.Request = Key;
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
        int Slot = Used;
        if (Used == Limit)
        {
            Slot = 0;
            for (int I = 1; I < Used; ++I)
                if (Keys[I].Serial < Keys[Slot].Serial) Slot = I;
        }
        else ++Used;
        Keys[Slot] = Result.Request;
        Slots[Slot] = Result;
        return true;
    }

    int Count() const { return Used; }
    std::size_t Bytes() const { return sizeof(*this) + sizeof(FSeedBatch) * Limit; }

private:
    // Compact keys stay adjacent during lookups. Promotion moves no plants.
    const int Limit;
    std::unique_ptr<FSeedBatch[]> Slots;
    FSeedRequest Keys[MaxEntries]{};
    int Used = 0;
    std::uint64_t LastEpoch = 0, LastSerial = 0;
    std::optional<FSeedRequest> Pending;
    bool Active = false;
};
}
