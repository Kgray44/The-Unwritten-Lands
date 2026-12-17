#include "../Source/UnwrittenLands/UI/WayfinderTail.h"
#include <cassert>
#include <cstdio>

using namespace Unwritten::Observatory;

int main()
{
    FFrameWindow Window;
    FWayfinderTail Tail;
    // Identical mean and low. The shape of the stalls is different.
    const double Fast=(512000./86.-6000./13.)/506.;
    for (int Stalls : {1,6})
    {
        assert(Window.Start(EClock::EngineEndFrame,1000./60.));
        Tail.Read(Window);
        assert(!Tail.Count);
        for (int I=0; I<512; ++I)
        {
            FInterval Frame;
            Frame.Milliseconds=I<Stalls ? (6000./13.-(6-Stalls)*Fast)/Stalls : Fast;
            assert(Window.Push(Frame));
        }
        Tail.Read(Window);
        const auto S=Window.Snapshot();
        assert(Tail.Count==6 && Tail.Retained==512 && S.Over50==std::size_t(Stalls));
        assert(std::abs(Tail.Mean-86.)<1.e-8 && std::abs(Tail.Low-13.)<1.e-8);
        assert((S.P99Ms>50.)==(Stalls==6));
        for (int I=0; I<6; ++I) assert(Tail.Frames[I].Id==std::uint64_t(I+1));
        std::printf("mean=%.1f low=%.1f over50=%zu p99_ms=%.2f max_ms=%.2f\n",
                    Tail.Mean,Tail.Low,S.Over50,S.P99Ms,S.MaximumMs);
        FInterval Menu;
        Menu.Milliseconds=125.;
        Menu.Markers=std::uint32_t(EMarker::Menu);
        assert(Window.Push(Menu));
        Window.Stop();
        Tail.Read(Window);
        assert(Tail.Frames[0].Id==513 && Tail.Frames[0].Markers==Menu.Markers);
        assert(Tail.Frames[1].Id==2);
    }
    assert(Window.Start(EClock::EngineEndFrame,16.));
    FInterval Picture;
    Picture.Milliseconds=5.;
    Picture.Markers=std::uint32_t(EMarker::Photograph);
    assert(Window.Push(Picture));
    Tail.Read(Window);
    assert(Tail.Count==1 && Tail.Photo && Tail.Frames[0].Id==1);
    assert(!Window.Push(FInterval{}));
    Tail.Read(Window);
    assert(!Tail.Count);
}
