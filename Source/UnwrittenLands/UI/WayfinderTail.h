#pragma once
#include "../Performance/Observatory/FrameWindow.h"

// One-based interval IDs, earliest first on ties. Only read at menu open and stop.
struct FWayfinderTail
{
    struct FSlow { std::uint64_t Id; double Ms; std::uint32_t Markers; };
    static constexpr int Limit=(Unwritten::Observatory::FFrameWindow::Capacity+99)/100;
    FSlow Frames[Limit]{};
    int Count=0, Retained=0;
    double Mean=0., Low=0.;
    bool Photo=false;

    void Read(const Unwritten::Observatory::FFrameWindow& Window)
    {
        Count=0;
        const auto S=Window.Snapshot();
        if (!S.Valid() || S.Clock!=Unwritten::Observatory::EClock::EngineEndFrame) return;
        Retained=int(S.Count);
        Mean=S.MeanHz;
        Low=S.Low1PctHz;
        Photo=S.HasPhotograph;
        const int N=(Retained+99)/100;
        for (int I=0; I<Retained; ++I)
        {
            const auto& F=*Window.At(I);
            int At=0;
            while (At<Count && Frames[At].Ms>=F.Milliseconds) ++At;
            if (At==N) continue;
            if (Count<N) ++Count;
            for (int J=Count-1; J>At; --J) Frames[J]=Frames[J-1];
            Frames[At]={S.Accepted-S.Count+I+1,F.Milliseconds,F.Markers};
        }
    }
};
