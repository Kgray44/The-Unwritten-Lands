#pragma once

#include "../WayfinderHUD.h"
#include "../../Camera/FreeGazeCamera.h"
#include "../../Equipment/FieldCamera.h"
#include "GameFramework/Character.h"
#if __has_include("../../Equipment/FieldAccess.h")
#include "../../Equipment/FieldAccess.h"
#endif

namespace WayfinderII
{
// This UI also builds against the original public camera and controller.
inline bool CameraBusy(AHorizonController& PC)
{
#if __has_include("../../Equipment/FieldAccess.h")
    return FFieldAccess::Read(PC).BlocksNewInteraction();
#else
    auto* Body=PC.GetCharacter();
    if (!Body) return true;
    auto* Camera=Body->FindComponentByClass<UFieldCamera>();
    auto Down=[&](FKey K){
        return PC.IsInputKeyDown(K) || PC.WasInputKeyJustPressed(K) || PC.WasInputKeyJustReleased(K);
    };
    return (Camera && (Camera->CameraPhase()!=0 || Camera->ConsumesInspect())) ||
        Down(EKeys::RightMouseButton) || Down(EKeys::O) || Down(EKeys::Gamepad_DPad_Up) ||
        Down(EKeys::Gamepad_LeftTrigger) || Down(EKeys::Gamepad_RightTrigger) ||
        (AHorizonController::FieldTrial() && (Down(EKeys::C) || Down(EKeys::LeftMouseButton)));
#endif
}

class FOverlayAccess
{
    TFunction<bool()> Live;
    TFunction<void()> End;
public:
    template<class Controller,class Rig>
    bool Begin(AWayfinderHUD* HUD,Controller* PC,Rig* Camera,bool Sprint)
    {
        if constexpr (!requires { PC->ReleaseOverlaySprint(); })
            if (Sprint) { HUD->Notify(TEXT("Release sprint to gesture.")); return false; }
        if constexpr (requires { Camera->BeginOverlay(HUD); })
        {
            if (Camera)
            {
                const auto Token=Camera->BeginOverlay(HUD);
                if (!Token.Camera.IsValid()) return false;
                Live=[HUD,Token]{ auto* R=Token.Camera.Get(); return R && R->HasOverlay(HUD,Token); };
                End=[HUD,Token]{ if (auto* R=Token.Camera.Get()) R->EndOverlay(HUD,Token); };
            }
            else if (UFreeGazeLocal::TrialEnabled()) return false;
        }
        if constexpr (requires { PC->ReleaseOverlaySprint(); }) PC->ReleaseOverlaySprint();
        return true;
    }
    bool Current() const { return !Live || Live(); }
    ~FOverlayAccess() { if (End) End(); }
};
}
