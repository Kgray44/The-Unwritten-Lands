#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "../Compass/Settings.h"
#include <memory>

class AHorizonController;
class UWayfinderPreferences;
class UWorld;

namespace CompassNative
{
// The bridge borrows the canonical native owners. No competing preference
// store is introduced. Its lifetime must cover any Session using its adapters.
// Game-thread only; no world mutation, device preview, or hidden writes on read.
struct FBindingProposal
{
    Compass::Values Before,After;
    TWeakObjectPtr<AHorizonController> Controller;
    TWeakObjectPtr<UWorld> World;
    FString Summary;
};
class FNativeSettings
{
public:
    FNativeSettings(AHorizonController* Controller,UWayfinderPreferences* Preferences);
    ~FNativeSettings();
    FNativeSettings(const FNativeSettings&)=delete;
    FNativeSettings& operator=(const FNativeSettings&)=delete;
    Compass::Result Register(Compass::Registry& Registry) const;
    Compass::Adapters MakeAdapters();
    std::set<std::string> Capabilities() const;
    // Non-transactional legacy display/HDR routes still own timed confirmation.
    // The Field Manual routes there rather than silently applying a risky mode.
    bool NeedsConfirmedDisplayRoute(const Compass::Id& Setting) const;
    FString ActualTracingStatus() const;
    // Read-only live keymap review; commit remains the existing native owner transaction.
    Compass::Result ReviewBinding(const Compass::Id& Setting,FKey Physical,FBindingProposal& Out) const;
    // The actual transient walking-lens lease only; no persistent setting edit.
    Compass::Result BeginCompare(const Compass::Id& Setting,const Compass::Value& Pending);
    Compass::Result EndCompare();
    bool IsComparing() const;
private:
    struct FImpl;
    std::unique_ptr<FImpl> Impl;
};
}
