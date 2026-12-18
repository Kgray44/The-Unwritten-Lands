#pragma once
#include "CoreMinimal.h"

#if UE_BUILD_DEVELOPMENT
#include "PerceptionReadout.h"
#include "MeadowBounds.h"
#include "Engine/Canvas.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "UnrealClient.h"

namespace Unwritten::Perception
{
// DrawHUD only. Use the exact view installed on the player's canvas. Do
// not recalculate the camera, sample a detached inspector, or hold pointers.
inline FPerceptionReading ReadCanvas(FPerceptionReadout& Meter, APlayerController* PC,
                                     UCanvas* Canvas, bool Clean)
{
    check(IsInGameThread());
    const uint64 Frame=GFrameCounter;
    if (!Meter.CanSample(Frame,Clean) || !Canvas || !Canvas->SceneView ||
        FScreenshotRequest::IsScreenshotRequested()) return {};
    const double Start=FPlatformTime::Seconds();
    if (!IsValid(PC) || !PC->IsLocalController() || !PC->GetLocalPlayer()) return {};
    UWorld* World=PC->GetWorld();
    if (!World || World->WorldType!=EWorldType::Game || World->GetNetMode()==NM_DedicatedServer)
        return {};
    const auto* Client=World->GetGameViewport();
    const auto* Target=PC->GetViewTarget();
    const FSceneView& View=*Canvas->SceneView;
    const auto* Family=View.Family;
    if (!Client || PC->GetLocalPlayer()->ViewportClient.Get()!=Client || !Client->Viewport ||
        Client->bDisableWorldRendering || !IsValid(Target) || Target!=PC->GetPawn() ||
        !View.ViewActor.IsSet() || View.ViewActor.ActorUniqueId!=Target->GetUniqueID() ||
        !Family || !Family->bIsMainViewFamily || Family->FrameCounter!=Frame ||
        Family->RenderTarget!=Client->Viewport || Family->Views.Num()!=1 || Family->Views[0]!=&View ||
        !Family->EngineShowFlags.Rendering || Family->EngineShowFlags.HitProxies ||
        !View.bIsGameView || View.bCameraCut || View.StereoPass!=EStereoscopicPass::eSSP_FULL ||
        View.bIsSceneCapture || View.bIsReflectionCapture || View.bIsPlanarReflection ||
        View.bIsVirtualTexture || View.CustomRenderPass) return {};

    Observatory::FViewSample Reference{};
    Reference.Frame=Frame;
    Reference.ViewKey=View.GetViewKey();
    Reference.FovDegrees=View.FOV;
    Reference.Layout.OutputX=View.UnscaledViewRect.Width();
    Reference.Layout.OutputY=View.UnscaledViewRect.Height();
    if (!Reference.ViewKey) return {};
    const AIsland* Land=nullptr;
    for (TActorIterator<AIsland> It(World); It; ++It)
    {
        if (Land) return {};
        Land=*It;
    }
    FMeadowRow Row{};
    Row.Frame=Frame;
    Row.ViewKey=Reference.ViewKey;
    if (!CountMeadowBounds(Land,View,Row)) return {};
    Row.Microseconds=(FPlatformTime::Seconds()-Start)*1.e6;
    return Meter.Record(Reference,Row,Frame,Clean);
}
}
#endif
