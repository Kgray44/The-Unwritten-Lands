#pragma once
#include "CoreMinimal.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "PhotoWindow.h"
#include "../../Camera/FreeGazeCamera.h"
#include "../../Equipment/FieldCamera.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SceneView.h"
#include "UnrealClient.h"

namespace Unwritten::Perception
{
// Unwired, PIE only. Keep one handle per local main view on the game
// thread. Drop it on possession/world/instrument changes and at PIE end.
// Use a fresh source epoch on rebind. Never submit work from this probe.
class FPhotoProbe final
{
    FPhotoWindow Window;
    TWeakObjectPtr<APlayerController> Controller;
    TWeakObjectPtr<UFieldCamera> Kit;
    TWeakObjectPtr<UFreeGazeCamera> Camera;
    TWeakObjectPtr<UWorld> World;
    FDelegateHandle Listener;

    bool Local() const
    {
        auto* PC=Controller.Get();
        auto* Field=Kit.Get();
        return PC && Field && World.IsValid() && PC->GetWorld()==World.Get() &&
            Field->GetWorld()==World.Get() && Field->IsRegistered() &&
            PC->IsLocalController() && PC->GetLocalPlayer() && PC->GetPawn() &&
            PC->GetPawn()==Field->GetOwner() && PC->GetViewTarget()==Field->GetOwner() &&
            Camera.IsValid() && Camera.Get()==UFreeGazeCamera::Find(PC);
    }

    FPhotoAdvice Reject()
    {
        Window.Cancel();
        return {};
    }

    void OnIntent(const FFieldViewIntent& Intent,FPhotoSource Source)
    {
        check(IsInGameThread());
        if (!Local()) { Window.Cancel(); return; }
        Window.Receive(Source,Intent,FPlatformTime::Seconds(),GFrameCounter);
    }

    FPhotoProbe(FPhotoSource Source,APlayerController* PC,UFieldCamera* Field,UFreeGazeCamera* Gaze)
        : Window(Source), Controller(PC), Kit(Field), Camera(Gaze), World(PC->GetWorld()) {}

public:
    FPhotoProbe(const FPhotoProbe&)=delete;
    FPhotoProbe& operator=(const FPhotoProbe&)=delete;
    ~FPhotoProbe()
    {
        check(IsInGameThread());
        if (auto* Field=Kit.Get(); Field && Listener.IsValid()) Field->OnFieldViewIntent.Remove(Listener);
    }

    static TSharedPtr<FPhotoProbe> Attach(FPhotoSource Source,APlayerController* PC,UFieldCamera* Field)
    {
        check(IsInGameThread());
        const auto* Args=FCommandLine::Get();
        if (!Source.Key || !Source.Epoch || !IsValid(PC) || !IsValid(Field) ||
            !FParse::Param(Args,TEXT("unattended")) || !FParse::Param(Args,TEXT("FieldCamera")) ||
            !FParse::Param(Args,TEXT("PhotoLensAudit"))) return {};
        auto* W=PC->GetWorld();
        if (!W || W->WorldType!=EWorldType::PIE) return {};
        const auto Mode=W->GetNetMode();
        using Role=Observatory::EViewRole;
        if (!((Source.Role==Role::Host && (Mode==NM_Standalone || Mode==NM_ListenServer)) ||
              (Source.Role==Role::Peer && Mode==NM_Client))) return {};
        auto* Gaze=UFreeGazeCamera::Find(PC);
        if (!IsValid(Gaze)) return {};
        TSharedPtr<FPhotoProbe> Probe(new FPhotoProbe(Source,PC,Field,Gaze));
        if (!Probe->Local()) return {};
        Probe->Listener=Field->OnFieldViewIntent.AddSP(Probe.ToSharedRef(),&FPhotoProbe::OnIntent,Source);
        return Probe;
    }

    // Call only on the owning main viewport. Obtain a fresh survey for
    // this stamp. Never relabel a cached snapshot to make it current.
    FPhotoStamp Pending()
    {
        check(IsInGameThread());
        if (!Local()) Window.Cancel();
        if (!Window.Open(FPlatformTime::Seconds(),GFrameCounter)) return {};
        return Window.Stamp();
    }

    FPhotoAdvice Observe(const FSceneViewFamily& Family,const FPhotoSurvey& Survey)
    {
        check(IsInGameThread());
        if (!Family.bIsMainViewFamily) return {};
        const auto Expected=Pending();
        if (!Expected.Frame || Survey.Stamp!=Expected || !Survey.Admitted) return {};
        auto* Viewport=Controller->GetLocalPlayer()->ViewportClient.Get();
        const FIntPoint Size(Expected.Width,Expected.Height);
        if (!Viewport || Viewport!=World->GetGameViewport() || !Viewport->Viewport ||
            Viewport->Viewport->GetClient()!=Viewport || Family.RenderTarget!=Viewport->Viewport ||
            Viewport->Viewport->GetRenderTargetTextureSizeXY()!=Size ||
            Family.FrameCounter!=GFrameCounter || !Family.EngineShowFlags.Rendering ||
            Family.EngineShowFlags.HitProxies || Family.Views.Num()!=1 || !Family.Views[0]) return Reject();
        const auto& V=*Family.Views[0];
        if (V.Family!=&Family || V.GetViewKey()!=Expected.Source.Key || !V.bIsGameView ||
            V.bCameraCut || V.bIsSceneCapture || V.bIsReflectionCapture || V.bIsPlanarReflection ||
            V.bIsVirtualTexture || V.CustomRenderPass || V.StereoPass!=EStereoscopicPass::eSSP_FULL ||
            V.UnconstrainedViewRect.Min!=FIntPoint::ZeroValue || V.UnconstrainedViewRect.Size()!=Size ||
            V.UnscaledViewRect!=V.UnconstrainedViewRect) return Reject();
        FGazeIntent Intent;
        FreeGaze::FViewPair Pair;
        if (!Camera->ReadFrusta(Intent,Pair) ||
            !FPhotoWindow::Matches(Pair,V.ViewMatrices.GetWorldToClip().M)) return Reject();
        return Window.Review(Intent,Pair,Survey,FPlatformTime::Seconds(),GFrameCounter);
    }
};
}
#endif
