#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "UnrealClient.h"

namespace WildwoodStudio
{
// Extra diagnostic only, not a setting or rendering fix. Caller owns the
// isolated offscreen coverage route and keeps the real camera stationary.
class FStudioLumenGeometryWitness
{
public:
    enum class EResult {NotRequested,Waiting,Complete,Failed};
    EResult Tick(const TCHAR* Scene,APlayerCameraManager* Camera,const FString& SavedDirectory)
    {
        const TCHAR* Cmd=FCommandLine::Get();FString User;
        const bool bRequested=FApp::IsUnattended()&&FParse::Param(Cmd,TEXT("StudioLumenGeometryDiagnostics"))&&
            FParse::Param(Cmd,TEXT("WildwoodStudioCoverage"))&&FParse::Param(Cmd,TEXT("WaymarkTest"))&&
            FParse::Param(Cmd,TEXT("RenderOffscreen"))&&FParse::Value(Cmd,TEXT("UserDir="),User)&&
            FPaths::GetCleanFilename(User).StartsWith(TEXT("WayfinderTest-Studio-Coverage-"));
        const bool bScene=FCString::Strcmp(Scene,TEXT("Forest"))==0||FCString::Strcmp(Scene,TEXT("Raised"))==0;
        if(!bRequested||!bScene)return EResult::NotRequested;
        if(!Camera)return Fail(Scene,TEXT("camera_missing"));
        if(!bActive)
        {
            if(Completed.Contains(Scene))return EResult::Complete;
            Visual=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.Visualize"));
            if(!Visual||Visual->GetInt()!=0||!SafeHardware())return Fail(Scene,TEXT("actual_hardware_mode0_required"));
            Original=Visual->GetInt();
            Priority=EConsoleVariableFlags(uint32(Visual->GetFlags())&uint32(ECVF_SetByMask));
            Baseline=Camera->GetCameraLocation();Rotation=Camera->GetCameraRotation();Fov=Camera->GetFOVAngle();
            ActiveScene=Scene;Started=FPlatformTime::Seconds();bActive=true;Index=0;
            return Begin(Scene);
        }
        if(ActiveScene!=Scene||!SafeHardware()||FPlatformTime::Seconds()-Started>90.)
            return Fail(Scene,TEXT("actual_hardware_scene_or_deadline_changed"));
        if(FVector::Dist(Camera->GetCameraLocation(),Baseline)>.5||
            FMath::RadiansToDegrees(Camera->GetCameraRotation().Quaternion().AngularDistance(Rotation.Quaternion()))>.1||
            FMath::Abs(Camera->GetFOVAngle()-Fov)>.01)
            return Fail(Scene,TEXT("matched_camera_drift"));
        if(GFrameCounter<AppliedAt+24||!Seen.IsValid()||Seen->Read.Load()==-999||FScreenshotRequest::IsScreenshotRequested())
            return EResult::Waiting;
        if(Seen->Read.Load()!=Modes[Index]||Seen->Hardware.Load()!=1||Seen->Hit.Load()!=0||Seen->VizHit.Load()!=0||
            Visual->GetInt()!=Modes[Index])return Fail(Scene,TEXT("render_thread_mode_mismatch"));
        if(!bShot)
        {
            const FString Filename=FString::Printf(TEXT("StudioHit%s-%02d.png"),Scene,Index);
            FScreenshotRequest::RequestScreenshot(SavedDirectory/TEXT("Screenshots")/Filename,false,false);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_LUMEN_HIT scene=%s sequence=%d mode=%d actual_render_mode=%d hardware=1 surface_cache_only=1 frame=%llu camera=%s rotation=%s fov=%.4f"),
                Scene,Index,Modes[Index],Seen->Read.Load(),GFrameCounter,*Camera->GetCameraLocation().ToCompactString(),
                *Camera->GetCameraRotation().ToCompactString(),Camera->GetFOVAngle());
            bShot=true;ShotAt=GFrameCounter;return EResult::Waiting;
        }
        if(GFrameCounter<ShotAt+2)return EResult::Waiting;
        ++Index;bShot=false;
        if(Index<int32(UE_ARRAY_COUNT(Modes)))return Begin(Scene);
        Restore();
        if(!Visual||Visual->GetInt()!=Original)return Fail(Scene,TEXT("restore_failed"));
        Completed.Add(Scene);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_LUMEN_HIT_COMPLETE scene=%s frames=%d restored=1 no_hit_lighting=1"),Scene,int32(UE_ARRAY_COUNT(Modes)));
        return EResult::Complete;
    }
    ~FStudioLumenGeometryWitness(){Restore();}
private:
    // Mode 6=geometry normals,14=hardware local position,5=surface cache,
    // 12=direct light,13=indirect light. 0 normal scene before/after.
    static constexpr int32 Modes[]={0,6,14,5,12,13,0};
    struct FSeen
    {
        TAtomic<int32> Read{-999},Hardware{-999},Hit{-999},VizHit{-999};
    };
    static int32 CVar(const TCHAR* Name)
    {
        const auto* C=IConsoleManager::Get().FindConsoleVariable(Name);
        return C?C->GetInt():-999;
    }
    static bool SafeHardware()
    {
        return CVar(TEXT("r.RayTracing"))==1&&CVar(TEXT("r.Lumen.HardwareRayTracing"))==1&&
            CVar(TEXT("r.Lumen.HardwareRayTracing.LightingMode"))==0&&
            CVar(TEXT("r.Lumen.Visualize.HardwareRayTracing.HitLighting"))==0;
    }
    EResult Begin(const TCHAR* Scene)
    {
        if(!Visual||!SafeHardware())return Fail(Scene,TEXT("mode_change_blocked"));
        Visual->Set(Modes[Index],Priority);AppliedAt=GFrameCounter;
        if(Visual->GetInt()!=Modes[Index])return Fail(Scene,TEXT("mode_set_rejected"));
        Seen=MakeShared<FSeen,ESPMode::ThreadSafe>();const auto Witness=Seen;
        ENQUEUE_RENDER_COMMAND(StudioHitModeRead)([Witness](FRHICommandListImmediate&)
        {
            Witness->Hardware.Store(CVar(TEXT("r.Lumen.HardwareRayTracing")));
            Witness->Hit.Store(CVar(TEXT("r.Lumen.HardwareRayTracing.LightingMode")));
            Witness->VizHit.Store(CVar(TEXT("r.Lumen.Visualize.HardwareRayTracing.HitLighting")));
            Witness->Read.Store(CVar(TEXT("r.Lumen.Visualize")));
        });
        return EResult::Waiting;
    }
    void Restore()
    {
        if(bActive&&Visual)Visual->Set(Original,Priority);
        bActive=false;
    }
    EResult Fail(const TCHAR* Scene,const TCHAR* Reason)
    {
        Restore();UE_LOG(LogTemp,Error,TEXT("STUDIO_LUMEN_HIT_FAIL scene=%s reason=%s"),Scene,Reason);return EResult::Failed;
    }
    TSet<FString> Completed;FString ActiveScene;
    IConsoleVariable* Visual=nullptr;EConsoleVariableFlags Priority=ECVF_SetByConstructor;
    TSharedPtr<FSeen,ESPMode::ThreadSafe> Seen;
    FVector Baseline=FVector::ZeroVector;FRotator Rotation=FRotator::ZeroRotator;
    float Fov=0;double Started=0;uint64 AppliedAt=0,ShotAt=0;int32 Index=0,Original=0;
    bool bActive=false,bShot=false;
};
}
#endif
