#pragma once

// Optional private editor-game evidence only. Ordinary Slate rendering and
// active timers are unchanged. No synthetic phase, screenshot, or time override.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace Compass::MotionReview
{
enum class EPhase : uint8 { None, Before, Early, Mid, Settled };
inline const TCHAR* Name(EPhase P)
{
    switch(P){case EPhase::Before:return TEXT("before");case EPhase::Early:return TEXT("early");
    case EPhase::Mid:return TEXT("mid");case EPhase::Settled:return TEXT("settled");default:return TEXT("none");}
}
inline const TCHAR* CaptureName(EPhase P)
{
    switch(P){case EPhase::Before:return TEXT("CompassMotionBefore");case EPhase::Early:return TEXT("CompassMotionEarly");
    case EPhase::Mid:return TEXT("CompassMotionMid");case EPhase::Settled:return TEXT("CompassMotionSettled");default:return TEXT("");}
}
struct FPaintReadback
{
    double At=0.,AnimationElapsed=0.;
    float Width=0.f,Left=0.f,Right=0.f,Opacity=0.f,Ink=0.f;
    bool Active=false,Suppressed=false;
    uint32 Serial=0,Generation=0;
};
class FSession
{
    bool Enabled=false,Opened=false,Finished=false,BeforeIssued=false,EarlyIssued=false,MidDisposition=false,SettledIssued=false;
    double OpeningAt=0.,RequestedAt=0.;
    EPhase Pending=EPhase::None;
    FDelegateHandle Processed;
    FPaintReadback Paper,Ink;
    uint32 RequestPaperSerial=0,RequestInkSerial=0;
    const void* LastPaper=nullptr;
    FString Path;
    double Now()const{return FPlatformTime::Seconds();}
    double Age(double T)const{return Opened?(T-OpeningAt)*1000.:-1.;}
    void Detach(){if(Processed.IsValid()){FScreenshotRequest::OnScreenshotRequestProcessed().Remove(Processed);Processed.Reset();}}
    void Missing(EPhase Phase,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("COMPASS_MOTION_MISSING requested=%s reason=%s"),Name(Phase),Why);
    }
    void Process()
    {
        if(Pending==EPhase::None)return;
        // UE5.9 broadcasts after its native UI screenshot capture. The
        // paper/emblem observations below were recorded at actual OnPaint.
        // A cached paint is labelled as such rather than called a fresh frame.
        const auto Phase=Pending;Pending=EPhase::None;
        const bool Exists=IFileManager::Get().FileExists(*Path);
        if(!Exists){Missing(Phase,TEXT("no_native_png"));return;}
        UE_LOG(LogTemp,Display,TEXT("COMPASS_MOTION_CAPTURE requested=%s request_ms=%.3f processed_ms=%.3f paper=%d fresh_paper=%d generation=%u paint_ms=%.3f elapsed_ms=%.3f active=%d suppressed=%d width=%.3f left=%.3f right=%.3f opacity=%.4f ink=%d fresh_ink=%d ink_paint_ms=%.3f ink_progress=%.4f"),
            Name(Phase),Age(RequestedAt),Age(Now()),int32(Paper.Serial>0),int32(Paper.Serial>RequestPaperSerial),Paper.Generation,
            Paper.Serial?Age(Paper.At):-1.,Paper.Serial?Paper.AnimationElapsed*1000.:-1.,int32(Paper.Active),int32(Paper.Suppressed),
            Paper.Width,Paper.Left,Paper.Right,Paper.Opacity,int32(Ink.Serial>0),int32(Ink.Serial>RequestInkSerial),
            Ink.Serial?Age(Ink.At):-1.,Ink.Serial?Ink.Ink:-1.f);
    }
    bool Request(EPhase Phase)
    {
        if(Pending!=EPhase::None||FScreenshotRequest::IsScreenshotRequested())return false;
        Path=FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(CaptureName(Phase))+TEXT(".png"));
        if(IFileManager::Get().FileExists(*Path))return false;
        RequestPaperSerial=Paper.Serial;RequestInkSerial=Ink.Serial;RequestedAt=Now();Pending=Phase;
        FScreenshotRequest::RequestScreenshot(Path,true,false);
        return true;
    }
    bool Waiting()
    {
        if(Pending==EPhase::None)return false;
        if(Now()-RequestedAt<2.)return true;
        // Do not clear someone else's screenshot request. The main route's
        // existing native screenshot wait remains authoritative.
        Missing(Pending,TEXT("processed_timeout"));Pending=EPhase::None;return false;
    }
    void Finish()
    {
        if(Finished)return;Finished=true;Enabled=false;Detach();
        UE_LOG(LogTemp,Display,TEXT("COMPASS_MOTION_DONE diagnostic_only=1"));
    }
public:
    bool IsObserving()const{return Enabled&&Opened;}
    bool Before()
    {
        // Invoked exclusively through the caller's already validated private
        // standalone, unattended, offscreen, disposable-profile review route.
        if(!Enabled&&!BeforeIssued){
            Enabled=true;
            Processed=FScreenshotRequest::OnScreenshotRequestProcessed().AddLambda([this]{Process();});
        }
        if(!BeforeIssued){BeforeIssued=true;if(!Request(EPhase::Before))Missing(EPhase::Before,TEXT("request_unavailable"));}
        return Waiting();
    }
    void BeginOpening(){if(!Enabled||Opened)return;OpeningAt=Now();Opened=true;Paper={};Ink={};LastPaper=nullptr;}
    void Early()
    {
        if(!Enabled||!Opened||EarlyIssued)return;
        EarlyIssued=true;if(!Request(EPhase::Early))Missing(EPhase::Early,TEXT("request_unavailable"));
    }
    bool Service()
    {
        if(!Enabled||!Opened||Finished)return false;
        if(Waiting())return true;
        const double Elapsed=Now()-OpeningAt;
        if(!MidDisposition){
            if(Elapsed<.07)return true;
            MidDisposition=true;
            if(Elapsed>=.24)Missing(EPhase::Mid,TEXT("real_window_missed"));
            else if(Request(EPhase::Mid))return true;
            else Missing(EPhase::Mid,TEXT("request_unavailable"));
        }
        if(!SettledIssued){
            if(Elapsed<.36)return true;
            SettledIssued=true;if(Request(EPhase::Settled))return true;
            Missing(EPhase::Settled,TEXT("request_unavailable"));
        }
        Finish();return false;
    }
    void PaperPaint(const void* Identity,double Elapsed,bool Active,bool Suppressed,float Width,float Left,float Right,float Opacity)
    {
        if(!Enabled||!Opened)return;
        if(LastPaper!=Identity){++Paper.Generation;LastPaper=Identity;}
        ++Paper.Serial;Paper.At=Now();Paper.AnimationElapsed=Elapsed;Paper.Active=Active;
        Paper.Suppressed=Suppressed;Paper.Width=Width;Paper.Left=Left;Paper.Right=Right;Paper.Opacity=Opacity;
    }
    void EmblemPaint(float Progress)
    {
        if(!Enabled||!Opened)return;
        ++Ink.Serial;Ink.At=Now();Ink.Ink=Progress;
    }
};
inline FSession& Session(){static FSession Evidence;return Evidence;}
}
#endif
