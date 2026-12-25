#include "StudioReviewedPreviewNative.h"
#include "../RunningBuild.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Modules/ModuleManager.h"
#include <array>
#include <string>

namespace WildwoodStudio {
bool ReviewedV2Requested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioLocalPreviewV2"));}
namespace {
using namespace ReviewedPreview;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// This source admits one implemented feature only. Expand deliberately when
// another actual owner adapter and same-binary evidence are available.
constexpr Mask Supported=Bit(Feature::MossColonies);
std::string Narrow(const FString& S){return TCHAR_TO_UTF8(*S);}
bool HexText(const FString& S,int32 Length){return Hex(Narrow(S),size_t(Length));}
FString DigestFile(const FString& Path,int64 Limit)
{
    const auto Size=IFileManager::Get().FileSize(*Path);
    if(Size<1||Size>Limit)return {};
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.Num()!=Size)return {};
    return FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num()).ToString().ToLower();
}
Mask ReadScope()
{
    const TCHAR* Args=FCommandLine::Get();
    FString Dir;
    if(!ReviewedV2Requested()||!FParse::Param(Args,TEXT("WildwoodStudioProject"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||
       FParse::Param(Args,TEXT("StudioLocalPreviewV1"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir))return PublicDefault;
    FPaths::NormalizeDirectoryName(Dir);
    const FString Root=TEXT("D:/UnwrittenLands");
    const FString Revision=Genesis::RunningBuild::Revision;
    if(!HexText(Revision,40)||!FPaths::IsSamePath(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()),Root/TEXT("WildwoodStudioV2Runtime")/Revision.Left(12)/TEXT("Project")))return PublicDefault;
    const bool Owner=FPaths::IsSamePath(Dir,Root/TEXT("StudioPlayerProfileV2"));
    const bool Fixture=FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-V2-"));
    if(Owner==Fixture||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir))return PublicDefault;
    const bool Menu=FParse::Param(Args,TEXT("WildwoodStudioReview")),Geo=FParse::Param(Args,TEXT("WildwoodStudioCoverage"));
    if(Menu&&Geo)return PublicDefault;
    if(Fixture&&!FPaths::GetCleanFilename(Dir).StartsWith(Geo?TEXT("WayfinderTest-Studio-V2-Coverage-"):TEXT("WayfinderTest-Studio-V2-Menu-")))return PublicDefault;
    const bool Review=Menu||Geo;
    const bool Test=FParse::Param(Args,TEXT("WaymarkTest")),Offscreen=FParse::Param(Args,TEXT("RenderOffscreen"));
    if((Owner&&(FApp::IsUnattended()||Review||Test||Offscreen))||(Fixture&&(!FApp::IsUnattended()||!Review||!Test||!Offscreen)))return PublicDefault;
    // Restrict every switch in this new private pathway. Existing V1 keeps its
    // independent scope. No experimental flag can widen the candidate mask.
    TArray<FString> Tokens,Switches;
    FCommandLine::Parse(Args,Tokens,Switches);
    const TArray<FString> Allowed={TEXT("game"),TEXT("WildwoodStudioProject"),TEXT("StudioLocalPreviewV2"),
        TEXT("SaveToUserDir"),TEXT("NoLiveCoding"),TEXT("NoAutoRecompile"),TEXT("NoP4"),TEXT("NoRestoreOpenAssets"),
        TEXT("NoSplash"),TEXT("Windowed"),TEXT("ForceRes"),TEXT("NoStartupMovies"),TEXT("NoSound"),TEXT("AudioRenderOffscreen"),
        TEXT("Unattended"),TEXT("RenderOffscreen"),TEXT("WaymarkTest"),TEXT("WildwoodStudioReview"),TEXT("WildwoodStudioCoverage"),
        TEXT("UserDir"),TEXT("ResX"),TEXT("ResY"),TEXT("AbsLog"),TEXT("StudioV2ManifestSHA1")};
    const TArray<FString> CommonWitnesses={TEXT("WayfinderReview"),TEXT("StudioSeatWitness"),TEXT("StudioGroundFootprintWitness"),TEXT("StudioGroundLifeWitness"),TEXT("StudioLightingReadback")};
    const TArray<FString> GeographyWitnesses={TEXT("StudioHydraulicWitness"),TEXT("StudioHydraulicCloseWitness")};
    const TArray<FString> MenuWitnesses={TEXT("WildwoodStudioCurtainReview")};
    // Only an already admitted disposable route may request these existing
    // read-only observations. The owner cannot carry a witness flag.
    TSet<FString> SeenKeys;
    for(const FString& S:Switches){
        FString Key,Value;
        if(!S.Split(TEXT("="),&Key,&Value))Key=S;
        const FString Lower=Key.ToLower();if(SeenKeys.Contains(Lower))return PublicDefault;SeenKeys.Add(Lower);
        const auto Matches=[&](const FString& A){return A.Equals(Key,ESearchCase::IgnoreCase);};
        const bool Observation=Fixture&&Value.IsEmpty()&&(CommonWitnesses.ContainsByPredicate(Matches)||
            (Geo&&GeographyWitnesses.ContainsByPredicate(Matches))||(Menu&&MenuWitnesses.ContainsByPredicate(Matches)));
        if(!Observation&&!Allowed.ContainsByPredicate(Matches))return PublicDefault;
    }
    if(Fixture){
        for(const FString& Flag:CommonWitnesses)if(!FParse::Param(Args,*Flag))return PublicDefault;
        for(const FString& Flag:(Geo?GeographyWitnesses:MenuWitnesses))if(!FParse::Param(Args,*Flag))return PublicDefault;
    }
    FString Expected;
    if(!FParse::Value(Args,TEXT("StudioV2ManifestSHA1="),Expected)||!HexText(Expected,40))return PublicDefault;
    const FString Manifest=FPaths::ProjectDir()/TEXT("StudioReviewedPreviewV2")/(Owner?TEXT("owner.manifest"):TEXT("fixture.manifest"));
    if(DigestFile(Manifest,4096)!=Expected)return PublicDefault;
    FString Body;
    if(!FFileHelper::LoadFileToString(Body,*Manifest)||Body.Len()>4096)return PublicDefault;
    TArray<FString> Lines;Body.ParseIntoArrayLines(Lines,false);
    // Only canonical, fixed fields, fixed ordering; no arbitrary paths or
    // flags in manifest. The launcher separately validates every SHA256,
    // exact candidate evidence, copy/asset seals and reviewed approval receipt.
    if(Lines.Num()!=11||Lines[0]!=TEXT("STUDIO_REVIEWED_PREVIEW_V2")||
       Lines[1]!=(Owner?TEXT("owner"):TEXT("fixture"))||Lines[2]!=Genesis::RunningBuild::Revision||Lines[7]!=TEXT("4"))return PublicDefault;
    const std::string Source=Narrow(Lines[2]),DLL=Narrow(Lines[3]),Copy=Narrow(Lines[5]),Assets=Narrow(Lines[6]);
    const Identity Exact{Source,DLL,Copy,Assets};
    if(!Exact.Valid()||!HexText(Lines[4],40))return PublicDefault;
    const FString ActualModule=FModuleManager::Get().GetModuleFilename(FName(TEXT("UnwrittenLands")));
    if(ActualModule.IsEmpty()||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(ActualModule),FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Binaries/Win64")))||
       DigestFile(ActualModule,512ll*1024*1024)!=Lines[4])return PublicDefault;
    const Candidate C{Exact,Supported};
    const Request R{Owner?Scope::OwnerV2:Scope::DisposableV2,true,false,false,true,true,FApp::IsUnattended(),Review};
    if(Fixture){
        if(Lines[8]!=TEXT("-")||Lines[9]!=TEXT("-")||Lines[10]!=TEXT("-")||!AdmitFixture(C,R))return PublicDefault;
        return Supported;
    }
    // Last three rows point to reviewed immutable route, geography and
    // approval receipts. The feature witness digest lives in the approval
    // row as "<visual digest>:<feature digest>".
    FString Visual,Proof;
    if(!Lines[10].Split(TEXT(":"),&Visual,&Proof))return PublicDefault;
    const std::string RouteReceipt=Narrow(Lines[8]),GeographyReceipt=Narrow(Lines[9]),Approval=Narrow(Visual),FeatureDigest=Narrow(Proof);
    const std::array<FeatureReceipt,1> Receipts{{{Feature::MossColonies,Exact,FeatureDigest,true}}};
    const Qualification Q{Exact,Supported,RouteReceipt,GeographyReceipt,Approval,true,true,true,true,8,std::span<const FeatureReceipt>(Receipts)};
    return AdmitOwner(C,R,Q);
}
#endif
}
ReviewedPreview::Mask ReviewedV2CommandMask()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const auto Mask=ReadScope();return Mask;
#else
    return ReviewedPreview::PublicDefault;
#endif
}
}
