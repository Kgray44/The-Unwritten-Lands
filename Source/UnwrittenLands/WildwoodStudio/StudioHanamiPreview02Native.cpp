#include "StudioHanamiPreview02Native.h"
#include "../RunningBuild.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Modules/ModuleManager.h"
#include <atomic>
namespace WildwoodStudio {
namespace {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
bool Preview02Hex(const FString& S,int32 N){
 if(S.Len()!=N)return false;bool Nonzero=false;
 for(TCHAR C:S){if(!((C>=TEXT('0')&&C<=TEXT('9'))||(C>=TEXT('a')&&C<=TEXT('f'))))return false;Nonzero|=C!=TEXT('0');}
 return Nonzero;
}
FString Preview02Digest(const FString& Path,int64 Limit){
 const auto N=IFileManager::Get().FileSize(*Path);TArray<uint8> B;
 if(N<1||N>Limit||!FFileHelper::LoadFileToArray(B,*Path)||B.Num()!=N)return {};
 return FSHA1::HashBuffer(B.GetData(),B.Num()).ToString().ToLower();
}
HanamiPreview02::Mask ReadPreview02(){
 using namespace HanamiPreview02;
 if(!HanamiPreview02Requested())return Off;
 const TCHAR* Args=FCommandLine::Get();FString Dir,Expected,Invalid;
 if(FParse::Value(Args,TEXT("StudioHanamiPreview02="),Invalid)||!FParse::Param(Args,TEXT("StudioHanamiPreview02"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir))return Off;
 FPaths::NormalizeDirectoryName(Dir);const FString Root=TEXT("D:/UnwrittenLands");
 const bool bOwnerProfile=FPaths::IsSamePath(Dir,Root/TEXT("StudioHanamiResearchProfiles/Hanami-PrivatePreview02-Owner"));
 const bool bFixtureProfile=FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests"))&&(FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-Preview02-"))||FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Review-Preview02-")));
 if(bOwnerProfile==bFixtureProfile||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir))return Off;
 const FString Revision=Genesis::RunningBuild::Revision;if(!Preview02Hex(Revision,40))return Off;
 FString Project=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()),Relocated=Root/TEXT("HanamiPrivatePreview02Runtime")/Revision.Left(12)/TEXT("Project");
 FPaths::NormalizeDirectoryName(Project);FPaths::NormalizeDirectoryName(Relocated);
 if(!FPaths::IsSamePath(Project,Relocated)&&(!bFixtureProfile||!FPaths::IsSamePath(Project,Root/TEXT("WildwoodStudioRuntime/a724ed927c96/Project"))))return Off;
 // Only base owner infrastructure and fixture-only observations, never a raw feature/arm.
 const TArray<FString> Required={TEXT("game"),TEXT("StudioHanamiPreview02"),TEXT("WildwoodStudioProject"),TEXT("SaveToUserDir"),TEXT("StudioCC0Production"),TEXT("WildwoodStudioGroundTrial"),TEXT("StudioSeatWitness"),TEXT("StudioBiomePopulationTrial")};
 const TArray<FString> Optional={TEXT("Windowed"),TEXT("ForceRes"),TEXT("NoSplash"),TEXT("NoLiveCoding"),TEXT("NoAutoRecompile"),TEXT("NoP4"),TEXT("NoRestoreOpenAssets"),TEXT("NoStartupMovies"),TEXT("NoSound")};
 const TArray<FString> FixtureOnly={TEXT("Unattended"),TEXT("RenderOffscreen"),TEXT("WaymarkTest"),TEXT("WildwoodStudioCoverage"),TEXT("WildwoodStudioReview"),TEXT("WayfinderReview"),TEXT("StudioHanamiWalk"),TEXT("StudioHydraulicWitness"),TEXT("StudioHydraulicCloseWitness"),TEXT("StudioGroundFootprintWitness"),TEXT("StudioGroundLifeWitness"),TEXT("StudioLightingReadback"),TEXT("WildwoodStudioCurtainReview"),TEXT("StudioHanamiPreview02TransformationMenu"),TEXT("StudioHanamiPreview02EyePair")};
 const TArray<FString> Valued={TEXT("UserDir"),TEXT("ResX"),TEXT("ResY"),TEXT("AbsLog"),TEXT("StudioHanamiPreview02ManifestSHA1")};
 TArray<FString> Tokens,Switches;FCommandLine::Parse(Args,Tokens,Switches);TSet<FString> Seen;
 for(const FString& S:Switches){FString Key,V;const bool HasValue=S.Split(TEXT("="),&Key,&V);if(!HasValue)Key=S;
  const FString Lower=Key.ToLower();const auto Has=[&](const TArray<FString>& A){return A.ContainsByPredicate([&](const FString& K){return K.Equals(Key,ESearchCase::IgnoreCase);});};
  const bool SurveyValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02Survey"),ESearchCase::IgnoreCase)&&(V==TEXT("forest")||V==TEXT("field"));
  const bool GroupValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02Grouped"),ESearchCase::IgnoreCase)&&(V==TEXT("control")||V==TEXT("composed")||V==TEXT("transformation")||V==TEXT("transformation-control"));
  if(Seen.Contains(Lower)||(HasValue?(!SurveyValue&&!GroupValue&&(!Has(Valued)||V.IsEmpty())):(!Has(Required)&&!Has(Optional)&&!(bFixtureProfile&&Has(FixtureOnly)))))return Off;
  Seen.Add(Lower);
 }
 for(const auto& Flag:Required)if(!Seen.Contains(Flag.ToLower()))return Off;
 if(bFixtureProfile){
  const bool Coverage=FParse::Param(Args,TEXT("WildwoodStudioCoverage")),Menu=FParse::Param(Args,TEXT("WildwoodStudioReview"));
  FString Survey,Group;
  if(Seen.Contains(TEXT("studiohanamipreview02eyepair"))&&((!Seen.Contains(TEXT("studiohanamipreview02survey"))&&!Seen.Contains(TEXT("studiohanamipreview02grouped")))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-EyePair-"))))return Off;
  if(FParse::Value(Args,TEXT("StudioHanamiPreview02Grouped="),Group)&&(!Coverage||FParse::Param(Args,TEXT("StudioHanamiWalk"))||
       FParse::Value(Args,TEXT("StudioHanamiPreview02Survey="),Survey)||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-Grouped-"))||
       !FParse::Param(Args,TEXT("StudioHydraulicWitness"))||!FParse::Param(Args,TEXT("StudioHydraulicCloseWitness"))))return Off;
  if(FParse::Value(Args,TEXT("StudioHanamiPreview02Survey="),Survey)&&(!Coverage||!FParse::Param(Args,TEXT("StudioHanamiWalk"))||!FPaths::GetCleanFilename(Dir).Contains(Survey==TEXT("field")?TEXT("-FieldSurvey-"):TEXT("-ForestSurvey-"))))return Off;
  if(!FParse::Param(Args,TEXT("WaymarkTest"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||Coverage==Menu||(!Coverage&&FParse::Param(Args,TEXT("StudioHanamiWalk")))||
     !FPaths::GetCleanFilename(Dir).StartsWith(Coverage?TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-Preview02-"):TEXT("WayfinderTest-Studio-Review-Preview02-")))return Off;
 }
 FString Log;if(FParse::Value(Args,TEXT("AbsLog="),Log)&&(!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Log),Dir)||FPaths::GetExtension(Log)!=TEXT("log")))return Off;
 if(!FParse::Value(Args,TEXT("StudioHanamiPreview02ManifestSHA1="),Expected)||!Preview02Hex(Expected,40))return Off;
 const FString Manifest=Dir/TEXT("HanamiPreview02.manifest");FString Body;
 if(Preview02Digest(Manifest,4096)!=Expected||!FFileHelper::LoadFileToString(Body,*Manifest))return Off;
 TArray<FString> Lines;Body.ParseIntoArrayLines(Lines,false);
 // Exact full40 source, SHA1 loaded module, exact copy/content SHA256, decimal mask,
 // then actual combined qualification and owner review digests (fixture uses "-").
 if(Lines.Num()!=9||Lines[0]!=TEXT("HANAMI_PRIVATE_PREVIEW02")||Lines[1]!=(bOwnerProfile?TEXT("owner"):TEXT("fixture"))||Lines[2]!=Revision||!Preview02Hex(Lines[3],40)||!Preview02Hex(Lines[4],64)||!Preview02Hex(Lines[5],64))return Off;
 const FString Module=FModuleManager::Get().GetModuleFilename(FName(TEXT("UnwrittenLands")));
 const bool SameDLL=!Module.IsEmpty()&&FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Module),Project/TEXT("Binaries/Win64"))&&Preview02Digest(Module,512ll*1024*1024)==Lines[3];
 const Mask Requested=Lines[6]==TEXT("15")?Composed:Lines[6]==TEXT("1")?Control:Lines[6]==TEXT("399")?Transformation:Lines[6]==TEXT("257")?TransformationControl:Off;
 FString GroupMode;if(FParse::Value(Args,TEXT("StudioHanamiPreview02Grouped="),GroupMode)&&(!bFixtureProfile||
    !((GroupMode==TEXT("control")&&Requested==Control)||(GroupMode==TEXT("composed")&&Requested==Composed)||(GroupMode==TEXT("transformation")&&Requested==Transformation)||(GroupMode==TEXT("transformation-control")&&Requested==TransformationControl))))return Off;
 const bool TransformationMenu=FParse::Param(Args,TEXT("StudioHanamiPreview02TransformationMenu"));
 // Exactly one additional real menu fixture for the final composition. Never
 // a group/survey run and never a raw feature or an owner profile.
 if(TransformationMenu){
     FString Survey;
     if(!bFixtureProfile||Requested!=Transformation||!GroupMode.IsEmpty()||
        FParse::Value(Args,TEXT("StudioHanamiPreview02Survey="),Survey)||
        !FParse::Param(Args,TEXT("WildwoodStudioReview"))||FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||
        FParse::Param(Args,TEXT("StudioHanamiWalk"))||
        !FPaths::GetCleanFilename(Dir).Contains(TEXT("-TransformationMenu-"),ESearchCase::CaseSensitive))return Off;
 }else if((Requested==Transformation||Requested==TransformationControl)&&(!bFixtureProfile||GroupMode!=(Requested==Transformation?TEXT("transformation"):TEXT("transformation-control"))))return Off;
 // bOwnerProfile manifests are produced ONLY by the official external exact-candidate
 // review/launcher after combined native visual/route/physical proof. No owner
 // receipt can be produced by this native source or a fixture profile.
 bool Reviewed=false;
 if(bOwnerProfile&&Preview02Hex(Lines[7],64)&&Preview02Hex(Lines[8],40)){
  // Root-reviewed launcher must validate actual menu/full8/combined pair,
  // pacing and owner visual acceptance before authoring this exact sidecar.
  // Native independently binds sidecar bytes and same module/profile identity.
  const FString Approval=Dir/TEXT("HanamiPreview02-owner-review.manifest");FString ApprovalText;
  if(Preview02Digest(Approval,4096)==Lines[8]&&FFileHelper::LoadFileToString(ApprovalText,*Approval)){
   TArray<FString> ReviewedRows;ApprovalText.ParseIntoArrayLines(ReviewedRows,false);
   Reviewed=ReviewedRows.Num()==12&&ReviewedRows[0]==TEXT("HANAMI_PREVIEW02_VERIFIED_OWNER_RESEARCH")&&
      ReviewedRows[1]==Lines[2]&&ReviewedRows[2]==Lines[3]&&ReviewedRows[3]==Lines[4]&&ReviewedRows[4]==Lines[5]&&
      ReviewedRows[5]==Lines[6]&&ReviewedRows[6]==Lines[7]&&Preview02Hex(ReviewedRows[7],64)&&Preview02Hex(ReviewedRows[8],64)&&
      Preview02Hex(ReviewedRows[9],64)&&Preview02Hex(ReviewedRows[10],64)&&Preview02Hex(ReviewedRows[11],64);
  }
 }
 if(bFixtureProfile&&(Lines[7]!=TEXT("-")||Lines[8]!=TEXT("-")))return Off;
 const Mask Admitted=Admit({bOwnerProfile?HanamiPreview02::Owner:HanamiPreview02::Fixture,Requested,true,true,true,true,FApp::IsUnattended(),false,SameDLL,Reviewed});
 if(Admitted)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02 admitted=%u fixture=%d owner=%d publication=0"),Admitted,int32(bFixtureProfile),int32(bOwnerProfile));
 return Admitted;
}
#endif
}
HanamiPreview02::Mask HanamiPreview02Mask(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 static const auto Admitted=ReadPreview02();return Admitted;
#else
 return HanamiPreview02::Off;
#endif
}
namespace {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
std::atomic<unsigned>& Preview02PhaseOwner(){static std::atomic<unsigned> Stage{unsigned(HanamiPreview02::GroupPhase::Long)};return Stage;}
bool Preview02HasGroup(){
    if(!FApp::IsUnattended()||!HanamiPreview02Scope())return false;
    static const bool Group=[](){FString Value;return FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02Grouped="),Value)&&(Value==TEXT("control")||Value==TEXT("composed")||Value==TEXT("transformation")||Value==TEXT("transformation-control"));}();
    return Group;
}
#endif
}
HanamiPreview02::GroupPhase HanamiPreview02GroupPhase(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    return Preview02HasGroup()?HanamiPreview02::GroupPhase(Preview02PhaseOwner().load()):HanamiPreview02::GroupPhase::None;
#else
    return HanamiPreview02::GroupPhase::None;
#endif
}
bool HanamiPreview02StartGrouped(uint64 Frame){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(!IsInGameThread()||!Preview02HasGroup())return false;
    static bool Started=false;if(!Started){Started=true;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_GROUP_START phase=1 mask=%u frame=%llu single_world=1 release=0"),HanamiPreview02Mask(),Frame);}
    return true;
#else
    (void)Frame;return false;
#endif
}
bool HanamiPreview02AdvanceGrouped(HanamiPreview02::GroupPhase Expected,uint64 Frame){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(!IsInGameThread()||!Preview02HasGroup())return false;
    const auto Next=HanamiPreview02::NextGroupPhase(HanamiPreview02Mask(),Expected);
    if(Next==HanamiPreview02::GroupPhase::None)return false;
    unsigned Stage=unsigned(Expected);if(!Preview02PhaseOwner().compare_exchange_strong(Stage,unsigned(Next)))return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_GROUP_ADVANCE from=%u to=%u frame=%llu actual_prior_pass=1 release=0"),unsigned(Expected),unsigned(Next),Frame);
    return true;
#else
    (void)Expected;(void)Frame;return false;
#endif
}
}
