#pragma once
#include "FieldMechanism.h"

class AHorizonController;

// Game-thread snapshot of this controller's own camera. Read on demand
// before opening a conflicting action and again at confirmation. Never
// consume an input edge here. A snapshot is not authority to take a photo.
struct FFieldAccess
{
    static FFieldAccess Read(AHorizonController& PC);

    FieldKit::Phase Phase=FieldKit::Phase::Stowed;
    bool Local=false, Installed=false, InputAllowed=false;
    bool InspectReserved=false, CommandDown=false, CaptureFrame=false;
    bool Finder=false, Reviewing=false, PreviewReady=false, Saving=false;
    bool HideHUD=true, HideFinder=true, Minimal=false, Manual=false, FocusLocked=false;
    bool ShutterIdle=false;

    // Settings belong to the local lens, not a light meter. The other three
    // readings come from this frame's applied camera cache, not the dials.
    FieldKit::Optics Settings{};
    double HorizontalDegrees=0., AppliedFocusCm=0., AppliedFStop=0.;

    bool Active() const
    {
        return Phase!=FieldKit::Phase::Stowed || Finder || Reviewing;
    }
    bool BlocksNewInteraction() const
    {
        return !Local || Active() || InspectReserved || CommandDown || CaptureFrame;
    }
    // Use the existing walk snapshot. Do not query the island again in paint.
    bool CanTryEquip(bool WalkReady) const
    {
        return Installed && InputAllowed && WalkReady && !BlocksNewInteraction();
    }
    bool HasReadings() const
    {
        return Local && Installed && InputAllowed && Finder && !Reviewing && Settings.Valid() &&
            std::abs(HorizontalDegrees-Settings.Degrees())<=.05 &&
            AppliedFocusCm>=30. && AppliedFocusCm<=1000000. &&
            AppliedFStop>=1.7999 && AppliedFStop<=16.;
    }
    // Advisory only. Storage, final frame and capture ticket checks stay at shutter.
    bool CanTryShutter() const
    {
        return InputAllowed && Phase==FieldKit::Phase::Viewing && HasReadings() &&
            ShutterIdle && !Saving && !CaptureFrame;
    }
};
