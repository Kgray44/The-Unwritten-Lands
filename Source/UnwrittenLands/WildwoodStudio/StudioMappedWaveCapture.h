#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Async/Async.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
namespace WildwoodStudio::MappedWaveNative {
// Only one requested native screenshot and one immutable lossless writer.
// The callback reads the actual viewport pixels; the worker has no UObject,
// world, render state or fixture clock access.
class FSeriesCapture {
public:
 enum class EPoll { Pending, Failed, Ready };
 struct FComplete {uint64 Frame=0;double Clock=0.,CaptureWallMs=0.,EncodeWallMs=0.;int64 Bytes=0;};
private:
 struct FWrite {bool Okay=false;int64 Bytes=0;double WallMs=0.;};
 FDelegateHandle Handle;
 TFuture<FWrite> Writer;
 TWeakObjectPtr<UWorld> OwnerWorld;
 FString Path;
 uint64 RequestFrame=0,CapturedFrame=0;
 double RequestClock=0.,CapturedClock=0.,RequestWall=0.,CapturedWallMs=0.;
 int32 Index=0;
 bool Received=false,Failed=false;
 void Unbind(){if(Handle.IsValid()){UGameViewportClient::OnScreenshotCaptured().Remove(Handle);Handle.Reset();}}
 void Captured(int32 Width,int32 Height,const TArray<FColor>& Pixels){
  if(Received){Failed=true;return;}
  Received=true;
  if(!IsInGameThread()||!OwnerWorld.IsValid()||Width!=1280||Height!=720||Pixels.Num()!=1280*720||
     !FPaths::IsSamePath(FScreenshotRequest::GetFilename(),Path)){Failed=true;return;}
  auto* World=OwnerWorld.Get();const auto* Clock=World->GetGameState();
  CapturedFrame=GFrameCounter;CapturedClock=Clock?Clock->GetServerWorldTimeSeconds():World->GetTimeSeconds();
  CapturedWallMs=1000.*(FPlatformTime::Seconds()-RequestWall);
  if(CapturedFrame<RequestFrame||!FMath::IsFinite(CapturedClock)||CapturedClock<RequestClock){Failed=true;return;}
  UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_FRAME_CAPTURED index=%d request_frame=%llu captured_frame=%llu captured_clock=%.6f wall_ms=%.6f actual_viewport=1 async_png=1 release=0"),Index,RequestFrame,CapturedFrame,CapturedClock,CapturedWallMs);
  TArray<FColor> Frozen=Pixels;const FString Output=Path;
  Writer=Async(EAsyncExecution::ThreadPool,[Frozen=MoveTemp(Frozen),Output,Width,Height]() mutable {
   const double Start=FPlatformTime::Seconds();FWrite Result;TArray64<uint8> PNG;
   if(FImageUtils::CompressImage(PNG,TEXT("png"),FImageView(Frozen.GetData(),Width,Height))&&PNG.Num()>0&&PNG.Num()<32*1024*1024){
    TUniquePtr<FArchive> File(IFileManager::Get().CreateFileWriter(*Output,FILEWRITE_NoReplaceExisting));
    if(File){File->Serialize(PNG.GetData(),PNG.Num());const bool Closed=File->Close();Result.Okay=Closed&&!File->IsError()&&IFileManager::Get().FileSize(*Output)==PNG.Num();Result.Bytes=PNG.Num();}
   }
   Result.WallMs=1000.*(FPlatformTime::Seconds()-Start);return Result;
  });
 }
public:
 bool Begin(UWorld& World,const FString& Output,int32 InIndex,uint64 Frame,double Clock){
  auto& Delegate=UGameViewportClient::OnScreenshotCaptured();const auto* Allowed=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenshotDelegate"));
  if(!IsInGameThread()||Handle.IsValid()||Writer.IsValid()||Received||Failed||Delegate.IsBound()||!Allowed||Allowed->GetInt()!=1||
     FScreenshotRequest::IsScreenshotRequested()||IFileManager::Get().FileExists(*Output)||!FMath::IsFinite(Clock))return false;
  Path=Output;OwnerWorld=&World;Index=InIndex;RequestFrame=Frame;RequestClock=Clock;RequestWall=FPlatformTime::Seconds();
  Handle=Delegate.AddRaw(this,&FSeriesCapture::Captured);
  FScreenshotRequest::RequestScreenshot(Path,false,false,false);
  return FScreenshotRequest::IsScreenshotRequested();
 }
 EPoll Poll(FComplete& Out){
  if(Received)Unbind();
  if(Failed)return EPoll::Failed;
  if(!Received||!Writer.IsValid()||!Writer.IsReady()||FScreenshotRequest::IsScreenshotRequested())return EPoll::Pending;
  const FWrite Result=Writer.Get();Writer=TFuture<FWrite>();
  if(!Result.Okay||Result.Bytes<=0||IFileManager::Get().FileSize(*Path)!=Result.Bytes)return EPoll::Failed;
  Out={CapturedFrame,CapturedClock,CapturedWallMs,Result.WallMs,Result.Bytes};
  Received=false;Path.Empty();OwnerWorld.Reset();return EPoll::Ready;
 }
 void Cancel(){
  Unbind();
  if(!Path.IsEmpty()&&FScreenshotRequest::IsScreenshotRequested()&&FPaths::IsSamePath(FScreenshotRequest::GetFilename(),Path))FScreenshotRequest::Reset();
  if(Writer.IsValid()){Writer.Wait();Writer=TFuture<FWrite>();}
  Path.Empty();OwnerWorld.Reset();Received=false;Failed=false;
 }
};
}
#endif
