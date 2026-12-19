#pragma once

#include "Probe.h"
#include "Containers/StridedView.h"
#include "FXRenderingUtils.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RHIGPUReadback.h"
#include "SceneTexturesConfig.h"
#include "SceneView.h"
#include "ScreenPass.h"

namespace Radiance
{
// UE 5.9 deferred SM5+ only. Two tiny reads per target. Never map before both
// fences signal. Preserve the raw channels so clear pixels cannot become zeroes.
struct FRead
{
    FRHIGPUTextureReadback Motion{TEXT("RadianceMotion")};
    FRHIGPUTextureReadback Depth{TEXT("RadianceDepth")};
    uint64 Frame;
    uint32 Key;
    FName Tag;
    FVector4f Z;
    int32 Channels;

    bool Ready() { return Motion.IsReady() && Depth.IsReady(); }

    void Report()
    {
        int32 PitchV = 0, PitchZ = 0, HeightV = 0, HeightZ = 0;
        const uint16* V = static_cast<const uint16*>(Motion.Lock(PitchV, &HeightV));
        const float* D = static_cast<const float*>(Depth.Lock(PitchZ, &HeightZ));
        if (V && D && PitchV >= 3 && PitchZ >= 3 && HeightV >= 3 && HeightZ >= 3)
        {
            FString Patch;
            for (int32 Y = 0; Y < 3; ++Y)
            for (int32 X = 0; X < 3; ++X)
            {
                const int32 At = Channels*(PitchV*Y+X);
                const double Device = D[PitchZ*Y+X];
                const double Denom = Device*Z.Z-Z.W;
                const double Cm = Device > 0 && Denom > 0 ? Device*Z.X+Z.Y+1./Denom : -1.;
                Patch.Appendf(TEXT("%s%u,%u,%.4f"), X || Y ? TEXT("|") : TEXT(""),
                    uint32(V[At]), uint32(V[At+1]), Cm);
            }
            UE_LOG(LogTemp, Display, TEXT("RAD_GPU f=%llu key=%u tag=%s patch=%s"), Frame, Key, *Tag.ToString(), *Patch);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("RAD_DROP f=%llu key=%u tag=%s reason=map"), Frame, Key, *Tag.ToString());
        }
        if (D) Depth.Unlock();
        if (V) Motion.Unlock();
    }
};

struct FReadQueue
{
    TArray<TUniquePtr<FRead>> Pending;

    void Drain(uint64 Now)
    {
        for (int32 I = Pending.Num()-1; I >= 0; --I)
        {
            FRead& Read = *Pending[I];
            // Never inspect an unscheduled fence from this graph or a sibling view.
            if (Read.Frame >= Now || !Read.Ready()) continue;
            Read.Report();
            Pending.RemoveAtSwap(I);
        }
    }

    void Queue(FRDGBuilder& Graph, const FSceneView& View, const FIntRect& Rect,
               FName Tag, FIntPoint Pixel, FRDGTextureRef Motion, FRDGTextureRef Depth)
    {
        const FIntPoint Start = Pixel-FIntPoint(1,1), End = Pixel+FIntPoint(2,2);
        const auto Fits = [&](FRDGTextureRef T)
        {
            return T && T->HasBeenProduced() && T->Desc.NumSamples == 1 &&
                T->Desc.Dimension == ETextureDimension::Texture2D &&
                T->Desc.Extent.X >= End.X && T->Desc.Extent.Y >= End.Y;
        };
        const uint64 Frame = View.Family->FrameCounter;
        const uint32 Key = View.GetViewKey();
        const TCHAR* Reason = nullptr;
        if (!Rect.Contains(Start) || End.X > Rect.Max.X || End.Y > Rect.Max.Y) Reason = TEXT("edge");
        else if (!Fits(Motion) || !Fits(Depth)) Reason = TEXT("texture");
        else if (Motion->Desc.Format != PF_G16R16 && Motion->Desc.Format != PF_A16B16G16R16) Reason = TEXT("format");
        else if (Pending.Num() >= 8*MaxTracks) Reason = TEXT("capacity");
        if (Reason)
        {
            UE_LOG(LogTemp, Display, TEXT("RAD_DROP f=%llu key=%u tag=%s reason=%s"), Frame, Key, *Tag.ToString(), Reason);
            return;
        }

        FRead& Read = *Pending.Add_GetRef(MakeUnique<FRead>());
        Read.Frame = Frame;
        Read.Key = Key;
        Read.Tag = Tag;
        Read.Z = View.InvDeviceZToWorldZTransform;
        Read.Channels = Motion->Desc.Format == PF_G16R16 ? 2 : 4;
        // Sample depth into an ordinary float texture. Do not copy a subregion
        // of a depth/stencil plane to a staging resource on D3D12.
        const FIntPoint Size(3,3);
        const auto Desc = FRDGTextureDesc::Create2D(Size, PF_R32_FLOAT, FClearValueBinding::None,
            TexCreate_ShaderResource | TexCreate_RenderTargetable);
        FRDGTextureRef Tile = Graph.CreateTexture(Desc, TEXT("Radiance.Depth"));
        AddDrawTexturePass(Graph, View, Depth, Tile, Start, FIntPoint::ZeroValue, Size);
        AddEnqueueCopyPass(Graph, &Read.Depth, Tile);
        AddEnqueueCopyPass(Graph, &Read.Motion, Motion, FResolveRect(Start.X, Start.Y, End.X, End.Y));
    }
};
}
