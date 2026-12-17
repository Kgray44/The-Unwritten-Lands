#pragma once

// Include the platform DXGI headers before this file. Own the interfaces
// in a serialized worker, with no borrowed RHI device, UObject or world.
#include "BudgetWindow.h"

namespace Unwritten::Memory
{
class FDxgiReader final
{
    IDXGIFactory4* Factory{};
    IDXGIAdapter3* Adapter{};
    const LUID Id;

    void Clear()
    {
        if (Adapter) { Adapter->Release(); Adapter = nullptr; }
        if (Factory) { Factory->Release(); Factory = nullptr; }
    }

    bool Connect()
    {
        if (Adapter && Factory->IsCurrent()) return true;
        Clear();
        if ((!Id.LowPart && !Id.HighPart) ||
            CreateDXGIFactory1(IID_PPV_ARGS(&Factory)) != S_OK || !Factory ||
            Factory->EnumAdapterByLuid(Id, IID_PPV_ARGS(&Adapter)) != S_OK || !Adapter)
        {
            Clear();
            return false;
        }
        DXGI_ADAPTER_DESC1 Desc{};
        if (Adapter->GetDesc1(&Desc) != S_OK || (Desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) ||
            Desc.AdapterLuid.HighPart != Id.HighPart || Desc.AdapterLuid.LowPart != Id.LowPart)
        {
            Clear();
            return false;
        }
        return true;
    }

    FSegment Query(DXGI_MEMORY_SEGMENT_GROUP Group)
    {
        DXGI_QUERY_VIDEO_MEMORY_INFO Info{};
        if (Adapter->QueryVideoMemoryInfo(0, Group, &Info) != S_OK || Info.Budget == 0) return {};
        return {Info.CurrentUsage, Info.Budget};
    }

public:
    explicit FDxgiReader(LUID Selected) : Id(Selected) {}
    FDxgiReader(const FDxgiReader&) = delete;
    FDxgiReader& operator=(const FDxgiReader&) = delete;
    ~FDxgiReader() { Clear(); }

    bool Matches(LUID Other) const
    {
        return Other.HighPart == Id.HighPart && Other.LowPart == Id.LowPart;
    }

    template<class Clock>
    FReply Collect(FRequest Request, Clock Seconds)
    {
        FReply Result{};
        Result.Request = Request;
        Result.Started = Seconds();
        if (Connect())
        {
            Result.Local = Query(DXGI_MEMORY_SEGMENT_GROUP_LOCAL);
            Result.Nonlocal = Query(DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL);
            if (!Result.Local.Valid()) Clear();
        }
        Result.Finished = Seconds();
        return Result;
    }
};
}
