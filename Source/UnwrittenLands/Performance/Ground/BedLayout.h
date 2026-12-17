#pragma once

// Pure v3 lattice bookkeeping. One temporary byte per coarse vertex.
// Keys use the same 257-wide rows as the original terrain and stitch fan.
#include <cstdint>
#include <span>

namespace Unwritten::Ground
{
struct FSeam
{
    int A,B,C,Slot;
    bool Vertical,Horizontal;

    int Count(int D) const { return 3*(3+(D-1)*(int(Vertical)+int(Horizontal))); }
};

class FBedLayout
{
    enum : std::uint8_t { Patch=1, West=2, South=4, East=8, North=16, Corner=32 };
    static constexpr int Width=257;
    std::span<std::uint8_t> Marks;
    int Cells=0;
    bool Valid=false;
public:
    static constexpr int Size=Width*Width;
    int Nodes=0, Shared=0, Fans=0, Indices=0;

    // Caller supplies a fresh zeroed buffer for each walk. The buffer
    // remains owned by the game thread until all slots have been filled.
    explicit FBedLayout(std::span<std::uint8_t> Zeroed)
        : Marks(Zeroed),Valid(Zeroed.size()==Size) {}

    void Include(int X,int Y)
    {
        if (!Valid) return;
        // Boundary cells require special treatment of nonexistent neighbours.
        // Leave those and unsupported extents to the existing algorithm.
        if (X<=-128 || X>=127 || Y<=-128 || Y>=127) { Valid=false; return; }
        const int K=(Y+128)*Width+X+128;
        if (Marks[K]&Patch) return;
        ++Cells;
        Marks[K]|=Patch|Corner;
        Marks[K+1]|=Corner|West;
        Marks[K+Width]|=Corner|South;
        Marks[K+Width+1]|=Corner;
        Marks[K-1]|=East;
        Marks[K-Width]|=North;
    }

    bool Finish(int D)
    {
        if (!Valid || !Cells || D<8 || D>32) return false;
        int Boundary=0,Corners=0;
        Fans=0;
        for (const std::uint8_t M : Marks)
        {
            if (!M) continue;
            Corners+=bool(M&Corner);
            if (M&Patch) continue;
            Fans+=bool(M&(West|South))+bool(M&(East|North));
            Boundary+=bool(M&West)+bool(M&South)+bool(M&East)+bool(M&North);
        }
        // One vertex per distinct corner, D-1 inside each unique edge,
        // (D-1)^2 inside each patch. A shared edge is visited twice.
        const int Edges=(4*Cells+Boundary)/2;
        Shared=Corners+Edges*(D-1);
        Nodes=Shared+Cells*(D-1)*(D-1);
        // One coarse triangle becomes 3 + (D-1) per split edge triangles.
        Indices=6*(256*256+Cells*(D*D-1))+3*(2*Fans+Boundary*(D-1));
        return Nodes<=1048576 && Indices<=8*1048576;
    }

    bool IsPatch(int K) const { return (Marks[K]&Patch)!=0; }
    bool NeedsFan(int K) const { return (Marks[K]&(West|South|East|North))!=0; }

    // Emit both halves in their original order. A corner shared by two
    // split edges uses a single centroid. Resolve its IDs after all patches.
    template<class Output,class Pending>
    void Defer(int K,int D,Output& Out,Pending& Jobs) const
    {
        const auto Half=[&](int A,int B,int C,bool V,bool H)
        {
            if (!V && !H) { Out.Append({A,B,C}); return; }
            const FSeam Work{A,B,C,Out.Num(),V,H};
            Out.AddUninitialized(Work.Count(D));
            Jobs.Add(Work);
        };
        const auto M=Marks[K];
        Half(K,K+Width,K+1,M&West,M&South);
        Half(K+1,K+Width,K+Width+1,M&East,M&North);
    }
};
}
