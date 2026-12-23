#pragma once

#include "FieldSampleSlot.h"
#include "Async/Async.h"
#include "RHIGPUReadback.h"
#include "RenderingThread.h"
#include "Slate/SceneViewport.h"

// Standalone PIE only. No reference to the camera, viewport, world or its
// UObject owners crosses into the queued work. Commands own their resources
// until they return even if the photographer has already lowered the camera.
struct FFieldReadback : TSharedFromThis<FFieldReadback,ESPMode::ThreadSafe>
{
    using Phase=FieldKit::SampleSlot::Phase;
    FieldKit::SampleSlot Slot;
    TUniquePtr<FRHIGPUTextureReadback> Staging;
    TArray<FColor> Pixels;
    EPixelFormat Format=PF_Unknown;
    FIntPoint Size=FIntPoint::ZeroValue;
    int32 Sent=0,Received=0,Checks=0;
    double IssuedAt=0.,MaxLatencyMs=0.,MaxMapMs=0.;
    uint64 StagingBytes=0;

    bool Submit(FViewport& Viewport,FIntPoint Extent,double WorldTime)
    {
        // Only a separately buffered SDR scene has a stable texture on
        // the game thread at OnViewportRendered. Do not read a swapchain.
        const ISlateViewport* Scene=Viewport.AsSceneViewport();
        if (!Scene || !Scene->UseSeparateRenderTarget() || Viewport.GetSceneHDREnabled()) return false;
        const FTextureRHIRef Texture=Viewport.GetRenderTargetTexture();
        if (!Texture || Texture->IsMultisampled()) return false;
        const auto& Desc=Texture->GetDesc();
        if (Desc.Dimension!=ETextureDimension::Texture2D || Desc.Extent!=Extent ||
            Desc.NumMips!=1 || Desc.ArraySize!=1 ||
            (Desc.Format!=PF_B8G8R8A8 && Desc.Format!=PF_A2B10G10R10) ||
            (Sent && (Format!=Desc.Format || Size!=Extent)) || !Slot.Begin(WorldTime)) return false;
        Format=Desc.Format;
        Size=Extent;
        Pixels.SetNumUninitialized(Size.X*Size.Y);
        ++Sent;
        IssuedAt=FPlatformTime::Seconds();
        ENQUEUE_RENDER_COMMAND(FieldCopySample)([Job=AsShared(),Texture](FRHICommandListImmediate& List)
        {
            if (Job->Slot.Status()!=Phase::Busy) return;
            if (!List.GetGPUMask().HasSingleIndex()) { Job->Slot.Reject(); return; }
            if (!Job->Staging)
                Job->Staging=MakeUnique<FRHIGPUTextureReadback>(FName(TEXT("FieldCameraSDR")));
            List.Transition(FRHITransitionInfo(Texture,ERHIAccess::Unknown,ERHIAccess::CopySrc));
            Job->Staging->EnqueueCopy(List,Texture.GetReference());
            List.Transition(FRHITransitionInfo(Texture,ERHIAccess::CopySrc,ERHIAccess::SRVMask));
            Job->Slot.Defer();
        });
        return true;
    }

    // At most one fence check per rendered frame. Never flush or wait.
    void CheckFence()
    {
        if (!Slot.Check()) return;
        ++Checks;
        ENQUEUE_RENDER_COMMAND(FieldFetchSample)([Job=AsShared()](FRHICommandListImmediate&)
        {
            if (Job->Slot.Status()!=Phase::Busy) return;
            auto& Buffer=*Job->Staging;
            if (!Buffer.IsReady()) { Job->Slot.Defer(); return; }
            int32 Pitch=0,Rows=0;
            const double Begin=FPlatformTime::Seconds();
            const void* Mapped=Buffer.Lock(Pitch,&Rows);
            if (!Mapped) { Job->Slot.Reject(); return; }
            const bool Ok=FieldKit::SampleSlot::CopyRows(Mapped,Pitch,Rows,Job->Size.X,Job->Size.Y,
                Job->Pixels.GetData(),int64(Job->Pixels.Num())*4);
            Buffer.Unlock();
            Job->MaxMapMs=FMath::Max(Job->MaxMapMs,1000.*(FPlatformTime::Seconds()-Begin));
            Job->StagingBytes=Buffer.GetGPUSizeBytes();
            if (!Ok) { Job->Slot.Reject(); return; }
            if (Job->Format==PF_B8G8R8A8)
            {
                Job->Slot.Publish();
                return;
            }
            // Same R10G10B10A2 UNorm rounding as the engine screenshot.
            // No staging pointer or GPU access on the worker.
            AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,[Job]
            {
                if (Job->Slot.Status()!=Phase::Busy) return;
                for (auto& Colour : Job->Pixels)
                {
                    uint32 Bits;
                    FMemory::Memcpy(&Bits,&Colour,sizeof Bits);
                    Colour=FColor::MakeRequantizeFrom1010102(Bits&1023,(Bits>>10)&1023,(Bits>>20)&1023,Bits>>30);
                }
                Job->Slot.Publish();
            });
        });
    }

    bool Collect(TArray<FColor>& Output)
    {
        if (!Slot.Take()) return false;
        Swap(Pixels,Output);
        ++Received;
        MaxLatencyMs=FMath::Max(MaxLatencyMs,1000.*(FPlatformTime::Seconds()-IssuedAt));
        return true;
    }
};
