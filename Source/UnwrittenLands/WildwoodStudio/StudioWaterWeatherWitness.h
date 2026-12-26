#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "StudioMappedWaveNative.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
namespace WildwoodStudio::WaterWeatherWitness {
// Private, same-compiled visual A/B only. Process flags are immutable;
// normal game, editor, network, saved world or unrelated destination wind
// is never modified. Caller additionally verifies actual StudioRun owner.
inline TOptional<FVector2D> FixedWind(const UWorld* World,bool Authority){
    if(!World||!World->IsGameWorld()||World->GetNetMode()!=NM_Standalone||!Authority||!FApp::IsUnattended()||IsRunningCommandlet())return {};
    if(MappedWaveNative::Scope(World,Authority))return FVector2D(3.,1.);
    static const TOptional<FVector2D> Approved=[]()->TOptional<FVector2D>{
        const auto* Args=FCommandLine::Get();
        for(const TCHAR* Required:{TEXT("game"),TEXT("unattended"),TEXT("RenderOffscreen"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioCoverage"),TEXT("StudioWaterWeatherWitness"),TEXT("SaveToUserDir")})
            if(!FParse::Param(Args,Required))return {};
        FString Directory,Mode;
        if(!FParse::Value(Args,TEXT("-UserDir="),Directory)||!FParse::Value(Args,TEXT("StudioWaterWeather="),Mode)||Directory.IsEmpty()||FPaths::IsRelative(Directory))return {};
        FPaths::NormalizeDirectoryName(Directory);
        const bool Sightline=FParse::Param(Args,TEXT("StudioWaterClearFilmSightline"));
        const FString Name=FPaths::GetCleanFilename(Directory);
        const bool ExactPrefix=Sightline?Name.StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-WaterClearFilm-")):Name.StartsWith(TEXT("WayfinderTest-Studio-Coverage-WaterAB-"));
        if(!FPaths::IsSamePath(FPaths::GetPath(Directory),TEXT("D:/UnwrittenLands/Tests"))||!ExactPrefix)return {};
        if(Sightline&&(!FParse::Param(Args,TEXT("StudioHanamiYoshinoTrial"))||!FParse::Param(Args,TEXT("StudioHanamiMappedV7"))||!FParse::Param(Args,TEXT("StudioHanamiWalk"))))return {};
        if(Mode==TEXT("calm"))return FVector2D::ZeroVector;
        if(Mode==TEXT("breeze"))return FVector2D(3.,1.);
        return {};
    }();
    return Approved;
}
}
#endif
