#pragma once
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiAttendedPreviewPrivate.h")
#include "StudioHanamiAttendedPreviewPrivate.h"
#define STUDIO_HANAMI_ATTENDED_PIN 1
#else
#define STUDIO_HANAMI_ATTENDED_PIN 0
#endif
namespace WildwoodStudio {
inline constexpr TCHAR HanamiAttendedOption[]=TEXT("HanamiPrivatePreview01");
inline bool HanamiAttendedPreviewRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiAttendedPreview"));}
inline bool HanamiAttendedPreviewCommandScope()
{
#if STUDIO_HANAMI_ATTENDED_PIN
    // The private header is generated only after actual visual/performance
    // review; ordinary public source intentionally has no approval.
    static const bool Approved=[](){
        const TCHAR* Args=FCommandLine::Get();FString Dir,Value,EV,Transport;float Exposure=0.f;
        if(!HanamiAttendedPreviewRequested()||FApp::IsUnattended()||!HanamiAttendedPrivate::ApprovedResearch||
           !FParse::Value(Args,TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir))return false;
        FPaths::NormalizeDirectoryName(Dir);FString Project=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());FPaths::NormalizeDirectoryName(Project);
        const bool V9=FParse::Param(Args,TEXT("StudioHanamiMeadowV9")),C=FParse::Param(Args,TEXT("StudioHanamiThe8CResearch"));
        const bool Irregular=FParse::Param(Args,TEXT("StudioHanamiMeadowIrregular")),Stable=FParse::Param(Args,TEXT("StudioHanamiStableStreamPacing"));
        if(V9!=HanamiAttendedPrivate::ApprovedV9Meadow||((C||Irregular)&&!V9)||C!=HanamiAttendedPrivate::ApprovedCResearch||Irregular!=HanamiAttendedPrivate::ApprovedIrregularMeadow||Stable!=HanamiAttendedPrivate::ApprovedStableStreamPacing||!FPaths::IsSamePath(Project,TEXT("D:/UnwrittenLands/WildwoodStudioRuntime/4c4c6c07dada/Project")))return false;
        const FString Root=TEXT("D:/UnwrittenLands/StudioHanamiResearchProfiles");
        FString Name=TEXT("Hanami-SpringFloor-V8Habitat");
        if(V9)Name+=TEXT("-V9Meadow");
        if(C)Name+=TEXT("-CResearch");if(Irregular)Name+=TEXT("-IrregularMeadow");if(Stable)Name+=TEXT("-StableStream");Name+=TEXT("-Owner01");
        if(!FPaths::IsSamePath(Dir,Root/Name)||!FPaths::IsSamePath(FPaths::GetPath(Dir),Root))return false;
        const TArray<FString> Required={TEXT("game"),TEXT("StudioHanamiAttendedPreview"),TEXT("WildwoodStudioProject"),TEXT("SaveToUserDir"),TEXT("StudioCC0Production"),TEXT("WildwoodStudioGroundTrial"),TEXT("StudioSeatWitness"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioHanamiYoshinoTrial"),TEXT("StudioHanamiMappedV7"),TEXT("StudioHanamiSpringHabitatV8"),TEXT("StudioHanamiNaturalPassageTrial"),TEXT("StudioHanamiIndyAdultTrial"),TEXT("StudioHanamiSpringFloorTrial"),TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioReferenceVolume"),TEXT("StudioLightingReadback")};
        TArray<FString> Tokens,Switches;FCommandLine::Parse(Args,Tokens,Switches);
        const TArray<FString> Valued={TEXT("UserDir"),TEXT("StudioLightTransport"),TEXT("StudioFixedEV"),TEXT("ResX"),TEXT("ResY"),TEXT("ABSLOG")};
        const TArray<FString> Optional={TEXT("StudioHanamiMeadowV9"),TEXT("StudioHanamiThe8CResearch"),TEXT("StudioHanamiMeadowIrregular"),TEXT("StudioHanamiStableStreamPacing"),TEXT("Windowed"),TEXT("ForceRes"),TEXT("NoSplash")};
        TSet<FString> Seen;
        for(const FString& S:Switches){FString Key,V;const bool HasValue=S.Split(TEXT("="),&Key,&V);if(!HasValue)Key=S;const FString Lower=Key.ToLower();
            const auto Has=[&](const TArray<FString>& L){return L.ContainsByPredicate([&](const FString& A){return A.Equals(Key,ESearchCase::IgnoreCase);});};
            if(Seen.Contains(Lower)||(HasValue?(!Has(Valued)||V.IsEmpty()):(!Has(Required)&&!Has(Optional))))return false;
            Seen.Add(Lower);
        }
        for(const FString& F:Required)if(!Seen.Contains(F.ToLower()))return false;
        if(!FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
           !FParse::Value(Args,TEXT("StudioFixedEV="),EV)||!LexTryParseString(Exposure,*EV)||!FMath::IsNearlyEqual(Exposure,-4.614979f,.0001f))return false;
        // Never direct logging into another user profile; optional log must
        // live under the exact isolated profile.
        FString Log;if(FParse::Value(Args,TEXT("ABSLOG="),Log)&&(!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Log),Dir)||FPaths::GetExtension(Log)!=TEXT("log")))return false;
        TArray<uint8> Bytes;const TCHAR* Pin=HanamiAttendedPrivate::ReceiptSHA1;
        if(!Pin||FCString::Strlen(Pin)!=40||!FFileHelper::LoadFileToArray(Bytes,*(Dir/TEXT("StudioHanamiAttendedPreviewReceipt.json")))||Bytes.IsEmpty()||Bytes.Num()>1024*1024)return false;
        uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);
        return BytesToHex(Digest,20).Equals(Pin,ESearchCase::IgnoreCase);
    }();
    return Approved;
#else
    return false;
#endif
}
}
