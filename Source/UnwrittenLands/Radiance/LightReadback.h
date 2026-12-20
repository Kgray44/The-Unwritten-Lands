#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Readback.h"
#include "Math/Float16Color.h"
#include "SceneManagement.h"

namespace Radiance
{
// Before post, at primary resolution. Retain the raw RGB half words so the
// offline check can catch non-finite values and half-range limits exactly.
struct FLightRead
{
    FRHIGPUTextureReadback Left{TEXT("RadianceLeft")};
    FRHIGPUTextureReadback Right{TEXT("RadianceRight")};
    uint64 Frame;
    uint32 Key;
    float Pre;
    FIntPoint A, B;
    FVector Eye;
    FRotator Aim;

    static bool ReadTile(FRHIGPUTextureReadback& Read, FString& Out)
    {
        int32 Pitch=0, Height=0;
        const auto* Data = static_cast<const FFloat16Color*>(Read.Lock(Pitch,&Height));
        if (!Data) return false;
        const bool Valid = Pitch >= 5 && Height >= 5;
        if (Valid)
        {
            Out.Reserve(300);
            for (int32 Y=0; Y<5; ++Y)
            for (int32 X=0; X<5; ++X)
            {
                const auto& C = Data[Y*Pitch+X];
                Out.Appendf(TEXT("%04x%04x%04x"),uint32(C.R.Encoded),uint32(C.G.Encoded),uint32(C.B.Encoded));
            }
        }
        Read.Unlock();
        return Valid;
    }

    void Report()
    {
        FString L, R;
        if (!ReadTile(Left,L) || !ReadTile(Right,R))
        {
            UE_LOG(LogTemp,Warning,TEXT("RAD_LIGHT_DROP f=%llu key=%u reason=map"),Frame,Key);
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("RAD_LIGHT f=%llu key=%u pre=%.9g eye=%.4f,%.4f,%.4f aim=%.5f,%.5f,%.5f a=%d,%d b=%d,%d rgbA=%s rgbB=%s"),
            Frame,Key,Pre,Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,A.X,A.Y,B.X,B.Y,*L,*R);
    }
};

struct FLightQueue
{
    TArray<TUniquePtr<FLightRead>> Pending;

    void Drain(uint64 Now)
    {
        for (int32 I=Pending.Num()-1; I>=0; --I)
        {
            auto& Item = *Pending[I];
            if (Item.Frame >= Now || !Item.Left.IsReady() || !Item.Right.IsReady()) continue;
            Item.Report();
            Pending.RemoveAtSwap(I);
        }
    }

    void Queue(FRDGBuilder& Graph, const FSceneView& View, const FIntRect& Rect, bool bWetSites, bool bWireSites)
    {
        const uint64 Frame = View.Family->FrameCounter;
        const uint32 Key = View.GetViewKey();
        const auto Drop = [Frame,Key](const TCHAR* Why)
        {
            UE_LOG(LogTemp,Warning,TEXT("RAD_LIGHT_DROP f=%llu key=%u reason=%s"),Frame,Key,Why);
        };
        if (!Key || !View.State || View.GetFeatureLevel() < ERHIFeatureLevel::SM5 ||
            View.StereoPass != EStereoscopicPass::eSSP_FULL || !View.ViewMatrices.IsPerspectiveProjection() ||
            Rect.Width()<128 || Rect.Height()<72 || Rect.Min.X<0 || Rect.Min.Y<0)
            return Drop(TEXT("view"));
        // RQ03 points are calibrated only for the fixed 720p three-lamp board.
        if (bWireSites && (bWetSites || Rect.Min!=FIntPoint::ZeroValue || Rect.Size()!=FIntPoint(1280,720)))
            return Drop(TEXT("board"));
        if (Pending.Num()>=8) return Drop(TEXT("capacity"));
        const float Pre=View.State->GetPreExposure();
        if (!FMath::IsFinite(Pre) || Pre<=0) return Drop(TEXT("exposure"));
        const auto* Textures = UE::FXRenderingUtils::GetOrCreateSceneTextureUniformBuffer(
            Graph,MakeStridedView(sizeof(FSceneView),&View,1),View.GetFeatureLevel(),ESceneTextureSetupMode::SceneColor);
        FRDGTextureRef Color = Textures ? (*Textures)->SceneColorTexture : nullptr;
        if (!Color || !Color->HasBeenProduced() || Color->Desc.NumSamples!=1 ||
            Color->Desc.Dimension!=ETextureDimension::Texture2D || Color->Desc.Extent.X<Rect.Max.X ||
            Color->Desc.Extent.Y<Rect.Max.Y || Color->Desc.Format!=PF_FloatRGBA)
            return Drop(TEXT("texture"));

        // Pixel centres in the V4 hold-19 boxes or hold-21 wet control. They identify screen
        // regions only. A new camera or moving occluder changes their content.
        const auto Centre = [&](int32 X,int32 Y)
        {
            return Rect.Min + FIntPoint((2*X+1)*Rect.Width()/2560,(2*Y+1)*Rect.Height()/1440);
        };
        const auto Tile = [](FIntPoint P) { return FResolveRect(P.X-2,P.Y-2,P.X+3,P.Y+3); };
        auto& Item = *Pending.Add_GetRef(MakeUnique<FLightRead>());
        Item.Frame=Frame;
        Item.Key=Key;
        Item.Pre=Pre;
        Item.Eye=View.ViewLocation;
        Item.Aim=View.ViewRotation;
        // Wire 18 is near vertical, 20 near horizontal. Keep the same two
        // screen locations while both wires are absent following deletion.
        Item.A=bWireSites ? FIntPoint(768,365) : (bWetSites ? Centre(1049,119) : Centre(77,340));
        Item.B=bWireSites ? FIntPoint(787,247) : (bWetSites ? Centre(1076,167) : Centre(747,342));
        AddEnqueueCopyPass(Graph,&Item.Left,Color,Tile(Item.A));
        AddEnqueueCopyPass(Graph,&Item.Right,Color,Tile(Item.B));
    }
};
}
#endif
