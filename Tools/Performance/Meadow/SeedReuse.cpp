// B05 re-entry model. Compare the same captured inputs in admission order.
// This timer deliberately excludes the synthetic surface, copying from the
// game grid, owner/worker dispatch, fitting and actual HISM creation.
#include "MeadowReplay.h"
#include "SeedSurface.h"
#include "../../../Source/UnwrittenLands/Performance/Meadow/SeedCache.h"
#include <bit>
#include <chrono>
#include <cstdio>
#include <string_view>

#ifdef NDEBUG
#error Enable assertions
#endif

namespace
{
using namespace Unwritten::Meadow;
using namespace Unwritten::Meadow::Replay;
using ELookup = FSeedCache::ELookup;

FSeedRequest Request(int X, int Y, std::uint64_t Serial)
{
    return {1,Serial,X,Y,1166,3,512.f,84.f,1.f,false,true};
}

void Contracts()
{
    FSeedCache C(2);
    FSeedBatch Out{}, Batch{Request(0,0,1)};
    auto& K = Batch.Request;
    assert(!C.Open(0) && C.Open(1) && !C.Open(1));
    assert(C.Begin(K,Out) == ELookup::Miss);
    assert(C.Begin(Request(1,0,2),Out) == ELookup::Rejected);
    assert(!C.Cancel(Request(0,0,2)) && C.Cancel(K));
    assert(!C.Complete(Batch) && C.Begin(K,Out) == ELookup::Rejected);
    ++K.Serial;
    assert(C.Begin(K,Out) == ELookup::Miss);
    auto Late = Batch;
    --Late.Request.Serial;
    assert(!C.Complete(Late) && C.Complete(Batch) && !C.Complete(Batch));
    ++K.Serial;
    assert(C.Begin(K,Out) == ELookup::Hit && Out.Matches(K,1) && Out.Count == 0);
    Out.Count = 42;
    ++K.Serial;
    assert(C.Begin(K,Out) == ELookup::Hit && Out.Count == 0);
    K = Request(1,0,5);
    assert(C.Begin(K,Out) == ELookup::Miss && C.Complete(Batch));
    assert(C.Begin(Request(0,0,6),Out) == ELookup::Hit);
    K = Request(2,0,7);
    assert(C.Begin(K,Out) == ELookup::Miss && C.Complete(Batch) && C.Count() == 2);
    assert(C.Begin(Request(0,0,8),Out) == ELookup::Hit);
    K = Request(1,0,9);
    assert(C.Begin(K,Out) == ELookup::Miss);
    Batch.Count = SiteCount+1;
    assert(!C.Complete(Batch));
    Batch.Count = -1;
    ++K.Serial;
    assert(C.Begin(K,Out) == ELookup::Miss && !C.Complete(Batch));
    Batch.Count = 0;
    for (int I = 0; I < 8; ++I)
    {
        auto Changed = Request(0,0,11+I);
        switch (I)
        {
        case 0: Changed.Seed++; break;
        case 1: Changed.Radius++; break;
        case 2: Changed.Relief++; break;
        case 3: Changed.Cover = 2; break;
        case 4: Changed.FollowSlope = true; break;
        case 5: Changed.InspectBed = false; break;
        case 6: Changed.Version = 2; Changed.InspectBed = false; break;
        case 7: Changed.TileY++; break;
        }
        assert(C.Begin(Changed,Out) == ELookup::Miss && C.Cancel(Changed));
    }
    K = Request(3,0,19);
    assert(C.Begin(K,Out) == ELookup::Miss);
    C.Invalidate();
    assert(C.Count() == 0 && !C.Complete(Batch) && !C.Open(1));
    assert(C.Begin(Request(0,0,20),Out) == ELookup::Rejected && C.Open(2));
    K = Request(0,0,0);
    K.Epoch = 2;
    assert(C.Begin(K,Out) == ELookup::Rejected);
    ++K.Serial;
    assert(C.Begin(K,Out) == ELookup::Miss && !C.Complete(Late));
    assert(C.Complete(Batch));
    FSeedCache Other(2);
    assert(Other.Open(2) && Other.Begin(K,Out) == ELookup::Miss);
    FSeedCache Disabled(0);
    assert(Disabled.Open(2) && Disabled.Begin(K,Out)==ELookup::Miss && Disabled.Complete(Batch));
    assert(Disabled.Count()==0 && Disabled.Begin(K,Out)==ELookup::Rejected);
}

void Pressure()
{
    // Force partial pages, multi-entry evictions, full and empty tiles,
    // reuse of previously released storage and many epoch changes.
    for (auto Capacity : {FSeedCache::ECapacity::Small,FSeedCache::ECapacity::Dense})
    for (int Size : {1,2,4,16,FSeedCache::MaxEntries})
    {
        FSeedCache Cache(Size,Capacity);
        assert(Cache.Bytes() <= (Capacity==FSeedCache::ECapacity::Dense ? 1048576 : 530000));
        FSeedBatch Input{}, Output{};
        for (std::uint64_t Epoch=1; Epoch<=3; ++Epoch)
        {
            assert(Cache.Open(Epoch));
            for (int I=0; I<=SiteCount*3; ++I)
            {
                auto Key=Request(I,0,2*I+1);
                Key.Epoch=Epoch;
                assert(Cache.Begin(Key,Output)==ELookup::Miss);
                Input.Request=Key;
                Input.Count=(I*37)%(SiteCount+1);
                for (int J=0; J<Input.Count; ++J)
                    Input.Plants[J].PositionCm={double(I),double(J),double(Epoch)};
                assert(Cache.Complete(Input) && Cache.Count()<=Size);
                ++Key.Serial;
                assert(Cache.Begin(Key,Output)==ELookup::Hit && Output.Matches(Key,Epoch));
                assert(Input.Count==Output.Count);
                for (int J=0; J<Output.Count; ++J) assert(Input.Plants[J]==Output.Plants[J]);
            }
        }
    }
}

struct FInput
{
    FSeedRequest Key;
    FSeedStage Copy;
};

std::vector<FInput> Capture(const FSurface& World, int Range, bool Straight, bool Paced, float Cover)
{
    FMeadow Scene;
    std::vector<FKey> Keys;
    Scene.Admissions = &Keys;
    Scene.Settle({0.,0.,1.,0.},Range,Paced);
    for (int N=0; N<600; ++N)
    {
        const int R=N%120;
        const double X=72.*(Straight ? N : std::min(R,120-R));
        Scene.Update({X,0.,Straight || R<60 ? 1. : -1.,0.},Range,{50.,300.,120.},Paced);
    }
    std::vector<FInput> Inputs;
    Inputs.reserve(Keys.size());
    for (auto [X,Y] : Keys)
    {
        auto K=Request(X,Y,Inputs.size()+1);
        K.Cover=Cover;
        const auto Stage=FSeedStage::Capture(K,World.Grid.size(),
            [&](int Index){return World.Grid.at(Index);},
            [&](double A,double B){return World.BedAt(A,B);});
        assert(Stage);
        Inputs.push_back({K,*Stage});
    }
    return Inputs;
}

struct FRun
{
    std::uint64_t Hash = 0;
    int Hits = 0, Bare = 0, Plants = 0;
    std::size_t Bytes = 0;
    double Milliseconds = 0.;
};

FRun ReplayKeys(const std::vector<FInput>& Inputs, int Size, bool Verify, bool Dense=false)
{
    FRun Run;
    FSeedCache Cache(Size,Dense ? FSeedCache::ECapacity::Dense : FSeedCache::ECapacity::Small);
    Run.Bytes = Size ? Cache.Bytes() : 0;
    assert(Cache.Open(1));
    std::atomic<std::uint64_t> Epoch{1};
    std::atomic<bool> Cancelled{false};
    FSeedBatch Batch{};
    const auto Start=std::chrono::steady_clock::now();
    for (const auto& Item : Inputs)
    {
        const auto Lookup=Size ? Cache.Begin(Item.Key,Batch) : ELookup::Miss;
        assert(Lookup != ELookup::Rejected);
        if (Lookup==ELookup::Miss)
        {
            const auto Computed=Item.Copy.Prepare(Epoch,Cancelled);
            assert(Computed);
            Batch=*Computed;
            if (Size) assert(Cache.Complete(Batch));
        }
        else ++Run.Hits;
        assert(Batch.Matches(Item.Key,1));
        if (Verify)
        {
            const auto Expected=Item.Copy.Prepare(Epoch,Cancelled);
            assert(Expected && Expected->Count==Batch.Count && Cache.Count()<=Size);
            for (int I=0; I<Batch.Count; ++I) assert(Expected->Plants[I]==Batch.Plants[I]);
        }
        Run.Bare+=Batch.Count==0;
        Run.Plants+=Batch.Count;
        for (int I=0; I<Batch.Count; ++I)
        {
            const auto& P=Batch.Plants[I];
            for (double V : {P.PositionCm.X,P.PositionCm.Y,P.PositionCm.Z,P.Normal.X,P.Normal.Y,
                             P.Normal.Z,P.Scale.X,P.Scale.Y,P.Scale.Z,P.YawDegrees})
                Run.Hash=(Run.Hash ^ std::bit_cast<std::uint64_t>(V))*1099511628211ULL;
        }
    }
    Run.Milliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-Start).count();
    return Run;
}

