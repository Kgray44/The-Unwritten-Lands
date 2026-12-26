#pragma once
#include "CoreMinimal.h"
#include "ProfilingDebugging/TraceAuxiliary.h"
#include "ProfilingDebugging/MiscTrace.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

// One private route, one owned local trace file. Never attach to a trace server,
// never stop a trace we did not start, never enable tracing on ordinary visits.
class FStudioHanamiRenderTailTrace
{
    bool Owned=false,RegionOpen=false,LegOpen=false,BoundHit=false;
    double StartAt=0.;uint64 LastPoll=0;
    FString File,LegRegion;
    static constexpr int64 SoftByteCap=256ll*1024*1024;
    static constexpr double SecondsCap=90.;
public:
    FORCENOINLINE bool Begin()
    {
        FString Dir;
        if(Owned||FTraceAuxiliary::IsConnected()||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;
        FPaths::NormalizeDirectoryName(Dir);File=Dir/TEXT("StudioHanamiRenderTail.utrace");
        if(!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-"))||!IFileManager::Get().DirectoryExists(*Dir)||IFileManager::Get().FileExists(*File))return false;
        FTraceAuxiliary::FOptions Options;Options.bTruncateFile=false;Options.bExcludeTail=true;
        Owned=FTraceAuxiliary::Start(FTraceAuxiliary::EConnectionType::File,*File,TEXT("cpu,gpu,frame,bookmark,region,rendercommands,rhicommands"),&Options);
        if(!Owned)return false;
        StartAt=FPlatformTime::Seconds();LastPoll=0;BoundHit=false;RegionOpen=true;
        TRACE_BEGIN_REGION(TEXT("HanamiRenderTailRoute"));
        TRACE_BOOKMARK(TEXT("HanamiTraceStart frame=%llu"),GFrameCounter);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_RENDER_TAIL_TRACE_BEGIN frame=%llu local_file=1 channels=cpu,gpu,frame,bookmark,region,rendercommands,rhicommands soft_cap_bytes=%lld cap_seconds=%.0f"),GFrameCounter,SoftByteCap,SecondsCap);
        return true;
    }
    void LegBegin(int32 Index)
    {
        if(!Owned||LegOpen)return;
        LegRegion=FString::Printf(TEXT("HanamiRenderTailLeg%02d"),Index);LegOpen=true;
        TRACE_BEGIN_REGION(*LegRegion);
        TRACE_BOOKMARK(TEXT("HanamiLegBegin leg=%d frame=%llu"),Index,GFrameCounter);
    }
    void LegEnd(int32 Index)
    {
        if(!Owned||!LegOpen)return;
        TRACE_BOOKMARK(TEXT("HanamiLegEnd leg=%d frame=%llu"),Index,GFrameCounter);
        TRACE_END_REGION(*LegRegion);LegOpen=false;
    }
    void Sample(uint64 Frame,uint64 Previous,int32 Leg,double WallMs)
    {
        if(!Owned)return;
        if(WallMs>20.){TRACE_BOOKMARK(TEXT("HanamiSlowInterval leg=%d frame=%llu previous=%llu wall_ms=%.3f"),Leg,Frame,Previous,WallMs);}
        if(!LastPoll||Frame-LastPoll>=60){
            LastPoll=Frame;
            if(FPlatformTime::Seconds()-StartAt>SecondsCap||IFileManager::Get().FileSize(*File)>SoftByteCap){BoundHit=true;Stop();}
        }
    }
    FORCENOINLINE void Stop()
    {
        if(!Owned)return;
        if(LegOpen){TRACE_END_REGION(*LegRegion);LegOpen=false;}
        if(RegionOpen){TRACE_BOOKMARK(TEXT("HanamiTraceStop frame=%llu"),GFrameCounter);TRACE_END_REGION(TEXT("HanamiRenderTailRoute"));RegionOpen=false;}
        const bool Stopped=FTraceAuxiliary::Stop();Owned=false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_RENDER_TAIL_TRACE_END frame=%llu stopped=%d bound_hit=%d elapsed_s=%.6f bytes=%lld release=0"),GFrameCounter,int32(Stopped),int32(BoundHit),FPlatformTime::Seconds()-StartAt,IFileManager::Get().FileSize(*File));
    }
};
