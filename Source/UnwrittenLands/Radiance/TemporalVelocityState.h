#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "TemporalSubmittedWind.h"
#include "HAL/CriticalSection.h"
#include "Misc/ScopeLock.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
namespace Radiance::TemporalVelocity
{
struct FPhase {uint64 Serial=0,Start=0,Frame=0;FString Label,Directory;double WindX=0.,WindY=0.,Gust=0.;FWindPair Collection;uint64 SubmittedFrame=0;bool ValidSubmission=false;};
inline FCriticalSection Gate;
inline FPhase Active;
inline uint64 SerialCounter=0;
inline bool Requested(){static const bool Value=FParse::Param(FCommandLine::Get(),TEXT("StudioTemporalVelocityWitness"));return Value;}
inline bool Scope(FString& Dir)
{
    const TCHAR* Args=FCommandLine::Get();
    if(!Requested()||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("StudioTemporal1600"))||
       !FParse::Param(Args,TEXT("RadianceReview"))||!FParse::Param(Args,TEXT("WildwoodStudioProject"))||
       !FParse::Param(Args,TEXT("SaveToUserDir"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
       !FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);
    return FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&
           FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-"))&&!Dir.Contains(TEXT(".."));
}
inline bool BeginPhase(const FString& Label,uint64 Frame)
{
    if(!Requested())return true;
    FString Dir;if(!Scope(Dir)||!(Label==TEXT("Pan")||Label==TEXT("Walk")))return false;
    FScopeLock L(&Gate);Active={++SerialCounter,Frame,0,Label,Dir,0.,0.,0.,{},0,false};
    UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_VELOCITY_PHASE serial=%llu phase=%s start=%llu diagnostic_only=1"),Active.Serial,*Label,Frame);
    return true;
}
inline bool Update(uint64 Frame,double WindX,double WindY,double Gust)
{
    if(!Requested())return true;
    FScopeLock L(&Gate);if(!Active.Serial||!FMath::IsFinite(WindX+WindY+Gust))return false;
    Active.Frame=Frame;Active.WindX=WindX;Active.WindY=WindY;Active.Gust=Gust;return true;
}
inline FPhase Snapshot(){FScopeLock L(&Gate);return Active;}
inline void EndPhase(){FScopeLock L(&Gate);Active={};}
}
#endif