void Compare(const FSurface& World,int Range,bool Straight,bool Paced,bool Time,float Cover=1.f)
{
    const auto Inputs=Capture(World,Range,Straight,Paced,Cover);
    const auto Control=ReplayKeys(Inputs,0,false);
    std::printf("range=%d straight=%d paced=%d cover=%.2f requests=%zu plants=%d bare=%d\n",
                Range,int(Straight),int(Paced),Cover,Inputs.size(),Control.Plants,Control.Bare);
    for (int Size : {16,32,48,64,80,96,112,128,160})
    {
        const auto Trial=ReplayKeys(Inputs,Size,true);
        assert(Trial.Hash==Control.Hash && Trial.Plants==Control.Plants && Trial.Bare==Control.Bare);
        std::printf("slots=%d bytes=%zu hits=%d\n",Size,Trial.Bytes,Trial.Hits);
    }
    for (int Size : {112,160})
    {
        const auto Trial=ReplayKeys(Inputs,Size,true,true);
        assert(Trial.Hash==Control.Hash && Trial.Plants==Control.Plants && Trial.Bare==Control.Bare);
        std::printf("dense=%d bytes=%zu hits=%d\n",Size,Trial.Bytes,Trial.Hits);
    }
    if (!Time || Paced) return;
    for (int I=0; I<8; ++I)
    {
        const int Size=Range==4800 ? 112 : 160;
        const auto First=ReplayKeys(Inputs,I%2 ? Size : 0,false,Cover>1.f);
        const auto Next=ReplayKeys(Inputs,I%2 ? 0 : Size,false,Cover>1.f);
        assert(Control.Hash==First.Hash && Control.Hash==Next.Hash);
        std::printf("pair=%d baseline_ms=%.4f cached_ms=%.4f\n",I+1,
                    I%2 ? Next.Milliseconds : First.Milliseconds,I%2 ? First.Milliseconds : Next.Milliseconds);
    }
}
}

int main(int argc,char** argv)
{
    const bool Time=argc==2 && std::string_view(argv[1])=="--time";
    if (!Time && argc!=1) return 2;
    Contracts();
    Pressure();
    const FSurface World({1166,512.,84.},3);
    for (int Range : {4800,6200})
    {
        Compare(World,Range,false,false,Time);
        Compare(World,Range,false,true,Time);
        Compare(World,Range,true,false,Time);
        Compare(World,Range,false,false,Time,2.35f);
        Compare(World,Range,false,false,Time,4.f);
    }
    std::puts("PASS ticket lifecycle, eviction, invalidation, bounds and ordered plant equality");
}
