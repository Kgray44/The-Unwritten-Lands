#pragma once

#include "CoreMinimal.h"
#include "Scalability.h"

class UGameViewportClient;
class APlayerController;
class UDirectionalLightComponent;
struct FPostProcessSettings;

namespace FieldVideo
{
struct FPanel
{
    FString Key, Name, Reason;
    int32 Suggested=600;
    bool Available=false, Active=false;
};
struct FOutput
{
    bool HDR=false;
    int32 Peak=600, White=200, Ink=160, Black=0, EV=0, SDR=0;
    bool operator==(const FOutput&) const =default;
};
struct FQuality
{
    bool Hardware=false, Sun=false, Lumen=false, Fog=false;
    int32 Reflections=0, Samples=1, Shelter=0;
    // Zero follows scalability. Positive values select a named override.
    int32 Grid=0, Clouds=0, Contact=0, Distance=0, AO=0, Indirect=0;
    int32 AA=0, Sharp=0, Dynamic=0, Focus=0, Bloom=0, Flare=0, Grain=0, Fringe=0;
    bool operator==(const FQuality&) const =default;
};
void Start();
bool Previewing();
void Preview(bool ActiveNow);
const FQuality& Quality();
bool Capable();
bool Running();
void Save(const FQuality& Q);
void KeyLight(UDirectionalLightComponent* Light);
// Transient, single-viewer, walking-lens comparisons never change Quality,
// renderer console overrides or output settings. Tokens cannot end another lease.
enum class ELensEffect : uint8 { Focus, Bloom, Flare, Grain, Fringe };
uint64 BeginLensComparison(APlayerController* Viewer,ELensEffect Effect,int32 Pending);
void EndLensComparison(uint64 Token);
bool LensComparisonActive(uint64 Token);
void Camera(FPostProcessSettings& Post,bool HDR,APlayerController* Viewer,float BlendWeight);
void NonWalkingCamera(APlayerController* Viewer);
FPanel Panel(bool Log=false);
FOutput Output();
void Present(const FOutput& V);
void Confirm(const FOutput& V,const FString& Key);
bool Good(const FPanel& P,const FOutput& V);
FQuality Preset(int32 Index,Scalability::FQualityLevels& L);
int32 PresetIndex(const FQuality& Q,const Scalability::FQualityLevels& L);
struct FTracingState
{
    bool Capable=false, Master=false, GI=false, Reflections=false, Sun=false, Mist=false;
    bool MasterControlBlocked=false; // absent, readonly or externally held at command-line-or-higher priority
    int32 MasterCVar=-1, LumenCVar=-1, GIQuality=-1, ReflectionQuality=-1, SunLights=0;
};
FTracingState TracingState();
FString SavedStatus();
FString Status();
}
