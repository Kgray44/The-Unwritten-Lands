#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "Misc/App.h"
#include "../Radiance/Raster.h"
#include "../Radiance/TemporalVelocityState.h"
namespace WildwoodStudio {
// Bounded, private gameplay intervals. No screenshot or GPU readback inside
// the sampled windows. RHI timing is latest completed GPU timing, not a paired
// per-frame timestamp; report sample availability and actual observed scale.
struct FStudioTemporalMotionWindow
{
    FString Label;
    TArray<double> Wall,Game,Gpu;
    bool VelocityScope=true;
    uint64 StartFrame=0,PriorFrame=0;
    double Started=0.,Prior=0.,MinGust=0.,MaxGust=0.,MaxWind=0.,MaxYaw=0.;
    int32 Drops=0,RasterSamples=0,MinPrimaryX=MAX_int32,MinPrimaryY=MAX_int32,MaxPrimaryX=0,MaxPrimaryY=0;
    void Begin(const TCHAR* InLabel,double Now)
    {
        *this=FStudioTemporalMotionWindow{};Label=InLabel;Started=Now;StartFrame=GFrameCounter;
        MinGust=TNumericLimits<double>::Max();MaxGust=TNumericLimits<double>::Lowest();
        Wall.Reserve(1024);Game.Reserve(1024);Gpu.Reserve(1024);
        VelocityScope=Radiance::TemporalVelocity::BeginPhase(Label,StartFrame);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_WINDOW_BEGIN phase=%s frame=%llu time=%.6f screenshot=0 velocity_diagnostic=%d"),*Label,StartFrame,Now,int32(Radiance::TemporalVelocity::Requested()));
    }
    bool Observe(double Now,double Gust,double Wind,double YawDelta,double WindX,double WindY)
    {
        if(!FMath::IsFinite(Gust)||!FMath::IsFinite(Wind)||!FMath::IsFinite(YawDelta)||Wall.Num()>=1800)return false;
        const uint64 Frame=GFrameCounter;if(!VelocityScope||!Radiance::TemporalVelocity::Update(Frame,WindX,WindY,Gust))return false;if(Frame==PriorFrame)return true;
        if(PriorFrame&&Frame==PriorFrame+1&&Now>Prior){
            Wall.Add((Now-Prior)*1000.);Game.Add(FApp::GetDeltaTime()*1000.);
            const uint32 Cycles=GDynamicRHI?RHIGetGPUFrameCycles(0):0;
            if(Cycles)Gpu.Add(FPlatformTime::ToMilliseconds(Cycles));
        }else if(PriorFrame)++Drops;
        PriorFrame=Frame;Prior=Now;
        MinGust=FMath::Min(MinGust,Gust);MaxGust=FMath::Max(MaxGust,Gust);MaxWind=FMath::Max(MaxWind,Wind);MaxYaw=FMath::Max(MaxYaw,FMath::Abs(YawDelta));
        FIntPoint Primary,Output;
        if(Radiance::LastRaster(Primary,Output)){
            if(Output!=FIntPoint(2560,1600)||Primary.X<=0||Primary.Y<=0)return false;
            ++RasterSamples;MinPrimaryX=FMath::Min(MinPrimaryX,Primary.X);MinPrimaryY=FMath::Min(MinPrimaryY,Primary.Y);
            MaxPrimaryX=FMath::Max(MaxPrimaryX,Primary.X);MaxPrimaryY=FMath::Max(MaxPrimaryY,Primary.Y);
        }
        return true;
    }
    bool End(double Now,int32 MinimumFrames,double DistanceCm)
    {
        if(Wall.Num()<MinimumFrames||Game.Num()!=Wall.Num()||Gpu.Num()<FMath::Max(1,Wall.Num()*8/10)||
            RasterSamples<Wall.Num()*8/10||Drops>FMath::Max(2,Wall.Num()/10)||!FMath::IsFinite(DistanceCm))return false;
        Wall.Sort();Game.Sort();Gpu.Sort();double Sum=0.,Tail=0.;
        for(double M:Wall)Sum+=M;
        const int32 Count=Wall.Num(),TailCount=FMath::Max(1,FMath::CeilToInt(Count*.01));
        for(int32 I=Count-TailCount;I<Count;++I)Tail+=Wall[I];
        const auto Percent=[](const TArray<double>& Values,double P){return Values[FMath::Clamp(FMath::CeilToInt(P*Values.Num())-1,0,Values.Num()-1)];};
        UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_WINDOW_END phase=%s start_frame=%llu end_frame=%llu seconds=%.6f frames=%d skipped=%d wall_fps=%.5f one_percent_low_fps=%.5f wall_p95_ms=%.5f wall_p99_ms=%.5f engine_p95_ms=%.5f engine_p99_ms=%.5f gpu_latest_p95_ms=%.5f gpu_latest_p99_ms=%.5f gpu_samples=%d raster_samples=%d primary_min=%d,%d primary_max=%d,%d output=2560,1600 yaw_abs_max=%.5f distance_cm=%.5f gust_min=%.6f gust_max=%.6f wind_max_mps=%.6f screenshot=0 velocity_diagnostic=%d"),
            *Label,StartFrame,GFrameCounter,Now-Started,Count,Drops,1000.*Count/Sum,1000.*TailCount/Tail,Percent(Wall,.95),Percent(Wall,.99),Percent(Game,.95),Percent(Game,.99),Percent(Gpu,.95),Percent(Gpu,.99),Gpu.Num(),RasterSamples,MinPrimaryX,MinPrimaryY,MaxPrimaryX,MaxPrimaryY,MaxYaw,DistanceCm,MinGust,MaxGust,MaxWind,int32(Radiance::TemporalVelocity::Requested()));
        Radiance::TemporalVelocity::EndPhase();return true;
    }
};
}
#endif
