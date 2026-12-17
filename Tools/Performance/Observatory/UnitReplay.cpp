// Portable clock tests. No game, renderer, driver, UI or clocks are changed.
#include "../../../Source/UnwrittenLands/Performance/Observatory/UnitReadings.h"
#include <cassert>
#include <cstdio>
#include <limits>

#ifdef NDEBUG
#error Build this test with assertions
#endif

int main()
{
    using namespace Unwritten::Observatory;
    FUnitReadings Feed;
    FInterval Row;
    Row.Milliseconds = 16.;
    auto Sample = [&](unsigned Id) { Feed.Sample(Id, .004, .005, .003, .009, true); };
    Sample(0);
    assert(!Feed.Consume(0, Row));
    Feed.Draw(0);
    Sample(1);
    Feed.Draw(1);
    assert(Feed.Consume(1, Row));
    assert(Row.GameMs == 4. && Row.RenderMs == 5. && Row.RhiMs == 3. && Row.GpuMs == 9.);
    assert(Row.Milliseconds == 16. && !Row.Markers);
    FInterval Empty;
    assert(!Feed.Consume(1, Empty));
    Sample(2);
    assert(!Feed.Consume(3, Empty)); // stale
    Feed.Draw(3);
    Feed.Draw(3);
    Sample(4);
    assert(!Feed.Consume(4, Empty));
    Feed.Draw(4);
    Sample(5);
    Sample(5);
    assert(!Feed.Consume(5, Empty)); // duplicate samples
    Feed.Draw(5);
    Sample(6);
    assert(!Feed.Consume(6, Row)); // never overwrite an external producer
    Feed.Draw(6);
    Feed.Sample(7, .005, 0., .001, -1., false);
    assert(Feed.Consume(7, Empty));
    assert(Empty.GameMs == 5. && !Empty.RenderMs && !Empty.RhiMs && !Empty.GpuMs);
    Feed.Draw(7);
    Feed.Sample(8, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(),
                0., 90000., true);
    FInterval Invalid;
    assert(!Feed.Consume(8, Invalid));
    assert(!Invalid.GameMs && !Invalid.RenderMs && !Invalid.RhiMs && !Invalid.GpuMs);

    FFrameWindow Ring;
    assert(Ring.Start(EClock::EngineEndFrame, 1000./60.));
    Feed = {};
    for (unsigned Id = 0; Id < 600; ++Id)
    {
        Sample(Id);
        if (Id % 3) Feed.Draw(Id);
        FInterval Frame;
        Frame.Milliseconds = Id == 599 ? 65. : 14.;
        assert(Feed.Consume(Id, Frame) == (Id > 0 && (Id - 1) % 3 != 0));
        assert(Ring.Push(Frame));
    }
    Ring.Stop();
    const auto S = Ring.Snapshot();
    assert(S.Valid() && S.Accepted == 600 && S.Count == 512 && S.Over50 == 1);
    assert(S.Game.Samples == 341 && S.Gpu.Samples == 341 && S.Render.Samples == 341 && S.Rhi.Samples == 341);
    assert(!S.RenderedHz() && S.WorstInterval == 600 && S.Worst.GpuMs == 9.);
    std::puts("PASS missing, stale, duplicate, sparse, ring eviction and independent clocks");
}
