// Standalone test. No world, renderer, private assets or UE process.
#include "../../../Source/UnwrittenLands/Performance/Streaming/ChunkWork.h"
#include "../../../Source/UnwrittenLands/CoastRill.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <vector>

#ifdef NDEBUG
#error These checks require assertions
#endif

namespace
{
using namespace Unwritten::Streaming;
constexpr FRecipe Crossing{1166, 3, 512., 84., 0, 1, true};
constexpr FChunk Centre{0, 0, ELayer::Collision};
constexpr FChunk East{1, 0, ELayer::Collision};
constexpr FChunk Grass{0, 0, ELayer::Vegetation};
constexpr FInterest View{0., 32., 0., 0., 1., 0.};
constexpr FProof Ready{true, true, true, true};

void Lattice(const FRecipe& World)
{
    const Coast::Field Field{World.Seed, World.Radius, World.Relief};
    const double Step = Field.Radius / 128.;
    std::vector<double> Grid(257 * 257, std::numeric_limits<double>::quiet_NaN());
    unsigned Repeated = 0;
    FSharedEdges Shared;
    int Rows = 0;
    const auto Continue = [] { return false; };
    assert(!Shared.Prepare(World, [&] { return ++Rows == 10; }));
    assert(!Shared.At(16, 0) && !Shared.Matches(World));
    assert(Shared.Prepare(World, Continue));
    assert(!Shared.At(-1, 16) && !Shared.At(16, 257) && !Shared.At(0, 0));
    auto Edited = World;
    ++Edited.Assets;
    assert(!Sample({Edited, Centre}, Continue, &Shared));
    int Interior = 0;
    // An odd stride permutes the 256 chunks, simulating unordered completion.
    for (int I = 0; I < 256; ++I)
    {
        const int Slot = (73 * I) % 256;
        const FChunk Key{Slot % 16 - 8, Slot / 16 - 8, ELayer::Terrain};
        const auto Block = Sample({World, Key}, [] { return false; });
        assert(Block);
        const auto Cached = Sample({World, Key}, Continue, &Shared);
        assert(Cached && Cached->HeightCm == Block->HeightCm);
        for (int Y = 0; Y < Block->Width; ++Y)
        for (int X = 0; X < Block->Width; ++X)
        {
            const double Cm = Block->HeightCm[Y * Block->Width + X];
            const int Row = Key.Y * Block->Cells + Y + 128;
            const int Col = Key.X * Block->Cells + X + 128;
            if (!Shared.At(Col, Row)) ++Interior;
            auto& Height = Grid[Row * 257 + Col];
            if (!std::isnan(Height))
            {
                ++Repeated;
                assert(Height == Cm);
            }
            Height = Cm;
        }
    }
    assert(Repeated == 256 * 17 * 17 - 257 * 257);
    assert(FSharedEdges::Samples == 7485 && Interior + FSharedEdges::Samples == 257 * 257);
    assert(!Shared.Prepare(World, [] { return true; }) && !Shared.At(16, 0));
    std::printf("edge_bytes=%zu calls=%d\n", sizeof(Shared), Interior + FSharedEdges::Samples);
    Coast::U32 Full = Coast::Scramble(World.Seed ^ Coast::U32(World.Version));
    auto Tiled = Full;
    for (int Y = -128; Y <= 128; ++Y)
    for (int X = -128; X <= 128; ++X)
    {
        const double Cm = 100. * Coast::TerrainHeight(Field, World.Version, X * Step, Y * Step);
        const double Actual = Grid[(Y + 128) * 257 + X + 128];
        assert(Cm == Actual);
        Full = Coast::Scramble(Full ^ Coast::U32(std::lround(Cm)));
        Tiled = Coast::Scramble(Tiled ^ Coast::U32(std::lround(Actual)));
    }
    assert(Tiled == Full);
    std::printf("version=%d seed=%u repeat_checks=%u digest=%08x\n", World.Version, World.Seed, Repeated, Tiled);

    if (World.Creek)
    {
        const auto Height = [&](int K) { return Grid.at(K); };
        const auto Route = Coast::TraceCreek(Field, World.Version, true, Height);
        Coast::Rill Course;
        Course.Build(Field, Route, Height);
        assert(Course.Count == 152);
        std::printf("crossing path_nodes=%d\n", Course.Count);
    }
}

void PureSampling()
{
    Lattice({31, 1, 256., 10., 0, 1, false});
    Lattice({109, 2, 1024., 150., 0, 1, false});
    Lattice(Crossing);
    int Rows = 0;
    assert(!Sample({Crossing, Centre}, [&] { return ++Rows == 3; }) && Rows == 3);
    assert(!Sample({Crossing, Grass}, [] { return false; }));
    auto Invalid = Crossing;
    Invalid.Version = 4;
    assert(!Sample({Invalid, Centre}, [] { return false; }));
    Invalid = Crossing;
    Invalid.Relief = std::numeric_limits<double>::quiet_NaN();
    assert(!Sample({Invalid, Centre}, [] { return false; }));
    auto Edited = Crossing;
    ++Edited.Overrides;
    assert((FIdentity{Crossing, Centre} != FIdentity{Edited, Centre}));
}

void PriorityAndPressure()
{
    TChunkQueue<4> Queue(1000, 300);
    assert(!Queue.Request(Centre, 10));
    assert(Queue.Begin(Crossing));
    assert(!Queue.Request({8, 0, ELayer::Collision}, 1));
    const auto Left = Queue.Request({-1, 0, ELayer::Terrain}, 300);
    const auto Right = Queue.Request({0, 0, ELayer::Terrain}, 300);
    assert(Left && Right);
    assert(!Queue.Request(Grass, 101)); // retain bytes for physical jobs
    const auto Plant = Queue.Request(Grass, 100);
    assert(Plant && !Queue.Request({1, 1, ELayer::Terrain}, 1));
    assert(!Queue.Request(Centre, (std::numeric_limits<std::size_t>::max)()));
    const auto Ground = Queue.Request(East, 300);
    assert(Ground && Queue.ReservedBytes() == 1000);
    assert(Queue.Take(View) == Ground); // distant collision before near cosmetics
    assert(!Queue.Complete(*Ground, 301));
    assert(Queue.ReservedBytes() == 700);
    assert(Queue.Take(View) == Right);
    assert(Queue.Cancel(*Right) && !Queue.Complete(*Right, 100));
    assert(Queue.Take({0., 32., -32., 0., 1., 0.}) == Left);
    assert(!Queue.Complete(*Left, 0));
    assert(Queue.Cancel(*Plant) && Queue.Count() == 0);
    assert(!Queue.Request(Centre, 0));
    assert(Queue.Request(Centre, 1) && !Queue.Request(Centre, 1));
    Queue.Reset();
    assert(Queue.Count() == 0);
}

void Handoff()
{
    TChunkQueue<3> Queue(300, 50);
    assert(Queue.Begin(Crossing));
    std::uint64_t Clock = 0;
    auto Now = [&] { return Clock; };
    auto Submit = [&](const FTicket&) { Clock += 1700; return true; };
    auto Remove = [&](const FTicket&) { Clock += 350; return true; };
    auto Prepare = [&](FChunk Key)
    {
        auto Ticket = Queue.Request(Key, 100);
        assert(Ticket && Queue.Take(View) == Ticket && Queue.Complete(*Ticket, 100));
        return *Ticket;
    };
    const auto A = Prepare(Centre), B = Prepare(East);
    assert(!Queue.CanEnter(0, 0, 0, 0));
    assert(Queue.Pump(View, {4, 1, 1500}, Now, Submit, Remove) == 1700); // stop after one overrun
    assert(!Queue.Confirm(B, Ready)); // still prepared
    assert(!Queue.CanEnter(0, 0, 0, 0));
    assert(Queue.Confirm(A, Ready) && Queue.Pin(A, true));
    assert(Queue.CanEnter(0, 0, 0, 0) && !Queue.CanEnter(0, 0, 1, 0));
    assert(Queue.CanTraverse(32., 32., 62., 32., 1.));
    assert(!Queue.CanTraverse(32., 32., 63., 32., 1.));
    assert(!Queue.CanTraverse(32., 32., 92., 32., 1.));
    assert(!Queue.CanTraverse(32., 32., 32., 32., -1.));
    assert(!Queue.CanTraverse(32., 32., std::numeric_limits<double>::quiet_NaN(), 32., 1.));
    assert(!Queue.CanTraverse(32., 32., 512., 32., 0.));
    assert(!Queue.CanEnter(-9, 0, 0, 0) && !Queue.CanEnter(1, 1, 0, 0));
    assert(!Queue.Cancel(A));
    assert(Queue.Pump(View, {1, 0, 5000}, Now, Submit, Remove) == 1700);
    assert(!Queue.Confirm(B, {true, true, true, false})); // missing refined creek bed
    assert(!Queue.CanEnter(1, 0, 1, 0));
    assert(Queue.Pump(View, {0, 1, 500}, Now, Submit, Remove) == 350);
    const auto NewB = Prepare(East);
    assert(NewB.Slot == B.Slot && NewB.Serial != B.Serial);
    assert(Queue.Pump(View, {1, 0, 5000}, Now, Submit, Remove) == 1700);
    assert(!Queue.Confirm(B, Ready) && Queue.Confirm(NewB, Ready));
    assert(Queue.CanEnter(0, 0, 1, 0));
    assert(Queue.CanTraverse(32., 32., 92., 32., 1.));
    assert(!Queue.CanTraverse(92., 32., 0., 32., 0.));
    assert(!Queue.CanTraverse(32., 32., 192., 32., 1.));
    assert(Queue.Cancel(NewB) && !Queue.CanEnter(0, 0, 1, 0));

    // Disconnect invalidates admission immediately. Keep old collision while
    // a previous pawn is still pinned, even on a same-recipe restart.
    assert(Queue.Begin(Crossing));
    assert(!Queue.CanEnter(0, 0, 0, 0));
    assert(Queue.Pump(View, {4, 4, 2000}, Now, Submit, Remove) == 350);
    assert(Queue.Count() == 1 && Queue.Pin(A, false));
    assert(Queue.Pump(View, {4, 4, 2000}, Now, Submit, Remove) == 350);
    assert(Queue.Count() == 0 && Queue.ReservedBytes() == 0);
}

void Stale()
{
    TChunkQueue<4> Queue(400, 100);
    assert(Queue.Begin(Crossing));
    const auto A = Queue.Request(Centre, 100);
    const auto B = Queue.Request(East, 100);
    const auto C = Queue.Request(Grass, 100);
    assert(A && B && C && Queue.Take(View) == A);
    assert(Queue.Complete(*A, 100));
    assert(Queue.Take(View) == B);
    assert(Queue.Take(View) == C && Queue.Complete(*C, 100));
    auto Now = [] { return 0u; };
    auto Ok = [](const FTicket&) { return true; };
    auto Fail = [](const FTicket&) { return false; };
    Queue.Pump(View, {1, 0, 1}, Now, Ok, Ok);
    auto Changed = Crossing;
    ++Changed.Assets;
    assert(Queue.Begin(Changed));
    assert(Queue.ReservedBytes() == 300); // cooking, cancelled worker and prepared payload
    assert(!Queue.Confirm(*A, Ready));
    assert(!Queue.CanEnter(0, 0, 0, 0));
    assert(!Queue.Complete(*B, 100) && Queue.ReservedBytes() == 200);
    Queue.Pump(View, {4, 1, 1}, Now, Ok, Fail);
    assert(Queue.Count() == 2); // failed removal keeps the reservation
    Queue.Pump(View, {4, 1, 1}, Now, Ok, Ok);
    assert(Queue.Count() == 1);
    Queue.Pump(View, {4, 1, 1}, Now, Ok, Ok);
    assert(Queue.Count() == 0);

    const auto Cosmetic = Queue.Request({0, 0, ELayer::Terrain}, 100);
    assert(Cosmetic && Queue.Take(View) == Cosmetic && Queue.Complete(*Cosmetic, 100));
    Queue.Pump(View, {1, 0, 1}, Now, Ok, Ok);
    assert(Queue.Confirm(*Cosmetic, {true}));
    assert(!Queue.CanEnter(0, 0, 0, 0)); // visual presence gives no collision rights
}
}

int main()
{
    PureSampling();
    PriorityAndPressure();
    Handoff();
    Stale();
    std::puts("PASS legacy lattice, seam, priority, pressure, cancellation, pooling and collision gates");
}
