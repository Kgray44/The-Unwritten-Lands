#pragma once

#include "TileClock.h"
#include "../Meadow/TileBudget.h"
#include <array>

namespace Unwritten::Perception
{
// One game-thread UpdateMeadow call. Only the optional editor trial uses this
// object. Store scalar observations, never TArray storage or component handles.
struct FTurnWork final
{
    struct FAddition
    {
        unsigned Key, Count, Capacity, Proof;
        std::uint64_t Bytes;
        double PlacementUs;
        std::uint64_t InstanceBytes;
    };
    std::array<FAddition,Meadow::MaxAdds> Additions;
    // Populated only during native proof. Never compare proof runs for speed.
    struct FPlacement
    {
        unsigned Candidates{}, Habitat{}, Fits{}, Seats{}, BedChecks{};
        double FitSeconds{}, SeatSeconds{};
    };
    std::array<FPlacement,Meadow::MaxAdds> Cold{};
    std::array<unsigned,Meadow::MaxResident> Departures;
    FTileClock Clock;
    std::uint64_t Frame{};
    unsigned Added{}, Removed{};
    bool Valid{true};
    double Start{}, Mark{};

    static unsigned Key(int X, int Y)
    {
        if (X < -50 || Y < -50 || X > 50 || Y > 50) return 0;
        return unsigned(1+(X+50)*101+(Y+50));
    }
    void Begin(std::uint64_t InFrame, double Now)
    {
        Valid=Valid && !Frame && InFrame>0;
        Frame=InFrame;
        Start=Now;
        Clock.Begin(Frame,Now);
    }
    void Removing(int X, int Y, double Now)
    {
        const auto Id=Key(X,Y);
        if (!Id || Removed>=Departures.size()) { Valid=false; return; }
        Departures[Removed++]=Id;
        Clock.Removing(Now);
    }
    void Generating(double Now)
    {
        Clock.Generating(Now);
        Mark=Now;
    }
    void Placed(double Now, int X, int Y, unsigned InstanceCount, unsigned Capacity,
                std::uint64_t Bytes, unsigned Stride)
    {
        Clock.Placed(Now,InstanceCount);
        const auto Id=Key(X,Y);
        if (!Id || Added>=Additions.size() || InstanceCount>1440 || Capacity<144 ||
            Capacity<InstanceCount || Capacity>4096 || !Stride || Stride>256 ||
            Bytes!=std::uint64_t(Capacity)*Stride) { Valid=false; return; }
        Additions[Added++]={Id,InstanceCount,Capacity,0,Bytes,(Now-Mark)*1.e6,0};
    }
    void Submitted(double Now, unsigned InstanceCount, std::uint64_t Bytes, unsigned Stride)
    {
        Clock.Submitted(Now);
        if (!Added || !InstanceCount || Additions[Added-1].Count!=InstanceCount || !Stride || Stride>256 ||
            Bytes<std::uint64_t(InstanceCount)*Stride || Bytes%Stride || Bytes>4096u*Stride)
        {
            Valid=false;
            return;
        }
        Additions[Added-1].InstanceBytes=Bytes;
    }
    const FTileStages* Finish(double Now)
    {
        Clock.End(Now);
        const auto* S=Clock.Read(Frame);
        if (!S || !Valid || Added!=S->Generated || Removed!=S->Removed) return nullptr;
        for (unsigned I=0; I<Added; ++I)
            if (Additions[I].Count && !Additions[I].InstanceBytes) return nullptr;
        return S;
    }
};
}
