#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
#include "UnitReadings.h"
#include "ChartCreation.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "MultiGPU.h"
#include "RHICommandList.h"
#include "RHIGlobals.h"

namespace Unwritten::Observatory
{
// Optional Development diagnostic. Does not open a chart file or enable stat
// drawing. Attaching a UE consumer enables the engine's shared hitch detector.
class FUnitObserver final
{
    class FConsumer final : public IPerformanceDataConsumer
    {
    public:
        FUnitReadings Readings;
        void StartCharting() override { Readings = {}; }
        void StopCharting() override { Readings = {}; }

        void ProcessFrame(const FFrameData& Data) override
        {
            check(IsInGameThread());
            Readings.Sample(GFrameCounter, Data.GameThreadTimeSeconds, Data.RenderThreadTimeSeconds,
                            Data.RHIThreadTimeSeconds, Data.GPUTimeSeconds, IsRunningRHIInSeparateThread());
        }

        void Drew() { check(IsInGameThread()); Readings.Draw(GFrameCounter); }
    };

public:
    FUnitObserver() = default;
    FUnitObserver(const FUnitObserver&) = delete;
    FUnitObserver& operator=(const FUnitObserver&) = delete;
    ~FUnitObserver() { Detach(); }

    void Detach()
    {
        if (!Consumer) return;
        check(IsInGameThread());
        if (auto* View = Viewport.Get()) View->OnEndDraw().Remove(DrawHandle);
        if (auto* Owner = Engine.Get()) Owner->RemovePerformanceDataConsumer(Consumer);
        Consumer.Reset();
        DrawHandle.Reset();
        Engine.Reset();
        Viewport.Reset();
        World.Reset();
    }

    // Only called at end frame after explicit opt-in. Do not mutate the engine's
    // consumer list from ProcessFrame, where UE is iterating it.
    void Collect(FInterval& Interval)
    {
        check(IsInGameThread());
        UGameViewportClient* View = GEngine ? GEngine->GameViewport.Get() : nullptr;
        UWorld* CurrentWorld = View ? View->GetWorld() : nullptr;
        if (!CurrentWorld || !View->Viewport || GIsEditor || IsRunningCommandlet() ||
            IsRunningDedicatedServer() || IsEngineExitRequested() || !FApp::CanEverRender() ||
            GUsingNullRHI || GNumExplicitGPUsForRendering != 1)
        {
            Detach();
            return;
        }
        if (Consumer && (Engine.Get() != GEngine || Viewport.Get() != View || World.Get() != CurrentWorld))
            Detach();
        if (!Consumer)
        {
            Engine = GEngine;
            Viewport = View;
            World = CurrentWorld;
            Consumer = MakeShared<FConsumer>();
            DrawHandle = View->OnEndDraw().AddSP(Consumer.ToSharedRef(), &FConsumer::Drew);
            GEngine->AddPerformanceDataConsumer(Consumer);
            return;
        }
        Consumer->Readings.Consume(GFrameCounter, Interval);
    }

private:
    TSharedPtr<FConsumer> Consumer;
    TWeakObjectPtr<UEngine> Engine;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TWeakObjectPtr<UWorld> World;
    FDelegateHandle DrawHandle;
};
}
#endif
