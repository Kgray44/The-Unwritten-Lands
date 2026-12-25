#pragma once
#include "CoreMinimal.h"
#include "Misc/Parse.h"

namespace WildwoodStudio::SlopeSequence
{
// Plus-separated canonical integer list; never interpret an absent flag as a trial.
inline bool Parse(const TCHAR* Args,TArray<int32>& Modes,bool& Requested)
{
    FString Raw;
    const FString Command(Args);const FString Key(TEXT("StudioSlopeDiagnosticSequence="));
    const int32 Position=Command.Find(Key,ESearchCase::IgnoreCase);
    Requested=Position!=INDEX_NONE;
    Modes.Reset();
    if(!Requested)return true;
    if(Command.Find(Key,ESearchCase::IgnoreCase,ESearchDir::FromStart,Position+Key.Len())!=INDEX_NONE||
        !FParse::Value(Args,*Key,Raw))return false;
    TArray<FString> Parts;Raw.ParseIntoArray(Parts,TEXT("+"),false);
    if(Parts.Num()<2||Parts.Num()>13)return false;
    for(const FString& Part:Parts){
        int32 Mode=-1;
        if(!LexTryParseString(Mode,*Part)||Mode<0||Mode>12||Part!=FString::FromInt(Mode)||Modes.Contains(Mode))return false;
        Modes.Add(Mode);
    }
    return Modes[0]==0;
}
inline bool Scope(const TCHAR* Args,const FString& ProfileName,int32 StartupMode)
{
    for(const TCHAR* Flag:{TEXT("StudioTransportSequence"),TEXT("StudioWaterGustSeries"),TEXT("StudioGroundAccentMacro"),
        TEXT("StudioGroundTransmissionWitness"),TEXT("StudioDirectKeyWitness"),TEXT("StudioHighlightContrastWitness"),
        TEXT("StudioTemporal1600"),TEXT("StudioGroundWetFilmWitness"),TEXT("StudioGroundWetFilmTrial"),
        TEXT("StudioGroundArtTrial"),TEXT("StudioTileableRockTrial"),TEXT("StudioTileableRockWitness"),TEXT("StudioSlopePockets"),TEXT("StudioRockShelfReliefTrial"),
        TEXT("StudioHydraulicWitness"),TEXT("StudioCanopyTransect"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3")})
        if(FParse::Param(Args,Flag))return false;
    return StartupMode==0&&ProfileName.StartsWith(TEXT("WayfinderTest-Studio-Coverage-SteepSlope-Diagnostic-Sequence-"))&&
        FParse::Param(Args,TEXT("StudioSlopeFaceWitness"))&&FParse::Param(Args,TEXT("StudioSeatWitness"));
}
}
