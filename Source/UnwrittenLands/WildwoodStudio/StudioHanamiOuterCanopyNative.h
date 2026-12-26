#pragma once
#include "HanamiOuterCanopyStock.h"
#include "ForestArtNative.h"
#include "StudioHanamiPreview02Native.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
namespace WildwoodStudio::HanamiOuterCanopyNative {
inline bool Requested(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(HanamiPreview05Owner())return HanamiPreview02ArtOverhaul()&&HanamiOwnerProductionFlag(TEXT("StudioHanamiOuterCanopyStock"));
 FString Dir;return HanamiPreview02ArtOverhaul()&&HanamiPreview02GroupedScope()&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiOuterCanopyStock"))&&FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)&&(HanamiPreview02ArtSurfaceRiparianScope()||FPaths::GetCleanFilename(Dir).Contains(TEXT("-Outer-"),ESearchCase::CaseSensitive));
#else
 return false;
#endif
}
// Exact already-loaded source render data only. No asset load, compiler,
// substitute mesh, future GPU workload claim or secondary owner.
bool Measure(const ForestArt::TilePlan& Plan,HanamiOuterCanopyStock::Candidate& Out);
// Explicit read-only future study; no component or renderer path changes.
inline bool LODStudyRequested(){return Requested()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiOuterCanopyLODStudy"));}
bool AuditFallbackSources(const TMap<FIntPoint,TUniquePtr<ForestArt::FNativeTile>>& Tiles);

}
