#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "ViewJournal.h"
#include "Engine/World.h"
#include "FXRenderingUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SceneView.h"
#include "SceneViewExtension.h"

namespace Unwritten::Observatory
{
// Retain one thread-safe handle per PIE world for one bounded experiment.
// The extension holds the journal, never a pointer to its integrating owner.
class FEngineViews final : public FWorldSceneViewExtension
{
public:
    using FHandle = TSharedPtr<FEngineViews, ESPMode::ThreadSafe>;

    static FHandle Attach(UWorld* World, EViewRole Role)
    {
        check(IsInGameThread());
        const TCHAR* Args = FCommandLine::Get();
        if (!World || World->WorldType != EWorldType::PIE ||
            World->GetNetMode() != (Role == EViewRole::Host ? NM_ListenServer : NM_Client) ||
            !FParse::Param(Args, TEXT("unattended")) || !FParse::Param(Args, TEXT("CompanionTest")) ||
            !FParse::Param(Args, TEXT("PairAudit")) || !FParse::Param(Args, TEXT("ViewAudit")))
            return {};
        return FSceneViewExtensions::NewExtension<FEngineViews>(World, Role);
    }

    FEngineViews(const FAutoRegister& AutoReg, UWorld* World, EViewRole Role)
        : FWorldSceneViewExtension(AutoReg, World), Journal(Role) {}

    const FViewJournal& Read() const { return Journal; }

    void PreRenderView_RenderThread(FRDGBuilder&, FSceneView& V) override
    {
        const FSceneViewFamily* Family = V.Family;
        if (!Family || !Family->bIsMainViewFamily || V.bIsSceneCapture || V.bIsReflectionCapture ||
            V.bIsPlanarReflection || V.bIsVirtualTexture || V.CustomRenderPass)
            return;
        if (!V.bIsGameView || !V.bIsViewInfo || Family->Views.Num() != 1 || Family->Views[0] != &V ||
            V.StereoPass != EStereoscopicPass::eSSP_FULL ||
            V.PrimaryScreenPercentageMethod == EPrimaryScreenPercentageMethod::RawOutput)
        {
            Journal.Reject();
            return;
        }
        // The public Renderer accessor requires an actual FViewInfo. At
        // this callback UE 5.9 has already quantized the primary view rect.
        const auto Raster = UE::FXRenderingUtils::GetRawViewRectUnsafe(V).Size();
        const auto Output = V.UnscaledViewRect.Size();
        Journal.Append({Family->FrameCounter,
                        {Raster.X, Raster.Y, Output.X, Output.Y, Family->SecondaryViewFraction,
                         static_cast<uint8>(V.PrimaryScreenPercentageMethod),
                         static_cast<uint8>(V.AntiAliasingMethod)},
                        V.GetViewKey(), V.FOV, V.bCameraCut});
    }

private:
    FViewJournal Journal;
};
}
#endif
