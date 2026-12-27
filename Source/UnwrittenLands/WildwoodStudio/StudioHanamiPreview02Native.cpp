#include "StudioHanamiPreview02Native.h"
#include "StudioHanamiCompoundArtContract.h"
#include "../RunningBuild.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Modules/ModuleManager.h"
#include <atomic>
#if __has_include("StudioHanamiPreview04OwnerPrivate.h")
#include "StudioHanamiPreview04OwnerPrivate.h"
#else
namespace WildwoodStudio::HanamiPreview04Private { inline constexpr TCHAR DecisionSHA1[]=TEXT(""); }
#endif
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
bool ReadPreview04Owner(){
 using namespace HanamiPreview02;
 if(!HanamiPreview04Requested())return false;
 const TCHAR* Args=FCommandLine::Get();FString Dir,Expected,Invalid,Log;
 const auto Reject=[](const TCHAR* Why){UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_PREVIEW04_OWNER_REJECT reason=%s"),Why);return false;};
 if(FApp::IsUnattended()||IsRunningCommandlet()||FParse::Value(Args,TEXT("StudioHanamiPreview04="),Invalid)||!FParse::Param(Args,TEXT("StudioHanamiPreview04"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir))return Reject(TEXT("attended_exact_scope"));
 FPaths::NormalizeDirectoryName(Dir);
 const FString Root=TEXT("D:/UnwrittenLands");
 if(!FPaths::IsSamePath(Dir,Root/TEXT("StudioHanamiResearchProfiles/Hanami-PrivatePreview04-Owner"))||
    !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir))return Reject(TEXT("isolated_profile"));
 FString Project=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());FPaths::NormalizeDirectoryName(Project);
 if(!FPaths::IsSamePath(Project,Root/TEXT("HanamiPrivatePreview04Runtime")/FString(Genesis::RunningBuild::Revision).Left(12)/TEXT("Project")))return Reject(TEXT("exact_frozen_runtime"));
 const TArray<FString> Required={TEXT("game"),TEXT("StudioHanamiPreview04"),TEXT("WildwoodStudioProject"),TEXT("SaveToUserDir"),TEXT("StudioCC0Production"),TEXT("WildwoodStudioGroundTrial"),TEXT("StudioSeatWitness"),TEXT("StudioBiomePopulationTrial")};
 const TArray<FString> Optional={TEXT("Windowed"),TEXT("ForceRes"),TEXT("NoSplash"),TEXT("NoLiveCoding"),TEXT("NoAutoRecompile"),TEXT("NoP4"),TEXT("NoRestoreOpenAssets"),TEXT("NoStartupMovies"),TEXT("StudioHanamiPreview04Smoke")};
 const TArray<FString> Valued={TEXT("UserDir"),TEXT("ResX"),TEXT("ResY"),TEXT("AbsLog"),TEXT("StudioHanamiPreview04ManifestSHA1")};
 TArray<FString> Tokens,Switches;FCommandLine::Parse(Args,Tokens,Switches);TSet<FString> Seen;
 for(const FString& S:Switches){
  FString Key,V;const bool HasValue=S.Split(TEXT("="),&Key,&V);if(!HasValue)Key=S;
  const FString Lower=Key.ToLower();const auto Has=[&](const TArray<FString>& A){return A.ContainsByPredicate([&](const FString& K){return K.Equals(Key,ESearchCase::IgnoreCase);});};
  if(Seen.Contains(Lower)||(HasValue?(!Has(Valued)||V.IsEmpty()):(!Has(Required)&&!Has(Optional))))return Reject(TEXT("owner_switch_scope"));
  Seen.Add(Lower);
 }
 for(const auto& Flag:Required)if(!Seen.Contains(Flag.ToLower()))return Reject(TEXT("owner_required_switch"));
 if(FParse::Value(Args,TEXT("AbsLog="),Log)&&(!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Log),Dir)||FPaths::GetExtension(Log)!=TEXT("log")))return Reject(TEXT("isolated_log"));
 const FString Revision=Genesis::RunningBuild::Revision;
 if(!Preview02Hex(Revision,40)||!Preview02Hex(HanamiPreview04Private::DecisionSHA1,40)||!FParse::Value(Args,TEXT("StudioHanamiPreview04ManifestSHA1="),Expected)||!Preview02Hex(Expected,40))return Reject(TEXT("private_review_missing"));
 const FString Manifest=Dir/TEXT("HanamiPreview04.manifest");FString Body;
 if(Preview02Digest(Manifest,4096)!=Expected||!FFileHelper::LoadFileToString(Body,*Manifest))return Reject(TEXT("manifest_digest"));
 TArray<FString> Lines;Body.ParseIntoArrayLines(Lines,false);
 if(Lines.Num()!=9||Lines[0]!=TEXT("HANAMI_PRIVATE_PREVIEW04_REVIEWED_OWNER")||Lines[1]!=Revision||!Preview02Hex(Lines[2],40)||!Preview02Hex(Lines[3],64)||Lines[4]!=TEXT("6dce4aeef9481034e5c407a3cc8127b493a815cffebb3d1279abce1997098e75")||Lines[5]!=TEXT("2447")||Lines[6]!=HanamiPreview04Private::DecisionSHA1||!Preview02Hex(Lines[7],64)||!Preview02Hex(Lines[8],40))return Reject(TEXT("manifest_rows"));
 const FString Decision=Dir/TEXT("HanamiPreview04-reviewed-research.json");if(Preview02Digest(Decision,65536)!=Lines[6])return Reject(TEXT("compiled_review_decision"));
 if(Preview02Digest(FPaths::GetPath(Project)/TEXT("studio-copy.json"),16ll*1024*1024)!=Lines[8]||Preview02Digest(Project/TEXT("Content/Foundry/StudioTerrain/HanamiGroundAntiRepeat3m/M_HanamiGroundAntiRepeat3m.uasset"),1024*1024)!=TEXT("400aff532ae055c67a9c94a7de98ad9e694036f9")||Preview02Digest(Project/TEXT("Content/Foundry/StudioTerrain/HanamiRockMossFinish/M_HanamiRockMossFinish.uasset"),1024*1024)!=TEXT("820f4f9fc120702834820da5964c5a70c254ca4b"))return Reject(TEXT("frozen_copy_and_material_identity"));
 const FString Module=FModuleManager::Get().GetModuleFilename(FName(TEXT("UnwrittenLands")));
 const bool SameDLL=!Module.IsEmpty()&&FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Module),Project/TEXT("Binaries/Win64"))&&Preview02Digest(Module,512ll*1024*1024)==Lines[2];
 const bool AdmitOwner=Admit({Owner04,GroundGuildCandidate,true,true,true,true,false,false,SameDLL,true})==GroundGuildCandidate;
 if(!AdmitOwner)return Reject(TEXT("module_identity"));
 UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW04_OWNER admitted=2447 same_module=1 reviewed=1 new_grass=1 follow_grass=1 natural_inlet=1 meadow_relief=1 rock_moss=1 live_calibrated=1 bracken_d=0 no_save=1 live_climate=1 fixture=0 publication=0"));
 return true;
}
HanamiPreview02::Mask ReadPreview02(){
 using namespace HanamiPreview02;
 if(HanamiPreview04Requested())return HanamiPreview04Owner()?GroundGuildCandidate:Off;
 if(!HanamiPreview02Requested())return Off;
 const TCHAR* Args=FCommandLine::Get();FString Dir,Expected,Invalid;
 const bool AbsoluteProfile=FParse::Value(Args,TEXT("UserDir="),Dir)&&!FPaths::IsRelative(Dir);
 if(AbsoluteProfile){FPaths::NormalizeDirectoryName(Dir);}
 const FString Root=TEXT("D:/UnwrittenLands");
 const bool bOwnerProfile=AbsoluteProfile&&FPaths::IsSamePath(Dir,Root/TEXT("StudioHanamiResearchProfiles/Hanami-PrivatePreview02-Owner"));
 const bool bFixtureProfile=AbsoluteProfile&&FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests"))&&(FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-Preview02-"))||FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Review-Preview02-")));
 const bool DisposableFailFast=bFixtureProfile&&!bOwnerProfile&&FApp::IsUnattended()&&FParse::Param(Args,TEXT("SaveToUserDir"))&&FParse::Param(Args,TEXT("WaymarkTest"))&&FParse::Param(Args,TEXT("RenderOffscreen"));
 const auto Reject=[DisposableFailFast](const TCHAR* Reason)->Mask{
  UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_PREVIEW02_ADMISSION REJECT reason=%s disposable_fail_fast=%d"),Reason,int32(DisposableFailFast));
  if(DisposableFailFast){FPlatformMisc::RequestExitWithStatus(false,1);}
  return Off;};
 if(FParse::Value(Args,TEXT("StudioHanamiPreview02="),Invalid)||!FParse::Param(Args,TEXT("StudioHanamiPreview02"))||!AbsoluteProfile)return Reject(TEXT("scope_flags"));
 if(bOwnerProfile==bFixtureProfile||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir)){UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_PREVIEW02_ADMISSION owner_profile=%d fixture_profile=%d saved_under_profile=%d"),int32(bOwnerProfile),int32(bFixtureProfile),int32(FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir)));return Reject(TEXT("profile_directory_or_saved_scope"));}
 const FString Revision=Genesis::RunningBuild::Revision;if(!Preview02Hex(Revision,40))return Reject(TEXT("revision_not_full40"));
 FString Project=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()),Relocated=Root/TEXT("HanamiPrivatePreview02Runtime")/Revision.Left(12)/TEXT("Project");
 FPaths::NormalizeDirectoryName(Project);FPaths::NormalizeDirectoryName(Relocated);
 const bool RetiredExperimental=DisposableFailFast&&FPaths::IsSamePath(Project,Root/TEXT("WildwoodStudioV2Runtime/b904c3acad5e/Project"));
 const bool AggregateVisualNamed=bFixtureProfile&&FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronAggregateOptical-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool AggregateNamed=AggregateVisualNamed||(bFixtureProfile&&FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronAggregate-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive));
 const bool ShelfNamed=bFixtureProfile&&FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronShelf-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool CompoundRefNamed=bFixtureProfile&&FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterRef-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool CompoundAggregateVisualNamed=bFixtureProfile&&FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterPacketOptical-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool CompoundPacketNamed=CompoundAggregateVisualNamed||(bFixtureProfile&&FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterPacket-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive));
 const bool CompoundNamed=bFixtureProfile&&(FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompound-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||CompoundRefNamed||CompoundPacketNamed);
 const bool WideRefNamed=bFixtureProfile&&FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WideLowWaterRef-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool WidePacketNamed=bFixtureProfile&&FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WideLowWaterPacket-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool WideNamed=bFixtureProfile&&(FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WideLow-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||WideRefNamed||WidePacketNamed);
 const bool PacketRefNamed=bFixtureProfile&&(FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WaterRef-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||WideRefNamed||CompoundRefNamed);
 const bool PacketCandidateNamed=bFixtureProfile&&(FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WaterPacket-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||WidePacketNamed||CompoundPacketNamed);
 const bool PacketNamed=PacketRefNamed||PacketCandidateNamed;
 const bool ApronNamed=bFixtureProfile&&(FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||PacketNamed||WideNamed||AggregateNamed||ShelfNamed||CompoundNamed);
 const bool CarpetBankNamed=bFixtureProfile&&(ApronNamed||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBank-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive));
 // Both exact compact fixtures share the existing physical/renderer base. Only the new fixture may admit the mantle.
 const bool SurfaceRiparianNamed=bFixtureProfile&&(CarpetBankNamed||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtSurfaceRiparian-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive));
 if(SurfaceRiparianNamed&&!RetiredExperimental)return Reject(TEXT("surface_riparian_exact_disposable_runtime_only"));
 if(!FPaths::IsSamePath(Project,Relocated)&&(!bFixtureProfile||(!FPaths::IsSamePath(Project,Root/TEXT("WildwoodStudioRuntime/a724ed927c96/Project"))&&!RetiredExperimental)))return Reject(TEXT("project_directory"));
 // Only base owner infrastructure and fixture-only observations, never a raw feature/arm.
 const TArray<FString> Required={TEXT("game"),TEXT("StudioHanamiPreview02"),TEXT("WildwoodStudioProject"),TEXT("SaveToUserDir"),TEXT("StudioCC0Production"),TEXT("WildwoodStudioGroundTrial"),TEXT("StudioSeatWitness"),TEXT("StudioBiomePopulationTrial")};
 const TArray<FString> Optional={TEXT("Windowed"),TEXT("ForceRes"),TEXT("NoSplash"),TEXT("NoLiveCoding"),TEXT("NoAutoRecompile"),TEXT("NoP4"),TEXT("NoRestoreOpenAssets"),TEXT("NoStartupMovies"),TEXT("NoSound")};
 const TArray<FString> FixtureOnly={TEXT("Unattended"),TEXT("RenderOffscreen"),TEXT("WaymarkTest"),TEXT("WildwoodStudioCoverage"),TEXT("WildwoodStudioReview"),TEXT("WayfinderReview"),TEXT("StudioHanamiWalk"),TEXT("StudioHydraulicWitness"),TEXT("StudioHydraulicCloseWitness"),TEXT("StudioGroundFootprintWitness"),TEXT("StudioGroundLifeWitness"),TEXT("StudioLightingReadback"),TEXT("WildwoodStudioCurtainReview"),TEXT("StudioHanamiPreview02TransformationMenu"),TEXT("StudioHanamiPreview02EyePair"),TEXT("StudioHanamiPreview02ColdPlanning"),TEXT("StudioHanamiPreview02ColdStartWitness"),TEXT("StudioHanamiPreview02AsyncRoute"),TEXT("StudioHanamiPreview02DryValleyWitness"),TEXT("StudioHanamiPreview02ContinuousDryValley"),TEXT("StudioHanamiPreview02GeoTriage"),TEXT("StudioHanamiPreview02OpticalTriage"),TEXT("StudioHanamiPreview02LandscapeGeoTriage"),TEXT("StudioHanamiPreview02CoherentGeology"),TEXT("StudioHanamiPreview02RichVisual"),TEXT("StudioHanamiPreview02MappedWoodland"),TEXT("StudioHanamiPreview02SolarSpectrum"),TEXT("StudioHanamiPreview02TerrainRaw"),TEXT("StudioHanamiPreview02SharedSward"),TEXT("StudioHanamiPreview02SharedSwardFollow"),TEXT("StudioHanamiPreview02MeadowStripReadback"),TEXT("StudioHanamiPreview02RichMapComposite"),TEXT("StudioHanamiPreview02BrackenD"),TEXT("StudioHanamiPreview02MappedRichPhoto"),TEXT("StudioHanamiPreview02MeadowRelief"),TEXT("StudioHanamiPreview02NaturalInletBanks"),TEXT("StudioHanamiPreview02CompositeCalibrated"),TEXT("StudioHanamiPreview02OakMargin"),TEXT("StudioHanamiPreview02DryBranches"),TEXT("StudioHanamiPreview02TravelGrassStock"),TEXT("StudioHanamiPreview02LowLeafStock"),TEXT("StudioHanamiPreview02PetalGap"),TEXT("StudioHanamiPreview02DetachedPetals"),TEXT("StudioHanamiPreview02DetachedPetalsFuller"),TEXT("StudioHanamiPreview02ArtOverhaul"),TEXT("StudioHanamiPreview02CalibratedForestEye"),TEXT("StudioHanamiPreview02SoilMantle"),TEXT("StudioHanamiPreview02NaturalDryLandforms"),TEXT("StudioHanamiPreview02DielectricWater"),TEXT("StudioHanamiPreview02PetalDepositUndercoat"),TEXT("StudioHanamiPNConnectedInfill"),TEXT("StudioHanamiPreview02CanopyPassage"),TEXT("StudioHanamiPreview02LeafColorTransfer"),TEXT("StudioHanamiPreview02PhysicalMicroClasts"),TEXT("StudioHanamiWildGrassFar"),TEXT("StudioHanamiWildGrassLowSward"),TEXT("StudioHanamiOuterCanopyStock"),TEXT("StudioHanamiOuterCanopyLODStudy"),TEXT("StudioHanamiPreview02LivingMeadowContinuity"),TEXT("StudioHanamiPreview02StockCanopyCamera"),TEXT("StudioHanamiPreview02SedimentContour"),TEXT("StudioHanamiWildGrassTallOpenStock"),TEXT("StudioHanamiPreview02ArtLocalWater"),TEXT("StudioHanamiPreview02LivingSurfaceRoles"),TEXT("StudioHanamiPreview02HumanLandforms"),TEXT("StudioHanamiPreview02ForestSoilMicrorelief"),TEXT("StudioHanamiPreview02CrownAirFresh"),TEXT("StudioHanamiPreview02CrownAirLOD"),TEXT("StudioHanamiPreview02CrownAirCurtain"),TEXT("StudioHanamiFrameAttribution"),TEXT("StudioHanamiPreview02CrownAirRaster"),TEXT("StudioHanamiPreview02SharedCanopyAir"),TEXT("StudioHanamiPreview02ArtOpenSubstrate"),TEXT("StudioHanamiShoreSmall008Witness"),TEXT("StudioHanamiPreview02TerrainGeomorphology"),TEXT("StudioHanamiPreview02BankCutbanks"),TEXT("StudioHanamiPreview02ArtCoherentOpenSubstrate"),TEXT("StudioHanamiShoreDepositBands"),TEXT("StudioHanamiPreview02CrownFallUndercoat"),TEXT("StudioHanamiWildGrassHighArea"),TEXT("StudioHanamiPreview02FreshwaterScattering"),TEXT("StudioHanamiPreview02FloorAssemblies"),TEXT("StudioHanamiPreview02ShoreMorphology"),TEXT("StudioHanamiWildGrassSettledPrefix")};
 // Optional bits are fixed by index: plume=1, vertex meadow=2, broad rosettes=4, fine ecotone=8, riparian nomination=16.
 const TArray<FString> SurfaceRiparianOptional={TEXT("StudioHanamiPreview02CrownAirPlume"),TEXT("StudioHanamiPreview02VertexLivingMeadow"),TEXT("StudioHanamiPNBroadRosettes"),TEXT("StudioHanamiPNFineEcotone"),TEXT("StudioHanamiRiparianNomination")};
 const TArray<FString> Valued={TEXT("UserDir"),TEXT("ResX"),TEXT("ResY"),TEXT("AbsLog"),TEXT("StudioHanamiPreview02ManifestSHA1"),TEXT("StudioHanamiPreview02AntiRepeat"),TEXT("StudioHanamiPreview02AntiRepeat3m"),TEXT("StudioHanamiPreview02RockMossFinish")};
 TArray<FString> Tokens,Switches;FCommandLine::Parse(Args,Tokens,Switches);TSet<FString> Seen;
 for(const FString& S:Switches){FString Key,V;const bool HasValue=S.Split(TEXT("="),&Key,&V);if(!HasValue)Key=S;
  const FString Lower=Key.ToLower();const auto Has=[&](const TArray<FString>& A){return A.ContainsByPredicate([&](const FString& K){return K.Equals(Key,ESearchCase::IgnoreCase);});};
  const bool SurveyValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02Survey"),ESearchCase::IgnoreCase)&&(V==TEXT("forest")||V==TEXT("field"));
  const bool SubstrateValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02TerrainSubstrate"),ESearchCase::IgnoreCase)&&(V==TEXT("reference")||V==TEXT("candidate"));
  const bool PhotometricValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02Photometric"),ESearchCase::IgnoreCase)&&(V==TEXT("reference")||V==TEXT("calibrated"));
  const bool CompositeValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02WorldComposite"),ESearchCase::IgnoreCase)&&(V==TEXT("reference")||V==TEXT("candidate"));
  const bool PassageValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02Passage"),ESearchCase::IgnoreCase)&&(V==TEXT("reference")||V==TEXT("candidate"));
  const bool CompositeSpectrumValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02CompositeSpectrum"),ESearchCase::IgnoreCase)&&(V==TEXT("reference")||V==TEXT("solar"));
  const bool WoodlandMapValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02WoodlandMap"),ESearchCase::IgnoreCase)&&(V==TEXT("reference")||V==TEXT("candidate"));
  const bool LushValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02LushGuild"),ESearchCase::IgnoreCase)&&(V==TEXT("reference")||V==TEXT("candidate"));
  const bool HorizonValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02Horizon"),ESearchCase::IgnoreCase)&&(V==TEXT("reference")||V==TEXT("candidate"));
  const bool MappedWaveValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02MappedWave"),ESearchCase::IgnoreCase)&&(V==TEXT("gust")||V==TEXT("steady"));
  const bool MappedWaveBuffer=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02MappedWaveBuffer"),ESearchCase::IgnoreCase)&&(V==TEXT("Lit")||V==TEXT("WorldNormal")||V==TEXT("Roughness"));
  const bool LandscapeValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02Landscape"),ESearchCase::IgnoreCase)&&(V==TEXT("reference")||V==TEXT("candidate"));
  const bool ContinuityValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02GroundContinuity"),ESearchCase::IgnoreCase)&&(V==TEXT("reference")||V==TEXT("coat")||V==TEXT("far")||V==TEXT("combined"));
  const bool FarSubstrateValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02FarSubstrate"),ESearchCase::IgnoreCase)&&(V==TEXT("control")||V==TEXT("candidate"));
  const bool CoatValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02LitterCoat"),ESearchCase::IgnoreCase)&&(V==TEXT("control")||V==TEXT("candidate"));
  const bool PacketValue=PacketNamed&&HasValue&&Key.Equals(TEXT("StudioHanamiWaterPacketFrames"),ESearchCase::IgnoreCase)&&((PacketRefNamed&&V==TEXT("reference"))||(PacketCandidateNamed&&V==TEXT("candidate")));
  const bool GroupValue=bFixtureProfile&&HasValue&&Key.Equals(TEXT("StudioHanamiPreview02Grouped"),ESearchCase::IgnoreCase)&&(V==TEXT("control")||V==TEXT("composed")||V==TEXT("transformation")||V==TEXT("transformation-control")||V==TEXT("ground-guild"));
  if(Seen.Contains(Lower)||(HasValue?(!PacketValue&&!SurveyValue&&!GroupValue&&!CoatValue&&!ContinuityValue&&!LandscapeValue&&!MappedWaveValue&&!MappedWaveBuffer&&!HorizonValue&&!LushValue&&!PassageValue&&!CompositeSpectrumValue&&!WoodlandMapValue&&!FarSubstrateValue&&!SubstrateValue&&!PhotometricValue&&!CompositeValue&&(!Has(Valued)||V.IsEmpty())):(!Has(Required)&&!Has(Optional)&&!(bFixtureProfile&&Has(FixtureOnly))&&!(SurfaceRiparianNamed&&Has(SurfaceRiparianOptional))&&!(CarpetBankNamed&&Lower==TEXT("studiohanamipreview02physicalpetalmantle"))&&!(ApronNamed&&Lower==TEXT("studiohanamis02directionalapron"))&&!(WideNamed&&Lower==TEXT("studiohanamiwidelowgrass"))&&!(AggregateNamed&&Lower==TEXT("studiohanamipetalaggregatesurface"))&&!(ShelfNamed&&Lower==TEXT("studiohanamis07bankshelf"))&&!(CompoundNamed&&(Lower==TEXT("studiohanamipetalaggregatesurface")||Lower==TEXT("studiohanamis07bankshelf")||Lower==TEXT("studiohanamiwidelowgrass")))))){UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_PREVIEW02_ADMISSION switch_key=%s duplicate=%d has_value=%d"),*Key,int32(Seen.Contains(Lower)),int32(HasValue));return Reject(TEXT("switch_scope"));}
  Seen.Add(Lower);
 }
 for(const auto& Flag:Required)if(!Seen.Contains(Flag.ToLower())){UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_PREVIEW02_ADMISSION missing_key=%s"),*Flag);return Reject(TEXT("required_switch"));}
 const bool AggregateSelected=AggregateNamed||(CompoundNamed&&Seen.Contains(TEXT("studiohanamipetalaggregatesurface")));
 const bool ShelfSelected=ShelfNamed||(CompoundNamed&&Seen.Contains(TEXT("studiohanamis07bankshelf")));
 const bool WideSelected=WideNamed||(CompoundNamed&&Seen.Contains(TEXT("studiohanamiwidelowgrass")));
 uint32 SurfaceRiparianBits=0,CompoundBits=0;
 if(SurfaceRiparianNamed){
    const TArray<FString> ExactBase={
      TEXT("abslog"),TEXT("forceres"),TEXT("game"),TEXT("nosound"),TEXT("nosplash"),
      TEXT("renderoffscreen"),TEXT("resx"),TEXT("resy"),TEXT("savetouserdir"),TEXT("studiobiomepopulationtrial"),
      TEXT("studiocc0production"),TEXT("studiogroundfootprintwitness"),TEXT("studiogroundlifewitness"),TEXT("studiohanamiframeattribution"),TEXT("studiohanamioutercanopylodstudy"),
      TEXT("studiohanamioutercanopystock"),TEXT("studiohanamipnconnectedinfill"),TEXT("studiohanamipreview02"),TEXT("studiohanamipreview02antirepeat"),TEXT("studiohanamipreview02antirepeat3m"),
      TEXT("studiohanamipreview02artcoherentopensubstrate"),TEXT("studiohanamipreview02artlocalwater"),TEXT("studiohanamipreview02artopensubstrate"),TEXT("studiohanamipreview02artoverhaul"),TEXT("studiohanamipreview02bankcutbanks"),
      TEXT("studiohanamipreview02brackend"),TEXT("studiohanamipreview02calibratedforesteye"),TEXT("studiohanamipreview02canopypassage"),TEXT("studiohanamipreview02compositecalibrated"),TEXT("studiohanamipreview02continuousdryvalley"),
      TEXT("studiohanamipreview02crownaircurtain"),TEXT("studiohanamipreview02crownairfresh"),TEXT("studiohanamipreview02crownairlod"),TEXT("studiohanamipreview02crownairraster"),TEXT("studiohanamipreview02crownfallundercoat"),
      TEXT("studiohanamipreview02detachedpetalsfuller"),TEXT("studiohanamipreview02dielectricwater"),TEXT("studiohanamipreview02dryvalleywitness"),TEXT("studiohanamipreview02eyepair"),TEXT("studiohanamipreview02floorassemblies"),
      TEXT("studiohanamipreview02forestsoilmicrorelief"),TEXT("studiohanamipreview02freshwaterscattering"),TEXT("studiohanamipreview02grouped"),TEXT("studiohanamipreview02humanlandforms"),TEXT("studiohanamipreview02landscape"),
      TEXT("studiohanamipreview02landscapegeotriage"),TEXT("studiohanamipreview02leafcolortransfer"),TEXT("studiohanamipreview02livingmeadowcontinuity"),TEXT("studiohanamipreview02livingsurfaceroles"),TEXT("studiohanamipreview02manifestsha1"),
      TEXT("studiohanamipreview02mappedwoodland"),TEXT("studiohanamipreview02meadowrelief"),TEXT("studiohanamipreview02naturaldrylandforms"),TEXT("studiohanamipreview02naturalinletbanks"),TEXT("studiohanamipreview02petaldepositundercoat"),
      TEXT("studiohanamipreview02physicalmicroclasts"),TEXT("studiohanamipreview02richmapcomposite"),TEXT("studiohanamipreview02richvisual"),TEXT("studiohanamipreview02rockmossfinish"),TEXT("studiohanamipreview02sedimentcontour"),
      TEXT("studiohanamipreview02sharedcanopyair"),TEXT("studiohanamipreview02soilmantle"),TEXT("studiohanamipreview02stockcanopycamera"),TEXT("studiohanamipreview02terraingeomorphology"),TEXT("studiohanamipreview02terrainraw"),
      TEXT("studiohanamipreview02woodlandmap"),TEXT("studiohanamishoredepositbands"),TEXT("studiohanamiwildgrassfar"),TEXT("studiohanamiwildgrasshigharea"),TEXT("studiohanamiwildgrasslowsward"),
      TEXT("studiohanamiwildgrasssettledprefix"),TEXT("studiohanamiwildgrasstallopenstock"),TEXT("studiohydraulicclosewitness"),TEXT("studiohydraulicwitness"),TEXT("studiolightingreadback"),
      TEXT("studioseatwitness"),TEXT("unattended"),TEXT("userdir"),TEXT("wayfinderreview"),TEXT("waymarktest"),
      TEXT("wildwoodstudiocoverage"),TEXT("wildwoodstudiogroundtrial"),TEXT("wildwoodstudioproject"),TEXT("windowed")};
    if(!DisposableFailFast)return Reject(TEXT("surface_riparian_disposable"));
    for(const FString& K:ExactBase)if(!Seen.Contains(K))return Reject(TEXT("surface_riparian_required_base"));
    for(int32 I=0;I<SurfaceRiparianOptional.Num();++I)if(Seen.Contains(SurfaceRiparianOptional[I].ToLower()))SurfaceRiparianBits|=uint32(1)<<I;
    if(CarpetBankNamed&&(!Seen.Contains(TEXT("studiohanamipreview02physicalpetalmantle"))||(SurfaceRiparianBits&16u)==0))return Reject(TEXT("carpet_bank_required_mantle_and_bank"));
    if(Seen.Contains(TEXT("studiohanamis02directionalapron"))!=ApronNamed)return Reject(TEXT("s02_directional_apron_exact_fixture_only"));
    if(Seen.Contains(TEXT("studiohanamiwaterpacketframes"))!=PacketNamed||(PacketNamed&&SurfaceRiparianBits!=31u))return Reject(TEXT("packet_frames_exact_fixture_arm_and_bits"));
    if((!CompoundNamed&&Seen.Contains(TEXT("studiohanamiwidelowgrass"))!=WideNamed)||(WideSelected&&SurfaceRiparianBits!=31u))return Reject(TEXT("wide_low_exact_fixture_and_bits"));
    if(!CompoundNamed&&Seen.Contains(TEXT("studiohanamipetalaggregatesurface"))!=AggregateNamed)return Reject(TEXT("petal_aggregate_exact_fixture_only"));
    if(!CompoundNamed&&Seen.Contains(TEXT("studiohanamis07bankshelf"))!=ShelfNamed)return Reject(TEXT("s07_shelf_exact_fixture_only"));
    if(CompoundNamed){
     CompoundBits=HanamiCompoundArt::Encode(SurfaceRiparianBits,AggregateSelected,ShelfSelected,CompoundRefNamed?1u:CompoundPacketNamed?2u:0u,WideSelected);
     if(!CompoundBits||(CompoundAggregateVisualNamed&&CompoundBits!=383u))return Reject(TEXT("compound_feature_bits"));
    }
    for(const FString& K:Seen)if(!(AggregateNamed&&K==TEXT("studiohanamipetalaggregatesurface"))&&!(ShelfNamed&&K==TEXT("studiohanamis07bankshelf"))&&!(CompoundNamed&&(K==TEXT("studiohanamipetalaggregatesurface")||K==TEXT("studiohanamis07bankshelf")||K==TEXT("studiohanamiwidelowgrass")))&&!(WideNamed&&K==TEXT("studiohanamiwidelowgrass"))&&!(PacketNamed&&K==TEXT("studiohanamiwaterpacketframes"))&&!ExactBase.Contains(K)&&!SurfaceRiparianOptional.ContainsByPredicate([&](const FString& S){return S.ToLower()==K;})&&!(CarpetBankNamed&&K==TEXT("studiohanamipreview02physicalpetalmantle"))&&!(ApronNamed&&K==TEXT("studiohanamis02directionalapron")))return Reject(TEXT("surface_riparian_extra_switch"));
    FString X,Y;if(!FParse::Value(Args,TEXT("ResX="),X)||X!=TEXT("1280")||!FParse::Value(Args,TEXT("ResY="),Y)||Y!=TEXT("720"))return Reject(TEXT("surface_riparian_exact_resolution"));
 }
 // One exact compact filename for the complete named inlet/meadow research
 // fixture. All old individual filename rules apply otherwise. This never
 // replaces a typed switch, actual value, loaded module or physical gate.
 const FString FixtureLeaf=FPaths::GetCleanFilename(Dir);
 const bool CompositeCalibrated=Seen.Contains(TEXT("studiohanamipreview02compositecalibrated"));
 const bool ArtRequested=Seen.Contains(TEXT("studiohanamipreview02artoverhaul"));
 const bool SoilMantleRequested=Seen.Contains(TEXT("studiohanamipreview02soilmantle"));
 const bool SoilMantleNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-ArtOverhaul-SoilMantle-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool AssemblyRequested=Seen.Contains(TEXT("studiohanamipreview02floorassemblies"));
 const bool AssemblyControlNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-ArtOverhaul-Aprons-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool AssemblyCandidateNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-ArtOverhaul-Aprons-c01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const auto NaturalArtName=[&](const TCHAR* Suffix){return FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-Landforms-%s"),*Revision.Left(4),Suffix),ESearchCase::CaseSensitive);};
 const bool BaseGeomorphNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-OpenSubstrate-Small008Witness-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool ForestSoilNamed=SurfaceRiparianNamed||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HST-Soil-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 if(Seen.Contains(TEXT("studiohanamipreview02forestsoilmicrorelief"))!=ForestSoilNamed)return Reject(TEXT("forest_soil_microrelief_exact_fixture_only"));
 const bool TallOpenNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HAT-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HST-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||ForestSoilNamed;
 if(Seen.Contains(TEXT("studiohanamiwildgrasstallopenstock"))!=TallOpenNamed)return Reject(TEXT("tall_open_stock_exact_fixture_only"));
 const bool SedimentNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HAS-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HST-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||ForestSoilNamed;
 if(Seen.Contains(TEXT("studiohanamipreview02sedimentcontour"))!=SedimentNamed)return Reject(TEXT("sediment_contour_exact_fixture_only"));
 const bool HumanAirNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-PBR-Human-AirFresh-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HAF-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||SedimentNamed||TallOpenNamed;
 if(Seen.Contains(TEXT("studiohanamipreview02humanlandforms"))!=HumanAirNamed||Seen.Contains(TEXT("studiohanamipreview02crownairfresh"))!=HumanAirNamed)return Reject(TEXT("human_landform_air_exact_fixture_only"));
 if(Seen.Contains(TEXT("studiohanamioutercanopylodstudy"))&&!HumanAirNamed)return Reject(TEXT("outer_lod_study_exact_human_air_only"));
 if(Seen.Contains(TEXT("studiohanamipreview02livingmeadowcontinuity"))&&!HumanAirNamed)return Reject(TEXT("living_meadow_continuity_exact_human_air_only"));
 if(Seen.Contains(TEXT("studiohanamipreview02stockcanopycamera"))&&!HumanAirNamed)return Reject(TEXT("stock_canopy_camera_exact_human_air_only"));
 const bool LivingSurfaceNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-PBR-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||HumanAirNamed;
 const bool CoherentOuterNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||LivingSurfaceNamed;
 if(Seen.Contains(TEXT("studiohanamipreview02livingsurfaceroles"))!=LivingSurfaceNamed)return Reject(TEXT("coherent_living_surface_roles_exact_fixture_only"));
 const bool CoherentShoreNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-OpenSoil-ShoreBands-LowSward-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||CoherentOuterNamed;
 if(Seen.Contains(TEXT("studiohanamioutercanopystock"))!=CoherentOuterNamed||Seen.Contains(TEXT("studiohanamipreview02artlocalwater"))!=CoherentOuterNamed)return Reject(TEXT("coherent_outer_local_water_exact_fixture_only"));
 const bool GeomorphNamed=BaseGeomorphNamed||CoherentShoreNamed;
 if(Seen.Contains(TEXT("studiohanamipreview02terraingeomorphology"))!=GeomorphNamed)return Reject(TEXT("terrain_geomorphology_exact_fixture_only"));
 if(Seen.Contains(TEXT("studiohanamipreview02bankcutbanks"))!=CoherentShoreNamed||Seen.Contains(TEXT("studiohanamipreview02artcoherentopensubstrate"))!=CoherentShoreNamed||Seen.Contains(TEXT("studiohanamishoredepositbands"))!=CoherentShoreNamed||Seen.Contains(TEXT("studiohanamipreview02crownaircurtain"))!=CoherentShoreNamed||Seen.Contains(TEXT("studiohanamiframeattribution"))!=CoherentShoreNamed||Seen.Contains(TEXT("studiohanamiwildgrasslowsward"))!=CoherentShoreNamed)return Reject(TEXT("coherent_shore_exact_fixture_only"));
 const bool Small008Named=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-DWater-PNInfill-OpenArea-FarGrass-DeepArt-OpenSubstrate-Small008Witness-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||BaseGeomorphNamed;
 if(Seen.Contains(TEXT("studiohanamishoresmall008witness"))!=Small008Named)return Reject(TEXT("small008_witness_exact_fixture_only"));
 const bool OpenSubstrateNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-DWater-PNInfill-OpenArea-FarGrass-DeepArt-OpenSubstrate-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||Small008Named||CoherentShoreNamed;
 if(Seen.Contains(TEXT("studiohanamipreview02artopensubstrate"))!=OpenSubstrateNamed)return Reject(TEXT("open_substrate_exact_fixture_only"));
 const bool DeepArtNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-DWater-PNInfill-OpenArea-FarGrass-DeepArt-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||OpenSubstrateNamed;
 const bool FarGrassRequested=Seen.Contains(TEXT("studiohanamiwildgrassfar")),CrownAirLODRequested=Seen.Contains(TEXT("studiohanamipreview02crownairlod")),CrownAirRasterRequested=Seen.Contains(TEXT("studiohanamipreview02crownairraster"));
 if(FarGrassRequested!=DeepArtNamed||CrownAirLODRequested!=DeepArtNamed||CrownAirRasterRequested!=DeepArtNamed||Seen.Contains(TEXT("studiohanamipreview02sharedcanopyair"))!=DeepArtNamed)return Reject(TEXT("deep_art_far_grass_crown_air_exact_fixture_only"));
 const bool MicroClastsNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-DWater-PNInfill-OpenArea-CrownFall-Fresh-LeafColor-DeepGround-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||DeepArtNamed;
 const bool MicroClastsRequested=Seen.Contains(TEXT("studiohanamipreview02physicalmicroclasts"));
 if(MicroClastsRequested!=MicroClastsNamed)return Reject(TEXT("physical_micro_clasts_exact_fixture_only"));
 const bool LeafColorNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-DWater-PNInfill-OpenArea-CrownFall-Fresh-LeafColor-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||MicroClastsNamed;
 const bool LeafColorRequested=Seen.Contains(TEXT("studiohanamipreview02leafcolortransfer"));
 if(LeafColorRequested!=LeafColorNamed)return Reject(TEXT("leaf_color_exact_fixture_only"));
 const bool FullNaturalArtNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-EyePair-ArtOverhaul-DWater-PNInfill-OpenArea-CrownFall-Fresh-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||LeafColorNamed;
 const bool OpenAreaRequested=Seen.Contains(TEXT("studiohanamiwildgrasshigharea"));
 const bool FreshwaterRequested=Seen.Contains(TEXT("studiohanamipreview02freshwaterscattering"));
 if(OpenAreaRequested!=FullNaturalArtNamed||FreshwaterRequested!=FullNaturalArtNamed)return Reject(TEXT("natural_art_open_area_freshwater_exact_fixture_only"));
 const bool CrownFallNamed=FullNaturalArtNamed||NaturalArtName(TEXT("DielectricWater-Undercoat-PNInfill-CrownFall-r01"));
 const bool CrownFallRequested=Seen.Contains(TEXT("studiohanamipreview02crownfallundercoat"));
 if(CrownFallRequested!=CrownFallNamed)return Reject(TEXT("crown_fall_undercoat_exact_fixture_only"));
 const bool CanopyPassageNamed=CrownFallNamed||NaturalArtName(TEXT("DielectricWater-Undercoat-Eye-PNInfill-CanopyPassage-r01"));
 const bool CanopyPassageRequested=Seen.Contains(TEXT("studiohanamipreview02canopypassage"));
 if(CanopyPassageRequested!=CanopyPassageNamed)return Reject(TEXT("known_wood_camera_exact_fixture_only"));
 const bool NaturalArtPN=CanopyPassageNamed||NaturalArtName(TEXT("DielectricWater-Undercoat-Eye-PNInfill-r01"));
 const bool PNRequested=Seen.Contains(TEXT("studiohanamipnconnectedinfill"));
 if(PNRequested!=NaturalArtPN)return Reject(TEXT("pn_connected_infill_exact_fixture_only"));
 const bool NaturalArtCombined=NaturalArtPN||NaturalArtName(TEXT("DielectricWater-Undercoat-Eye-r01"));
 const bool NaturalArtWaterControl=NaturalArtName(TEXT("Undercoat-Eye-r01"));
 const bool NaturalArtUndercoatControl=NaturalArtName(TEXT("DielectricWater-Eye-r01"));
 const bool NaturalArtEyeOnly=NaturalArtName(TEXT("Eye-r01"));
 const bool DielectricWaterRequested=Seen.Contains(TEXT("studiohanamipreview02dielectricwater"));
 const bool UndercoatRequested=Seen.Contains(TEXT("studiohanamipreview02petaldepositundercoat"));
 if(DielectricWaterRequested!=(NaturalArtCombined||NaturalArtUndercoatControl)||UndercoatRequested!=(NaturalArtCombined||NaturalArtWaterControl))return Reject(TEXT("natural_art_exact_derivative_scope"));
 const bool CalibratedEyeNamed=NaturalArtCombined||NaturalArtWaterControl||NaturalArtUndercoatControl||NaturalArtEyeOnly||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-ArtOverhaul-CompleteMantle-Eye-c01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool CalibratedEyeRequested=Seen.Contains(TEXT("studiohanamipreview02calibratedforesteye"));
 if(CalibratedEyeNamed!=CalibratedEyeRequested)return Reject(TEXT("calibrated_forest_eye_exact_fixture_only"));
 const bool NaturalLandformsNamed=NaturalArtCombined||NaturalArtWaterControl||NaturalArtUndercoatControl||NaturalArtEyeOnly||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-ArtOverhaul-CompleteLandforms-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool NaturalLandformsRequested=Seen.Contains(TEXT("studiohanamipreview02naturaldrylandforms"));
 const bool CompleteNamed=CalibratedEyeNamed||NaturalLandformsNamed||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-ArtOverhaul-CompleteMantle-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool ShoreRequested=Seen.Contains(TEXT("studiohanamipreview02shoremorphology"));
 const bool SettledRequested=Seen.Contains(TEXT("studiohanamiwildgrasssettledprefix"));
 const bool ArtNamed=CompleteNamed||AssemblyControlNamed||AssemblyCandidateNamed||SoilMantleNamed||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-ArtOverhaul-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool PassageReferenceNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-Passage-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool PassageCandidateNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-Passage-c01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool PassageNamed=PassageReferenceNamed||PassageCandidateNamed;
 FString PassageArm;
 const bool PassageRequested=Seen.Contains(TEXT("studiohanamipreview02passage"));
 if(PassageRequested!=PassageNamed||(PassageNamed&&(!FParse::Value(Args,TEXT("StudioHanamiPreview02Passage="),PassageArm)||PassageArm!=(PassageReferenceNamed?TEXT("reference"):TEXT("candidate")))))return Reject(TEXT("passage_exact_fixture_arm"));
 const bool LowLeafStock=Seen.Contains(TEXT("studiohanamipreview02lowleafstock"));
 const bool LowLeafControlNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-LowLeaf-control-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool LowLeafCandidateNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-LowLeaf-candidate-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool LowLeafNamed=LowLeafControlNamed||LowLeafCandidateNamed;
 const bool PetalGap=Seen.Contains(TEXT("studiohanamipreview02petalgap"));
 const bool PetalGapControlNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-PetalGap-control-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool PetalGapCandidateNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-PetalGap-candidate-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool PetalGapNamed=PetalGapControlNamed||PetalGapCandidateNamed;
 const bool SpectrumReferenceNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-Spectrum-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool SpectrumSolarNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-Spectrum-c01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool SpectrumNamed=SpectrumReferenceNamed||SpectrumSolarNamed;
 FString SpectrumArm;const bool SpectrumRequested=Seen.Contains(TEXT("studiohanamipreview02compositespectrum"));
 if(SpectrumRequested!=SpectrumNamed||(SpectrumNamed&&(!FParse::Value(Args,TEXT("StudioHanamiPreview02CompositeSpectrum="),SpectrumArm)||SpectrumArm!=(SpectrumReferenceNamed?TEXT("reference"):TEXT("solar")))))return Reject(TEXT("composite_spectrum_exact_fixture_arm"));
 const bool DetachedPetals=Seen.Contains(TEXT("studiohanamipreview02detachedpetals"));
 const bool DetachedControl=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-DetachedPetals-control-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool DetachedFuller=Seen.Contains(TEXT("studiohanamipreview02detachedpetalsfuller"));
 const bool DetachedFullerNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-DetachedPetals-fuller-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool DetachedCandidate=DetachedFullerNamed||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-DetachedPetals-candidate-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 if(DetachedFuller!=(DetachedFullerNamed||CompleteNamed)||(DetachedFuller&&!DetachedPetals&&!CompleteNamed))return Reject(TEXT("detached_petal_fuller_exact_fixture_only"));
 const bool DetachedNamed=DetachedControl||DetachedCandidate;
 const bool CompactCalibratedNamed=PassageNamed||LowLeafNamed||PetalGapNamed||SpectrumNamed||DetachedNamed||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-SwardFollow-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool CompactInletNamed=CompactCalibratedNamed||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-EyePair-SwardFollow-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const auto ExactCompactValue=[&](const TCHAR* Key,const TCHAR* ExpectedValue){FString V;return FParse::Value(Args,Key,V)&&V.Equals(ExpectedValue,ESearchCase::CaseSensitive);};
 const bool LegacyCompactInletProfile=CompactInletNamed&&DisposableFailFast&&
    Seen.Contains(TEXT("wildwoodstudiocoverage"))&&Seen.Contains(TEXT("studiohanamipreview02richmapcomposite"))&&
    Seen.Contains(TEXT("studiohanamipreview02richvisual"))&&Seen.Contains(TEXT("studiohanamipreview02mappedwoodland"))&&
    Seen.Contains(TEXT("studiohanamipreview02terrainraw"))&&Seen.Contains(TEXT("studiohanamipreview02landscapegeotriage"))&&
    Seen.Contains(TEXT("studiohanamipreview02dryvalleywitness"))&&Seen.Contains(TEXT("studiohanamipreview02continuousdryvalley"))&&
    Seen.Contains(TEXT("studiohanamipreview02naturalinletbanks"))&&Seen.Contains(TEXT("studiohanamipreview02meadowrelief"))&&
    Seen.Contains(TEXT("studiohanamipreview02sharedsward"))&&Seen.Contains(TEXT("studiohanamipreview02sharedswardfollow"))&&
    Seen.Contains(TEXT("studiohanamipreview02brackend"))&&Seen.Contains(TEXT("studiohanamipreview02meadowstripreadback"))&&
    Seen.Contains(TEXT("studiohanamipreview02eyepair"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02Grouped="),TEXT("ground-guild"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02Landscape="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02WoodlandMap="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02AntiRepeat="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02AntiRepeat3m="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02RockMossFinish="),TEXT("candidate"));
 const bool TravelGrass=Seen.Contains(TEXT("studiohanamipreview02travelgrassstock"));
 const bool TravelEcologyControlNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-TravelGrass-OakMargin-DryBranches-control-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool TravelEcologyCandidateNamed=FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-TravelGrass-OakMargin-DryBranches-candidate-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool TravelEcologyNamed=TravelEcologyControlNamed||TravelEcologyCandidateNamed;
 const bool TravelControlNamed=TravelEcologyControlNamed||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-TravelGrass-control-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool TravelCandidateNamed=TravelEcologyCandidateNamed||FixtureLeaf.Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-Grouped-InletMeadowRich-Calibrated-EyePair-TravelGrass-candidate-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
 const bool TravelNamed=TravelControlNamed||TravelCandidateNamed;
 const bool CompactTravelProfile=TravelNamed&&TravelGrass==TravelCandidateNamed&&DisposableFailFast&&CompositeCalibrated&&
    Seen.Contains(TEXT("studiohanamipreview02oakmargin"))==TravelEcologyNamed&&Seen.Contains(TEXT("studiohanamipreview02drybranches"))==TravelEcologyNamed&&
    Seen.Contains(TEXT("wildwoodstudiocoverage"))&&Seen.Contains(TEXT("studiohanamipreview02richmapcomposite"))&&
    Seen.Contains(TEXT("studiohanamipreview02richvisual"))&&Seen.Contains(TEXT("studiohanamipreview02mappedwoodland"))&&
    Seen.Contains(TEXT("studiohanamipreview02terrainraw"))&&Seen.Contains(TEXT("studiohanamipreview02landscapegeotriage"))&&
    Seen.Contains(TEXT("studiohanamipreview02dryvalleywitness"))&&Seen.Contains(TEXT("studiohanamipreview02continuousdryvalley"))&&
    Seen.Contains(TEXT("studiohanamipreview02naturalinletbanks"))&&Seen.Contains(TEXT("studiohanamipreview02meadowrelief"))&&
    !Seen.Contains(TEXT("studiohanamipreview02sharedsward"))&&!Seen.Contains(TEXT("studiohanamipreview02sharedswardfollow"))&&
    Seen.Contains(TEXT("studiohanamipreview02brackend"))&&!Seen.Contains(TEXT("studiohanamipreview02meadowstripreadback"))&&
    Seen.Contains(TEXT("studiohanamipreview02eyepair"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02Grouped="),TEXT("ground-guild"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02Landscape="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02WoodlandMap="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02AntiRepeat="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02AntiRepeat3m="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02RockMossFinish="),TEXT("candidate"));
 const bool CompactArtProfile=ArtNamed&&ArtRequested&&DisposableFailFast&&CompositeCalibrated&&
    Seen.Contains(TEXT("wildwoodstudiocoverage"))&&Seen.Contains(TEXT("studiohanamipreview02richmapcomposite"))&&
    Seen.Contains(TEXT("studiohanamipreview02richvisual"))&&Seen.Contains(TEXT("studiohanamipreview02mappedwoodland"))&&
    Seen.Contains(TEXT("studiohanamipreview02terrainraw"))&&Seen.Contains(TEXT("studiohanamipreview02landscapegeotriage"))&&
    Seen.Contains(TEXT("studiohanamipreview02dryvalleywitness"))&&Seen.Contains(TEXT("studiohanamipreview02continuousdryvalley"))&&
    Seen.Contains(TEXT("studiohanamipreview02naturalinletbanks"))&&Seen.Contains(TEXT("studiohanamipreview02meadowrelief"))&&
    !Seen.Contains(TEXT("studiohanamipreview02sharedsward"))&&!Seen.Contains(TEXT("studiohanamipreview02sharedswardfollow"))&&
    Seen.Contains(TEXT("studiohanamipreview02brackend"))&&!Seen.Contains(TEXT("studiohanamipreview02meadowstripreadback"))&&
    Seen.Contains(TEXT("studiohanamipreview02eyepair"))&&
    !TravelGrass&&!TravelNamed&&!LowLeafStock&&!LowLeafNamed&&!PetalGap&&!PetalGapNamed&&!DetachedPetals&&!DetachedNamed&&!SpectrumRequested&&!SpectrumNamed&&!PassageRequested&&!PassageNamed&&
    !Seen.Contains(TEXT("studiohanamipreview02oakmargin"))&&!Seen.Contains(TEXT("studiohanamipreview02drybranches"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02Grouped="),TEXT("ground-guild"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02Landscape="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02WoodlandMap="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02AntiRepeat="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02AntiRepeat3m="),TEXT("candidate"))&&
    ExactCompactValue(TEXT("StudioHanamiPreview02RockMossFinish="),TEXT("candidate"));
 const bool CompactInletProfile=LegacyCompactInletProfile||CompactTravelProfile||CompactArtProfile;
 if(NaturalLandformsRequested!=NaturalLandformsNamed||(NaturalLandformsNamed&&(!CompactArtProfile||!CompleteNamed)))return Reject(TEXT("natural_dry_landforms_exact_disposable_scope"));
 if((ArtNamed||ArtRequested)&&!CompactArtProfile)return Reject(TEXT("art_overhaul_exact_disposable_scope"));
 if((SoilMantleNamed||CompleteNamed)!=SoilMantleRequested||(SoilMantleRequested&&!CompactArtProfile))return Reject(TEXT("exact_soil_mantle_disposable_scope"));
 if(AssemblyRequested!=(AssemblyCandidateNamed||CompleteNamed)||((AssemblyControlNamed||AssemblyCandidateNamed)&&!CompactArtProfile))return Reject(TEXT("floor_assemblies_exact_disposable_scope"));
 if(ShoreRequested||SettledRequested!=CompleteNamed||(CompleteNamed&&(!CompactArtProfile||!DetachedFuller||!SoilMantleRequested||!AssemblyRequested)))return Reject(TEXT("complete_art_exact_disposable_scope"));
 if(PassageNamed&&(!DisposableFailFast||!LegacyCompactInletProfile||!CompositeCalibrated||TravelNamed||TravelGrass||Seen.Contains(TEXT("studiohanamipreview02oakmargin"))||Seen.Contains(TEXT("studiohanamipreview02drybranches"))))return Reject(TEXT("passage_exact_disposable_composition"));
 if(SpectrumNamed&&(!DisposableFailFast||!LegacyCompactInletProfile||!CompositeCalibrated||TravelGrass||TravelNamed||LowLeafStock||LowLeafNamed||PetalGap||PetalGapNamed||PassageNamed||Seen.Contains(TEXT("studiohanamipreview02oakmargin"))||Seen.Contains(TEXT("studiohanamipreview02drybranches"))||Seen.Contains(TEXT("studiohanamipreview02solarspectrum"))))return Reject(TEXT("composite_spectrum_exact_disposable_composition"));
 if(CompactInletNamed&&!LegacyCompactInletProfile)return Reject(TEXT("compact_inlet_exact_scope"));
 if((LowLeafStock||LowLeafNamed)&&(!LowLeafNamed||LowLeafStock!=LowLeafCandidateNamed||!LegacyCompactInletProfile||!CompositeCalibrated||TravelGrass||TravelNamed||Seen.Contains(TEXT("studiohanamipreview02oakmargin"))||Seen.Contains(TEXT("studiohanamipreview02drybranches"))))return Reject(TEXT("low_leaf_exact_disposable_scope"));
 if((PetalGap||PetalGapNamed)&&(!PetalGapNamed||PetalGap!=PetalGapCandidateNamed||!LegacyCompactInletProfile||!CompositeCalibrated||TravelGrass||TravelNamed||Seen.Contains(TEXT("studiohanamipreview02oakmargin"))||Seen.Contains(TEXT("studiohanamipreview02drybranches"))))return Reject(TEXT("petal_gap_exact_disposable_scope"));
 if((DetachedNamed||DetachedPetals)&&(!DetachedNamed||!LegacyCompactInletProfile||DetachedPetals!=DetachedCandidate||!CompositeCalibrated||TravelNamed||TravelGrass||LowLeafNamed||LowLeafStock||PetalGapNamed||PetalGap||SpectrumNamed||PassageNamed||Seen.Contains(TEXT("studiohanamipreview02oakmargin"))||Seen.Contains(TEXT("studiohanamipreview02drybranches"))))return Reject(TEXT("detached_petal_exact_disposable_scope"));
 if((TravelGrass||TravelNamed)&&!CompactTravelProfile)return Reject(TEXT("travel_grass_exact_disposable_scope"));
 if(CompositeCalibrated!=(CompactCalibratedNamed||TravelNamed||ArtNamed)||(CompositeCalibrated&&(!CompactInletProfile||!Seen.Contains(TEXT("studiolightingreadback"))||Seen.Contains(TEXT("studiohanamipreview02photometric"))||Seen.Contains(TEXT("studiohanamipreview02solarspectrum"))||Seen.Contains(TEXT("studiohanamipreview02opticaltriage"))||Seen.Contains(TEXT("studiohanamipreview02mappedwave")))))return Reject(TEXT("composite_calibrated_exact_scope"));
 if(bFixtureProfile){
  const bool Coverage=FParse::Param(Args,TEXT("WildwoodStudioCoverage")),Menu=FParse::Param(Args,TEXT("WildwoodStudioReview"));
  FString Survey,Group;
  const bool ColdWitness=Seen.Contains(TEXT("studiohanamipreview02coldstartwitness")),ColdCandidate=Seen.Contains(TEXT("studiohanamipreview02coldplanning"));
  if(ColdWitness&&(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-ColdStart-"),ESearchCase::CaseSensitive)||!Seen.Contains(TEXT("wildwoodstudiocurtainreview"))||(!Menu&&!Seen.Contains(TEXT("studiohanamipreview02grouped")))))return Reject(TEXT("cold_start_witness_scope"));
  if(ColdCandidate&&(!ColdWitness||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-ColdPlanning-"),ESearchCase::CaseSensitive)))return Reject(TEXT("cold_planning_fixture_scope"));
  if(Seen.Contains(TEXT("studiohanamipreview02groundcontinuity"))&&(!Seen.Contains(TEXT("studiohanamipreview02grouped"))||!Seen.Contains(TEXT("studiohanamipreview02eyepair"))||!Seen.Contains(TEXT("studiolightingreadback"))||Seen.Contains(TEXT("studiohanamipreview02farsubstrate"))||Seen.Contains(TEXT("studiohanamipreview02littercoat"))||Seen.Contains(TEXT("studiohanamipreview02photometric"))||Seen.Contains(TEXT("studiohanamipreview02worldcomposite"))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-GroundContinuity-"))))return Reject(TEXT("ground_continuity_scope"));
  if(Seen.Contains(TEXT("studiohanamipreview02farsubstrate"))&&(!Seen.Contains(TEXT("studiohanamipreview02grouped"))||!Seen.Contains(TEXT("studiohanamipreview02eyepair"))||!Seen.Contains(TEXT("studiolightingreadback"))||Seen.Contains(TEXT("studiohanamipreview02littercoat"))||Seen.Contains(TEXT("studiohanamipreview02photometric"))||Seen.Contains(TEXT("studiohanamipreview02worldcomposite"))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-FarSubstrate-"))))return Reject(TEXT("far_substrate_scope"));
  if(Seen.Contains(TEXT("studiohanamipreview02littercoat"))&&(!Seen.Contains(TEXT("studiohanamipreview02grouped"))||!Seen.Contains(TEXT("studiolightingreadback"))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-LitterCoat-"))))return Reject(TEXT("litter_coat_scope"));
  if(Seen.Contains(TEXT("studiohanamipreview02photometric"))&&(!Seen.Contains(TEXT("studiohanamipreview02grouped"))||!Seen.Contains(TEXT("studiohanamipreview02eyepair"))||!Seen.Contains(TEXT("studiolightingreadback"))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-Photometric-"))))return Reject(TEXT("photometric_scope"));
  if(Seen.Contains(TEXT("studiohanamipreview02eyepair"))&&((!Seen.Contains(TEXT("studiohanamipreview02survey"))&&!Seen.Contains(TEXT("studiohanamipreview02grouped")))||(!SurfaceRiparianNamed&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-EyePair-")))))return Reject(TEXT("eye_pair_scope"));
  if(FParse::Value(Args,TEXT("StudioHanamiPreview02Grouped="),Group)&&(!Coverage||FParse::Param(Args,TEXT("StudioHanamiWalk"))||
       FParse::Value(Args,TEXT("StudioHanamiPreview02Survey="),Survey)||(!SurfaceRiparianNamed&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-Grouped-")))||
       !FParse::Param(Args,TEXT("StudioHydraulicWitness"))||!FParse::Param(Args,TEXT("StudioHydraulicCloseWitness"))))return Reject(TEXT("group_scope"));
  if(FParse::Value(Args,TEXT("StudioHanamiPreview02Survey="),Survey)&&(!Coverage||!FParse::Param(Args,TEXT("StudioHanamiWalk"))||!FPaths::GetCleanFilename(Dir).Contains(Survey==TEXT("field")?TEXT("-FieldSurvey-"):TEXT("-ForestSurvey-"))))return Reject(TEXT("survey_scope"));
  // The only alternate coverage prefix is the explicitly typed rich woodland
  // raw diagnostic. All existing manifest, grouped, profile and feature gates
  // still run; this does not admit any other Review profile as coverage.
  const bool ShortRichCoverage=Coverage&&bFixtureProfile&&
      FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Review-Preview02-"),ESearchCase::CaseSensitive)&&
      Seen.Contains(TEXT("studiohanamipreview02richvisual"))&&Seen.Contains(TEXT("studiohanamipreview02grouped"))&&
      ((Seen.Contains(TEXT("studiohanamipreview02mappedwoodland"))&&
      (Seen.Contains(TEXT("studiohanamipreview02terrainraw"))||(Seen.Contains(TEXT("studiohanamipreview02woodlandmap"))&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-WoodlandMap-"),ESearchCase::CaseSensitive))))||
      (Seen.Contains(TEXT("studiohanamipreview02photometric"))&&Seen.Contains(TEXT("studiohanamipreview02opticaltriage"))&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-RichPhoto-"),ESearchCase::CaseSensitive)));
  if(!FParse::Param(Args,TEXT("WaymarkTest"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||Coverage==Menu||(!Coverage&&FParse::Param(Args,TEXT("StudioHanamiWalk")))||
     (!FPaths::GetCleanFilename(Dir).StartsWith(Coverage?TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-Preview02-"):TEXT("WayfinderTest-Studio-Review-Preview02-"))&&!ShortRichCoverage))return Reject(TEXT("fixture_route_profile"));
 }
 // Independent feature arms preserve attribution. An explicit disposable
 // composite is the only route that can combine floor changes.
 const bool HasCoat=Seen.Contains(TEXT("studiohanamipreview02littercoat")),HasPhotometric=Seen.Contains(TEXT("studiohanamipreview02photometric"));
 const bool HasCold=Seen.Contains(TEXT("studiohanamipreview02coldstartwitness")),HasTriage=Seen.Contains(TEXT("studiohanamipreview02geotriage"))||Seen.Contains(TEXT("studiohanamipreview02opticaltriage"));
 const bool HasComposite=Seen.Contains(TEXT("studiohanamipreview02worldcomposite"));
 const bool HasLandscape=Seen.Contains(TEXT("studiohanamipreview02landscape"));
 const bool HasLandscapeGeo=Seen.Contains(TEXT("studiohanamipreview02landscapegeotriage"));
 const bool HasMappedWave=Seen.Contains(TEXT("studiohanamipreview02mappedwave"));
 if(HasMappedWave!=Seen.Contains(TEXT("studiohanamipreview02mappedwavebuffer")))return Reject(TEXT("mapped_wave_buffer"));
 if(HasMappedWave&&(!HasLandscape||HasLandscapeGeo||HasTriage||HasComposite||HasCold||HasPhotometric||HasCoat||
    Seen.Contains(TEXT("studiohanamipreview02richvisual"))||Seen.Contains(TEXT("studiohanamipreview02mappedwoodland"))||
    Seen.Contains(TEXT("studiohanamipreview02terrainraw"))||Seen.Contains(TEXT("studiohanamipreview02antirepeat"))||Seen.Contains(TEXT("studiohanamipreview02antirepeat3m"))||Seen.Contains(TEXT("studiohanamipreview02rockmossfinish"))||Seen.Contains(TEXT("studiohanamipreview02solarspectrum"))||
    Seen.Contains(TEXT("studiohanamipreview02lushguild"))||Seen.Contains(TEXT("studiohanamipreview02coherentgeology"))||
    Seen.Contains(TEXT("studiohanamipreview02terrainsubstrate"))||
    Seen.Contains(TEXT("studiohanamipreview02horizon"))||Seen.Contains(TEXT("studiohanamipreview02eyepair"))||
    Seen.Contains(TEXT("studiohanamipreview02asyncroute"))||Seen.Contains(TEXT("studiohanamipreview02groundcontinuity"))||
    Seen.Contains(TEXT("studiohanamipreview02farsubstrate"))||!bFixtureProfile||
    !FPaths::GetCleanFilename(Dir).Contains(TEXT("-MappedWave-"),ESearchCase::CaseSensitive)))return Reject(TEXT("mapped_wave_fixture_scope"));
 const bool LandscapePhoto=HasLandscape&&HasPhotometric;
 const bool HasRichVisual=Seen.Contains(TEXT("studiohanamipreview02richvisual"));
 const bool RichPhoto=LandscapePhoto&&HasRichVisual;
 const bool SolarSpectrum=Seen.Contains(TEXT("studiohanamipreview02solarspectrum"));
 const bool TerrainRaw=Seen.Contains(TEXT("studiohanamipreview02terrainraw"));
 const bool RichMapComposite=Seen.Contains(TEXT("studiohanamipreview02richmapcomposite"));
 const bool OakMargin=Seen.Contains(TEXT("studiohanamipreview02oakmargin"));
 const bool DryBranches=Seen.Contains(TEXT("studiohanamipreview02drybranches"));
 const bool MappedRichPhoto=Seen.Contains(TEXT("studiohanamipreview02mappedrichphoto"));
 const bool RichBrackenD=Seen.Contains(TEXT("studiohanamipreview02brackend"));
 const bool SharedSward=Seen.Contains(TEXT("studiohanamipreview02sharedsward"));
 const bool SharedSwardFollow=Seen.Contains(TEXT("studiohanamipreview02sharedswardfollow"));
 const bool NaturalInletBanks=Seen.Contains(TEXT("studiohanamipreview02naturalinletbanks"));
 if(NaturalInletBanks&&(!DisposableFailFast||!RichMapComposite||!HasRichVisual||!TerrainRaw||!HasLandscapeGeo||HasMappedWave||LandscapePhoto||MappedRichPhoto||(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-InletBanks-"),ESearchCase::CaseSensitive)&&!CompactInletProfile)))return Reject(TEXT("natural_inlet_disposable_fixture_only"));
 if(SharedSwardFollow&&(!DisposableFailFast||!RichMapComposite||!SharedSward||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-SwardFollow-"),ESearchCase::CaseSensitive)))return Reject(TEXT("shared_sward_follow_fixture_only"));
 if(Seen.Contains(TEXT("studiohanamipreview02meadowstripreadback"))&&(!SharedSwardFollow||!HasLandscapeGeo||!RichMapComposite||LandscapePhoto||HasMappedWave||!Seen.Contains(TEXT("studiohanamipreview02eyepair"))))return Reject(TEXT("meadow_strip_fixture_only"));
 if(Seen.Contains(TEXT("studiohanamipreview02antirepeat"))){FString RepeatArm;if(!TerrainRaw||!HasRichVisual||!HasLandscapeGeo||LandscapePhoto||!FParse::Value(Args,TEXT("StudioHanamiPreview02AntiRepeat="),RepeatArm)||(RepeatArm!=TEXT("reference")&&RepeatArm!=TEXT("candidate"))||(!RichMapComposite&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-AntiRepeat-"),ESearchCase::CaseSensitive)))return Reject(TEXT("antirepeat_rich_raw_only"));}
   if(Seen.Contains(TEXT("studiohanamipreview02antirepeat3m"))){FString A3,A1;if(!TerrainRaw||!HasRichVisual||!HasLandscapeGeo||LandscapePhoto||!FParse::Value(Args,TEXT("StudioHanamiPreview02AntiRepeat="),A1)||A1!=TEXT("candidate")||!FParse::Value(Args,TEXT("StudioHanamiPreview02AntiRepeat3m="),A3)||(A3!=TEXT("reference")&&A3!=TEXT("candidate"))||(!RichMapComposite&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-AntiRepeat3m-"),ESearchCase::CaseSensitive)))return Reject(TEXT("antirepeat3m_rich_raw_only"));}
 if(Seen.Contains(TEXT("studiohanamipreview02rockmossfinish"))){FString MF,A3;if(!TerrainRaw||!HasRichVisual||!HasLandscapeGeo||LandscapePhoto||!FParse::Value(Args,TEXT("StudioHanamiPreview02AntiRepeat3m="),A3)||A3!=TEXT("candidate")||!FParse::Value(Args,TEXT("StudioHanamiPreview02RockMossFinish="),MF)||(MF!=TEXT("reference")&&MF!=TEXT("candidate"))||(!RichMapComposite&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-RockMossFinish-"),ESearchCase::CaseSensitive)))return Reject(TEXT("rock_moss_finish_rich_raw_only"));}
 if(TerrainRaw&&(!HasRichVisual||!HasLandscapeGeo||LandscapePhoto||!bFixtureProfile||
    (!RichMapComposite&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-TerrainRaw-"),ESearchCase::CaseSensitive))))return Reject(TEXT("terrain_raw_rich_geo_only"));
 if(SolarSpectrum){FString PA;if(!RichPhoto||!FParse::Value(Args,TEXT("StudioHanamiPreview02Photometric="),PA)||PA!=TEXT("calibrated")||
    !FPaths::GetCleanFilename(Dir).Contains(TEXT("-Solar-"),ESearchCase::CaseSensitive))return Reject(TEXT("solar_spectrum_calibrated_rich_only"));}
 const bool LandscapeSubstrate=Seen.Contains(TEXT("studiohanamipreview02terrainsubstrate"));
 if(LandscapeSubstrate&&(!HasLandscape||LandscapePhoto||HasCold||!bFixtureProfile||
    Seen.Contains(TEXT("studiohanamipreview02horizon"))||Seen.Contains(TEXT("studiohanamipreview02asyncroute"))||
    (!HasLandscapeGeo&&!Seen.Contains(TEXT("studiohanamipreview02opticaltriage")))||
    !FPaths::GetCleanFilename(Dir).Contains(TEXT("-TerrainSubstrate-"),ESearchCase::CaseSensitive)))return Reject(TEXT("terrain_substrate_scope"));
 // Independently repeat ONLY the same candidate geography in two photometric arms.
 // Do not reopen long/geo review or let a second environment/material variable enter.
 if(LandscapePhoto&&(!bFixtureProfile||HasLandscapeGeo||!Seen.Contains(TEXT("studiohanamipreview02opticaltriage"))||
     Seen.Contains(TEXT("studiohanamipreview02geotriage"))||Seen.Contains(TEXT("studiohanamipreview02asyncroute"))||
     !(RichPhoto?FPaths::GetCleanFilename(Dir).Contains(TEXT("-RichPhoto-"),ESearchCase::CaseSensitive):FPaths::GetCleanFilename(Dir).Contains(TEXT("-LandscapePhotometric-"),ESearchCase::CaseSensitive))))return Reject(TEXT("landscape_photometric_scope"));
 if(HasLandscapeGeo&&(!HasLandscape||HasTriage||!bFixtureProfile||
    Seen.Contains(TEXT("studiohanamipreview02asyncroute"))||
    (!FPaths::GetCleanFilename(Dir).Contains(TEXT("-LandscapeGeoTriage-"),ESearchCase::CaseSensitive)&&!SharedSwardFollow&&!CompactTravelProfile&&!CompactArtProfile)))return Reject(TEXT("landscape_geo_triage_scope"));

 const bool HasLush=Seen.Contains(TEXT("studiohanamipreview02lushguild"));
 const bool HasMappedWoodland=Seen.Contains(TEXT("studiohanamipreview02mappedwoodland"));
 const bool MeadowRelief=Seen.Contains(TEXT("studiohanamipreview02meadowrelief"));

 const bool HasWoodlandMap=Seen.Contains(TEXT("studiohanamipreview02woodlandmap"));
 if(HasLush){FString Arm,LushGroup;const bool ActualCandidate=FParse::Value(Args,TEXT("StudioHanamiPreview02Landscape="),Arm)&&Arm==TEXT("candidate");
   if(!ActualCandidate||!HasLandscapeGeo||!bFixtureProfile||!FApp::IsUnattended()||!FParse::Value(Args,TEXT("StudioHanamiPreview02Grouped="),LushGroup)||LushGroup!=TEXT("ground-guild")||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-LushGuild-"),ESearchCase::CaseSensitive)||Seen.Contains(TEXT("studiohanamipreview02horizon"))||HasPhotometric||LandscapeSubstrate||Seen.Contains(TEXT("studiohanamipreview02coherentgeology"))||!Seen.Contains(TEXT("studiohanamipreview02eyepair")))return Reject(TEXT("lush_guild_scope"));}
 const bool HasHorizon=Seen.Contains(TEXT("studiohanamipreview02horizon"));
 const bool HasContinuity=Seen.Contains(TEXT("studiohanamipreview02groundcontinuity")),HasFar=Seen.Contains(TEXT("studiohanamipreview02farsubstrate"));
 // Horizon reference/candidate can repeat the same real candidate valley
 // in the full group or explicitly separate geography/optical triage. It
 // never combines with photometric optics-only scope or another test arm.
 if(HasHorizon&&(!HasLandscape||LandscapePhoto||HasTriage||!bFixtureProfile||!FApp::IsUnattended()||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-Horizon-"),ESearchCase::CaseSensitive)))return Reject(TEXT("horizon_fixture_scope"));
 if(HasLandscape&&(!bFixtureProfile||HasComposite||HasCold||HasCoat||HasContinuity||HasFar||(HasTriage&&!LandscapePhoto&&!LandscapeSubstrate)||
    !Seen.Contains(TEXT("studiohanamipreview02grouped"))||(!HasMappedWave&&!Seen.Contains(TEXT("studiohanamipreview02eyepair")))||
    !Seen.Contains(TEXT("studiolightingreadback"))||!Seen.Contains(TEXT("studiogroundlifewitness"))||
    (!FPaths::GetCleanFilename(Dir).Contains(TEXT("-Landscape-"),ESearchCase::CaseSensitive)&&!CompactInletProfile)))return Reject(TEXT("landscape_fixture_scope"));
 if((HasCoat&&HasPhotometric)||(HasCold&&(HasCoat||HasPhotometric||HasTriage))||
    (HasComposite&&(HasCoat||HasPhotometric||HasCold||Seen.Contains(TEXT("studiohanamipreview02geotriage")))))return Reject(TEXT("independent_fixture_attribution"));
 if(HasComposite&&(!bFixtureProfile||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-WorldComposite-"),ESearchCase::CaseSensitive)||
    !Seen.Contains(TEXT("studiohanamipreview02grouped"))||!Seen.Contains(TEXT("studiolightingreadback"))||!Seen.Contains(TEXT("studiogroundlifewitness"))||
    !Seen.Contains(TEXT("studiohanamipreview02eyepair"))))return Reject(TEXT("world_composite_fixture_scope"));
 FString Log;if(FParse::Value(Args,TEXT("AbsLog="),Log)&&(!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Log),Dir)||FPaths::GetExtension(Log)!=TEXT("log")))return Reject(TEXT("abs_log_scope"));
 if(!FParse::Value(Args,TEXT("StudioHanamiPreview02ManifestSHA1="),Expected)||!Preview02Hex(Expected,40))return Reject(TEXT("manifest_sha1"));
 const FString Manifest=Dir/TEXT("HanamiPreview02.manifest");FString Body;
 if(Preview02Digest(Manifest,4096)!=Expected||!FFileHelper::LoadFileToString(Body,*Manifest))return Reject(TEXT("manifest_read_or_digest"));
 TArray<FString> Lines;Body.ParseIntoArrayLines(Lines,false);
 // Exact full40 source, SHA1 loaded module, exact copy/content SHA256, decimal mask,
 // then actual combined qualification and owner review digests (fixture uses "-").
 if(Lines.Num()!=9||Lines[0]!=TEXT("HANAMI_PRIVATE_PREVIEW02")||Lines[1]!=(bOwnerProfile?TEXT("owner"):TEXT("fixture"))||Lines[2]!=Revision||!Preview02Hex(Lines[3],40)||!Preview02Hex(Lines[4],64)||!Preview02Hex(Lines[5],64))return Reject(TEXT("manifest_rows_or_identity"));
 const FString Module=FModuleManager::Get().GetModuleFilename(FName(TEXT("UnwrittenLands")));
 const bool ModuleUnderProject=!Module.IsEmpty()&&FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Module),Project/TEXT("Binaries/Win64"));
 const FString ActualDigest=ModuleUnderProject?Preview02Digest(Module,512ll*1024*1024):FString();
 const bool SameDLL=ModuleUnderProject&&ActualDigest==Lines[3];
 if(!SameDLL){UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_PREVIEW02_ADMISSION module_empty=%d module_under_project=%d module_read_sha1=%d module_digest_match=%d"),int32(Module.IsEmpty()),int32(ModuleUnderProject),int32(Preview02Hex(ActualDigest,40)),int32(SameDLL));}
 const Mask ExistingRequested=Lines[6]==TEXT("15")?Composed:Lines[6]==TEXT("1")?Control:Lines[6]==TEXT("399")?Transformation:Lines[6]==TEXT("257")?TransformationControl:Off;
 const Mask Requested=ExistingRequested!=Off?ExistingRequested:Lines[6]==TEXT("2447")?GroundGuildCandidate:Off;
 FString GroupMode;if(FParse::Value(Args,TEXT("StudioHanamiPreview02Grouped="),GroupMode)&&(!bFixtureProfile||
    !((GroupMode==TEXT("control")&&Requested==Control)||(GroupMode==TEXT("composed")&&Requested==Composed)||(GroupMode==TEXT("transformation")&&Requested==Transformation)||(GroupMode==TEXT("transformation-control")&&Requested==TransformationControl)||(GroupMode==TEXT("ground-guild")&&Requested==GroundGuildCandidate))))return Reject(TEXT("group_mask"));
 const bool DryValleyWitness=FParse::Param(Args,TEXT("StudioHanamiPreview02DryValleyWitness"));
 const bool ContinuousDryValley=FParse::Param(Args,TEXT("StudioHanamiPreview02ContinuousDryValley"));
 HanamiPreview02::LandscapeArm Landscape=HanamiPreview02::LandscapeArm::Off;
 if(HasLandscape){
    FString Value;if(!FParse::Value(Args,TEXT("StudioHanamiPreview02Landscape="),Value))return Reject(TEXT("landscape_value"));
    Landscape=Value==TEXT("candidate")?HanamiPreview02::LandscapeArm::Candidate:HanamiPreview02::LandscapeArm::Reference;
    const bool LandscapeAsync=FParse::Param(Args,TEXT("StudioHanamiPreview02AsyncRoute"));
    // Same physical landscape/ground roles and manifest, separate diagnostic
    // route beginning at mapped Geography. The full legacy gate is unchanged.
    const bool LandscapeAdmitted=HasMappedWave?
        (Landscape==HanamiPreview02::LandscapeArm::Candidate&&Requested==GroundGuildCandidate&&bFixtureProfile&&FApp::IsUnattended()&&SameDLL&&GroupMode==TEXT("ground-guild")&&!HasTriage&&DryValleyWitness&&ContinuousDryValley&&!LandscapeAsync):
        (LandscapePhoto||(LandscapeSubstrate&&HasTriage))?
          (Landscape==HanamiPreview02::LandscapeArm::Candidate&&Requested==GroundGuildCandidate&&bFixtureProfile&&FApp::IsUnattended()&&SameDLL&&GroupMode==TEXT("ground-guild")&&HasTriage&&DryValleyWitness&&ContinuousDryValley&&!LandscapeAsync):
          HasLandscapeGeo?
        (Landscape!=HanamiPreview02::LandscapeArm::Off&&Requested==GroundGuildCandidate&&bFixtureProfile&&FApp::IsUnattended()&&SameDLL&&GroupMode==TEXT("ground-guild")&&!HasTriage&&DryValleyWitness&&!LandscapeAsync&&
         (ContinuousDryValley==(Landscape==HanamiPreview02::LandscapeArm::Candidate))):
        AdmitLandscape(Landscape,Requested,bFixtureProfile,FApp::IsUnattended(),SameDLL,GroupMode==TEXT("ground-guild")&&!HasTriage,DryValleyWitness,ContinuousDryValley,LandscapeAsync);
    if(!LandscapeAdmitted||
       (!FPaths::GetCleanFilename(Dir).Contains(TEXT("-DryValley-"),ESearchCase::CaseSensitive)&&!CompactInletProfile)||
       ContinuousDryValley!=(FPaths::GetCleanFilename(Dir).Contains(TEXT("-ContinuousDryValley-"),ESearchCase::CaseSensitive)||NaturalInletBanks))return Reject(TEXT("landscape_geometry_scope"));
 }else if((DryValleyWitness||ContinuousDryValley)&&(!DryValleyWitness||!bFixtureProfile||Requested!=Transformation||GroupMode!=TEXT("transformation")||HasComposite||HasCold||HasCoat||HasPhotometric||HasContinuity||HasFar||!FParse::Param(Args,TEXT("StudioHanamiPreview02GeoTriage"))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-DryValley-"),ESearchCase::CaseSensitive)||ContinuousDryValley!=FPaths::GetCleanFilename(Dir).Contains(TEXT("-ContinuousDryValley-"),ESearchCase::CaseSensitive)))return Reject(TEXT("continuous_dry_valley_fixture_scope"));
 if((HasHorizon||LandscapeSubstrate)&&Landscape!=HanamiPreview02::LandscapeArm::Candidate)return Reject(TEXT("horizon_matching_valley_scope"));
 // A single disposable rich visual composition, never owner or individual
 // attribution. Independent raw arm selectors may not enter this profile.
 // Exact opt-in same new mapped woodland and candidate terrain for a
 // short independent fixed/auto photometric comparison. No raw materials,
 // new grass/fern role, wave, or other test arm may enter this route.
 // One unique MapPhoto token replaces redundant map filename tokens only
 // here, while all exact typed map flags remain mandatory (MAX_PATH).
 if(MappedRichPhoto){FString MapArm,PhotoArm;
    if(!bFixtureProfile||!FApp::IsUnattended()||!SameDLL||!RichPhoto||!HasTriage||HasLandscapeGeo||
       !HasMappedWoodland||!HasWoodlandMap||Landscape!=HanamiPreview02::LandscapeArm::Candidate||
       Requested!=GroundGuildCandidate||GroupMode!=TEXT("ground-guild")||!DryValleyWitness||!ContinuousDryValley||
       HasMappedWave||TerrainRaw||RichMapComposite||SharedSward||RichBrackenD||HasComposite||HasHorizon||HasLush||LandscapeSubstrate||HasCold||HasCoat||HasContinuity||HasFar||
       Seen.Contains(TEXT("studiohanamipreview02antirepeat"))||Seen.Contains(TEXT("studiohanamipreview02antirepeat3m"))||Seen.Contains(TEXT("studiohanamipreview02rockmossfinish"))||
       Seen.Contains(TEXT("studiohanamipreview02coherentgeology"))||Seen.Contains(TEXT("studiohanamipreview02asyncroute"))||
       !FPaths::GetCleanFilename(Dir).Contains(TEXT("-MapPhoto-"),ESearchCase::CaseSensitive)||
       !FParse::Value(Args,TEXT("StudioHanamiPreview02WoodlandMap="),MapArm)||MapArm!=TEXT("candidate")||
       !FParse::Value(Args,TEXT("StudioHanamiPreview02Photometric="),PhotoArm)||(PhotoArm!=TEXT("reference")&&PhotoArm!=TEXT("calibrated")))
       return Reject(TEXT("mapped_rich_photo_fixture_only"));
 }
 if(HasWoodlandMap&&!MappedRichPhoto&&(!HasRichVisual||!HasMappedWoodland||!HasLandscapeGeo||!bFixtureProfile||HasMappedWave||HasPhotometric||HasComposite||HasHorizon||HasLush||LandscapeSubstrate||(TerrainRaw&&!RichMapComposite)||SolarSpectrum||(!RichMapComposite&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-WoodlandMap-"),ESearchCase::CaseSensitive))))return Reject(TEXT("woodland_map_disposable_fixture_only"));
 // An explicitly non-attributable, disposable research composition; raw separate arms remain independent.
 if(RichMapComposite){FString MapArm,MaterialArm;
    if(!bFixtureProfile||!FApp::IsUnattended()||!SameDLL||!HasRichVisual||!HasMappedWoodland||!HasWoodlandMap||!TerrainRaw||!HasLandscapeGeo||LandscapePhoto||HasMappedWave||SolarSpectrum||HasPhotometric||HasComposite||HasHorizon||HasLush||LandscapeSubstrate||Requested!=GroundGuildCandidate||Landscape!=HanamiPreview02::LandscapeArm::Candidate||GroupMode!=TEXT("ground-guild")||!DryValleyWitness||!ContinuousDryValley||(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-RichMapComposite-"),ESearchCase::CaseSensitive)&&!CompactInletProfile)||!FParse::Value(Args,TEXT("StudioHanamiPreview02WoodlandMap="),MapArm)||MapArm!=TEXT("candidate")||!FParse::Value(Args,TEXT("StudioHanamiPreview02AntiRepeat="),MaterialArm)||MaterialArm!=TEXT("candidate"))return Reject(TEXT("rich_map_composite_fixture_only"));
 }else if(RichBrackenD||(SharedSward&&(HasWoodlandMap||Seen.Contains(TEXT("studiohanamipreview02antirepeat"))||LandscapePhoto||HasMappedWave)))return Reject(TEXT("rich_map_independent_feature_scope"));
 if(DryBranches&&(!DisposableFailFast||!RichMapComposite||!SameDLL||!FApp::IsUnattended()||!bFixtureProfile||
    !FPaths::GetCleanFilename(Dir).Contains(TEXT("-DryBranches-"),ESearchCase::CaseSensitive)))return Reject(TEXT("dry_branches_disposable_rich_fixture_only"));
 if(OakMargin&&(!DisposableFailFast||!RichMapComposite||!SameDLL||!FApp::IsUnattended()||!bFixtureProfile||
    !FPaths::GetCleanFilename(Dir).Contains(TEXT("-OakMargin-"),ESearchCase::CaseSensitive)))return Reject(TEXT("oak_margin_disposable_rich_fixture_only"));
 if(HasMappedWoodland&&!MappedRichPhoto&&(!bFixtureProfile||!FApp::IsUnattended()||!SameDLL||!HasLandscapeGeo||Landscape!=HanamiPreview02::LandscapeArm::Candidate||Requested!=GroundGuildCandidate||GroupMode!=TEXT("ground-guild")||!DryValleyWitness||!ContinuousDryValley||HasPhotometric||HasHorizon||HasLush||LandscapeSubstrate||HasComposite||Seen.Contains(TEXT("studiohanamipreview02coherentgeology"))||(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-MappedWoodland-"),ESearchCase::CaseSensitive)&&!CompactInletProfile)))return Reject(TEXT("mapped_woodland_fixture_only"));
 if(NaturalInletBanks&&(!SameDLL||Landscape!=HanamiPreview02::LandscapeArm::Candidate||Requested!=GroundGuildCandidate||GroupMode!=TEXT("ground-guild")||!DryValleyWitness||!ContinuousDryValley||!HasMappedWoodland||!HasWoodlandMap))return Reject(TEXT("natural_inlet_candidate_geometry"));
 if(MeadowRelief&&(!bFixtureProfile||!FApp::IsUnattended()||!SameDLL||!HasRichVisual||!HasMappedWoodland||!HasLandscapeGeo||
   Landscape!=HanamiPreview02::LandscapeArm::Candidate||Requested!=GroundGuildCandidate||GroupMode!=TEXT("ground-guild")||!DryValleyWitness||!ContinuousDryValley||
   HasPhotometric||HasMappedWave||((RichMapComposite||SharedSward||RichBrackenD||TerrainRaw)&&!NaturalInletBanks)||(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-MeadowRelief-"),ESearchCase::CaseSensitive)&&!CompactInletProfile)))return Reject(TEXT("meadow_relief_disposable_fixture_only"));
 if(HasRichVisual&&(!bFixtureProfile||!FApp::IsUnattended()||!SameDLL||(!HasLandscapeGeo&&!RichPhoto)||Landscape!=HanamiPreview02::LandscapeArm::Candidate||
    Requested!=GroundGuildCandidate||GroupMode!=TEXT("ground-guild")||HasHorizon||HasLush||LandscapeSubstrate||(HasPhotometric&&!RichPhoto)||
    Seen.Contains(TEXT("studiohanamipreview02coherentgeology"))||HasComposite||HasCold||HasCoat||HasContinuity||HasFar||(HasTriage&&!RichPhoto)||
    !DryValleyWitness||!ContinuousDryValley||(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-RichVisual-"),ESearchCase::CaseSensitive)&&!CompactInletProfile)))return Reject(TEXT("rich_visual_fixture_only"));
 if(SharedSward&&(!HasRichVisual||!bFixtureProfile||!FApp::IsUnattended()||(!RichMapComposite&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-SharedSward-"),ESearchCase::CaseSensitive))))return Reject(TEXT("shared_sward_fixture_only"));
 if(Seen.Contains(TEXT("studiohanamipreview02coherentgeology"))&&(!bFixtureProfile||!FApp::IsUnattended()||!HasLandscapeGeo||Landscape!=HanamiPreview02::LandscapeArm::Candidate||Requested!=GroundGuildCandidate||HasHorizon||HasPhotometric||LandscapeSubstrate||HasLush||
    !FPaths::GetCleanFilename(Dir).Contains(TEXT("-CoherentGeology-"),ESearchCase::CaseSensitive)))return Reject(TEXT("coherent_geology_fixture_only"));
 if(FParse::Param(Args,TEXT("StudioHanamiPreview02GeoTriage"))&&(!bFixtureProfile||Requested!=Transformation||GroupMode!=TEXT("transformation")||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-GeoTriage-"),ESearchCase::CaseSensitive)))return Reject(TEXT("geo_triage_fixture_scope"));
 if(FParse::Param(Args,TEXT("StudioHanamiPreview02OpticalTriage"))&&(!bFixtureProfile||!((Requested==Transformation&&GroupMode==TEXT("transformation"))||((HasComposite||LandscapePhoto||LandscapeSubstrate)&&Requested==GroundGuildCandidate&&GroupMode==TEXT("ground-guild")))||FParse::Param(Args,TEXT("StudioHanamiPreview02GeoTriage"))||!FParse::Param(Args,TEXT("StudioHanamiPreview02EyePair"))||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-OpticalTriage-"),ESearchCase::CaseSensitive)))return Reject(TEXT("optical_triage_fixture_scope"));
 if(FParse::Param(Args,TEXT("StudioHanamiPreview02ColdStartWitness"))&&(!bFixtureProfile||Requested!=Transformation))return Reject(TEXT("cold_start_composed_mask"));
 if(Seen.Contains(TEXT("studiohanamipreview02groundcontinuity"))&&(!bFixtureProfile||Requested!=Transformation||GroupMode!=TEXT("transformation")))return Reject(TEXT("ground_continuity_geometry_scope"));
 if(Seen.Contains(TEXT("studiohanamipreview02farsubstrate"))&&(!bFixtureProfile||Requested!=Transformation||GroupMode!=TEXT("transformation")))return Reject(TEXT("far_substrate_geometry_scope"));
 if(Seen.Contains(TEXT("studiohanamipreview02littercoat"))&&(!bFixtureProfile||Requested!=Transformation||GroupMode!=TEXT("transformation")))return Reject(TEXT("litter_coat_geometry_scope"));
 if(Requested==GroundGuildCandidate&&(!bFixtureProfile||GroupMode!=TEXT("ground-guild")||(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-GroundGuild-"),ESearchCase::CaseSensitive)&&!CompactInletProfile)))return Reject(TEXT("ground_guild_fixture_only"));
 if(HasPhotometric&&(!bFixtureProfile||!((Requested==Transformation&&GroupMode==TEXT("transformation")&&!HasLandscape)||(LandscapePhoto&&Requested==GroundGuildCandidate&&GroupMode==TEXT("ground-guild")&&Landscape==HanamiPreview02::LandscapeArm::Candidate))))return Reject(TEXT("photometric_geometry_scope"));
 HanamiPreview02::WorldCompositeArm CompositeArm=HanamiPreview02::WorldCompositeArm::Off;
 if(HasComposite){
   FString Value;
   if(!FParse::Value(Args,TEXT("StudioHanamiPreview02WorldComposite="),Value))return Reject(TEXT("world_composite_value"));
   CompositeArm=Value==TEXT("reference")?HanamiPreview02::WorldCompositeArm::Reference:HanamiPreview02::WorldCompositeArm::Candidate;
   // Exactly the same source/module/manifest admission as other disposable
   // fixtures. Native source graph, LOD, registration and physical seats
   // are observed in this process. No previous native trial is implied.
   if(!AdmitWorldComposite(CompositeArm,Requested,bFixtureProfile,FApp::IsUnattended(),SameDLL,true))return Reject(TEXT("world_composite_fixture_mask"));
 }
 const bool TransformationMenu=FParse::Param(Args,TEXT("StudioHanamiPreview02TransformationMenu"));
 if(FParse::Param(Args,TEXT("StudioHanamiPreview02AsyncRoute"))&&(!bFixtureProfile||HasTriage||
    !((Requested==Transformation&&GroupMode==TEXT("transformation"))||(Requested==TransformationControl&&GroupMode==TEXT("transformation-control"))||(HasLandscape&&Requested==GroundGuildCandidate&&GroupMode==TEXT("ground-guild")))||TransformationMenu||
    !FPaths::GetCleanFilename(Dir).Contains(TEXT("-AsyncRoute-"),ESearchCase::CaseSensitive)))return Reject(TEXT("async_route_fixture_only"));

 // Exactly one additional real menu fixture for the final composition. Never
 // a group/survey run and never a raw feature or an owner profile.
 if(TransformationMenu){
     FString Survey;
     if(!bFixtureProfile||Requested!=Transformation||!GroupMode.IsEmpty()||
        FParse::Value(Args,TEXT("StudioHanamiPreview02Survey="),Survey)||
        !FParse::Param(Args,TEXT("WildwoodStudioReview"))||FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||
        FParse::Param(Args,TEXT("StudioHanamiWalk"))||
        !FPaths::GetCleanFilename(Dir).Contains(TEXT("-TransformationMenu-"),ESearchCase::CaseSensitive))return Reject(TEXT("transformation_menu_scope"));
 }else if((Requested==Transformation||Requested==TransformationControl)&&(!bFixtureProfile||GroupMode!=(Requested==Transformation?TEXT("transformation"):TEXT("transformation-control"))))return Reject(TEXT("transformation_only_fixture"));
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
 if(CompoundNamed){
  const TCHAR* Expected=CompoundAggregateVisualNamed?TEXT("ART_CARPET_BANK_APRON_COMPOUND_WATER_PACKET_OPTICAL_V1"):CompoundRefNamed?TEXT("ART_CARPET_BANK_APRON_COMPOUND_WATER_REF_V1"):CompoundPacketNamed?TEXT("ART_CARPET_BANK_APRON_COMPOUND_WATER_PACKET_V1"):TEXT("ART_CARPET_BANK_APRON_COMPOUND_V1");
  if(Lines[7]!=Expected||Lines[8]!=FString::FromInt(int32(CompoundBits))||!HanamiCompoundArt::Valid(CompoundBits)||Requested!=GroundGuildCandidate)return Reject(TEXT("compound_manifest_exact_feature_bits"));
 }else if(AggregateNamed){
  if(Lines[7]!=(AggregateVisualNamed?TEXT("ART_CARPET_BANK_APRON_AGGREGATE_OPTICAL_V1"):TEXT("ART_CARPET_BANK_APRON_AGGREGATE_V1"))||Lines[8]!=TEXT("31")||SurfaceRiparianBits!=31||Requested!=GroundGuildCandidate)return Reject(TEXT("petal_aggregate_manifest_optional_bits"));
 }else if(ShelfNamed){
  if(Lines[7]!=TEXT("ART_CARPET_BANK_APRON_SHELF_V1")||Lines[8]!=TEXT("31")||SurfaceRiparianBits!=31||Requested!=GroundGuildCandidate)return Reject(TEXT("s07_shelf_manifest_optional_bits"));
 }else if(ApronNamed){
  const TCHAR* ExactApronManifest=WideRefNamed?TEXT("ART_CARPET_BANK_APRON_WIDE_LOW_WATER_REF_V1"):WidePacketNamed?TEXT("ART_CARPET_BANK_APRON_WIDE_LOW_WATER_PACKET_V1"):WideNamed?TEXT("ART_CARPET_BANK_APRON_WIDE_LOW_V1"):PacketRefNamed?TEXT("ART_CARPET_BANK_APRON_WATER_REF_V1"):PacketCandidateNamed?TEXT("ART_CARPET_BANK_APRON_WATER_PACKET_V1"):TEXT("ART_CARPET_BANK_APRON_V1");
  if(Lines[7]!=ExactApronManifest||Lines[8]!=FString::FromInt(int32(SurfaceRiparianBits))||Requested!=GroundGuildCandidate)return Reject(TEXT("carpet_bank_apron_manifest_optional_bits"));
 }else if(CarpetBankNamed){
  if(Lines[7]!=TEXT("ART_CARPET_BANK_V1")||Lines[8]!=FString::FromInt(int32(SurfaceRiparianBits))||Requested!=GroundGuildCandidate)return Reject(TEXT("carpet_bank_manifest_optional_bits"));
 }else if(SurfaceRiparianNamed){
  if(Lines[7]!=TEXT("ART_SURFACE_RIPARIAN_V1")||Lines[8]!=FString::FromInt(int32(SurfaceRiparianBits))||Requested!=GroundGuildCandidate)return Reject(TEXT("surface_riparian_manifest_optional_bits"));
 }else if(bFixtureProfile&&(Lines[7]!=TEXT("-")||Lines[8]!=TEXT("-")))return Reject(TEXT("fixture_review_rows"));
 const Mask Admitted=Admit({bOwnerProfile?HanamiPreview02::Owner:HanamiPreview02::Fixture,Requested,true,true,true,true,FApp::IsUnattended(),false,SameDLL,Reviewed});
 if(!Admitted)return Reject(SameDLL?TEXT("typed_policy"):TEXT("loaded_module_identity"));
 if(Admitted)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02 admitted=%u fixture=%d owner=%d publication=0"),Admitted,int32(bFixtureProfile),int32(bOwnerProfile));
 if(CompoundNamed&&Admitted){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_COMPOUND_ART_ADMISSION feature_bits=%u base_optional_bits=%u aggregate=%d shelf=%d water_arm=%u wide_low=%d optical_acceptance=0 independent_source_proof_required=1 owner=0 release=0"),CompoundBits,SurfaceRiparianBits,int32(AggregateSelected),int32(ShelfSelected),CompoundRefNamed?1u:CompoundPacketNamed?2u:0u,int32(WideSelected));}
 if(AggregateSelected&&Admitted){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_AGGREGATE_ADMISSION mask=31 exact_profile=1 physical_mantle=1 directional_apron=1 actual_source_private_required=1 owner=0 release=0"));}
 if(ShelfSelected&&Admitted){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_S07_SHELF_ADMISSION exact_profile=1 same_physical_recipe=1 native_live_clearance_required=1 owner=0 release=0"));}
 if(WideSelected&&Admitted)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WIDE_LOW_GRASS_ADMISSION exact_profile=1 optional_bits=%u existing_budget=1 independent_source_proof_required=1 owner=0 release=0"),SurfaceRiparianBits);
 if(PacketNamed&&Admitted)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PACKET_FRAMES_ADMISSION arm=%s exact_profile=1 manifest_optional_bits=%u same_terrain_required=1 owner=0 release=0"),PacketRefNamed?TEXT("reference"):TEXT("candidate"),SurfaceRiparianBits);
 if(ApronNamed&&Admitted)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_CARPET_BANK_APRON_ADMISSION exact_profile=1 full_hst_soil_base=1 manifest_optional_bits=%u physical_mantle=1 bank_nomination=1 s02_directional_apron=1 native_feature_proof_required=1 owner=0 release=0"),SurfaceRiparianBits);
 if(CarpetBankNamed&&Admitted)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_CARPET_BANK_ADMISSION exact_profile=1 full_hst_soil_base=1 manifest_optional_bits=%u physical_mantle=1 bank_nomination=1 native_feature_proof_required=1 owner=0 release=0"),SurfaceRiparianBits);
 if(SurfaceRiparianNamed&&!CarpetBankNamed&&Admitted)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_SURFACE_RIPARIAN_ADMISSION exact_profile=1 full_hst_soil_base=1 manifest_optional_bits=%u native_feature_proof_required=1 owner=0 release=0"),SurfaceRiparianBits);
 if(CompactArtProfile&&Admitted){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_OVERHAUL candidate=1 mask=%u atlas=0 low_leaf=1 detached_air=1 independent_source_admission_required=1 same_camera_claim=0 causal_attribution=0 visual_acceptance_pending=1 owner=0 release=0"),Admitted);}
 if(DetachedNamed&&Admitted)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DETACHED_AIR_ADMISSION candidate=%d source_branch_release=0 visual_prior=1 owner=0 release=0"),int32(DetachedPetals));
 if((DetachedFullerNamed||CompleteNamed)&&Admitted){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FULLER_AIR_ADMISSION candidate=1 original_botanical_scale=1 visual_prior=1 owner=0 release=0"));}
 if(NaturalArtPN&&Admitted){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PN_CONNECTED_INFILL_ADMISSION same_grass_owner=1 independent_root_wind_proof_required=1 owner=0 release=0"));}
 if(NaturalLandformsNamed&&Admitted){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_NATURAL_LANDFORMS candidate=1 new_physical_terrain=1 new_population_identity=1 exact_wet_required=1 native_geometry_pending=1 owner=0 release=0"));}
 if(CompleteNamed&&Admitted){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_COMPLETE candidate=1 mantle=1 shore=0 aprons=1 settled_grass=1 fuller_air=1 independent_native_proof_required=1 owner=0 release=0"));}
 if(CompactTravelProfile&&Admitted)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TRAVEL_GRASS_ADMISSION candidate=%d atlas=0 same_physical_recipe=1 same_renderer=1 release=0"),int32(TravelGrass));
 if(CompactTravelProfile&&TravelEcologyNamed&&Admitted){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TRAVEL_ECOLOGY_ADMISSION candidate=%d atlas=0 oak_margin=1 dry_branches=1 both_arms_same_ecology=1 owner=0 release=0"),int32(TravelGrass));}
 if(CompositeCalibrated&&Admitted){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_COMPOSITE_CALIBRATED mask=%u composite_calibrated=1 actual_lease_required=1 attribution=0 same_camera_claim=0 owner=0 release=0"),Admitted);}
 if(MappedRichPhoto){FString Arm;FParse::Value(Args,TEXT("StudioHanamiPreview02Photometric="),Arm);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MAPPED_RICH_PHOTOMETRIC map_arm=candidate candidate_geometry=1 mask=%u photo_arm=%s spectrum=%d optical_only=1 raw_material=0 new_grass=0 new_bracken=0 new_geography_claim=0 full_group=0 owner=0 release=0"),Admitted,*Arm,int32(SolarSpectrum));}
 if(DryBranches){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DRY_BRANCHES candidate=1 mask=%u source_receipt_required=1 near_only=1 no_old_ground_art_trial=1 owner=0 release=0"),Admitted);}
 if(OakMargin){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OAK_MARGIN candidate=1 mask=%u old_oak_source=1 source_seals_required=1 protected_cherry_signature=1 same_physical_terrain=1 native_contact_pending=1 owner=0 release=0"),Admitted);}
 if(RichMapComposite){
    if(NaturalInletBanks){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_RICH_MAP_COMPOSITE candidate=1 mask=%u woodland_map=1 antirepeat=1 encoded_raw=1 shared_sward_requested=%d bracken_d_requested=%d same_physical_terrain=0 natural_inlet=1 meadow_relief=%d independent_feature_receipts_required=1 attribution=0 same_camera_claim=0 owner=0 release=0"),Admitted,int32(SharedSward),int32(RichBrackenD),int32(MeadowRelief));}
    else{UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_RICH_MAP_COMPOSITE candidate=1 mask=%u woodland_map=1 antirepeat=1 encoded_raw=1 shared_sward_requested=%d bracken_d_requested=%d same_physical_terrain=1 independent_feature_receipts_required=1 attribution=0 same_camera_claim=0 owner=0 release=0"),Admitted,int32(SharedSward),int32(RichBrackenD));}
 }
 if(HasComposite){
    const bool CompositeCandidate=CompositeArm==HanamiPreview02::WorldCompositeArm::Candidate;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WORLD_COMPOSITE candidate=%d mask=%u litter_coat=%d oriented_litter=%d ground_guild=%d preexisting_native_required=0 per_feature_readback_required=1 combined_visual_only=1 attribution=0 owner=0 release=0"),int32(CompositeCandidate),Admitted,int32(CompositeCandidate),int32(CompositeCandidate),int32(CompositeCandidate));
 }
   if(HasRichVisual){
        if(RichPhoto){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_RICH_VISUAL_PHOTOMETRIC candidate=1 mask=%u candidate_geometry=1 substrate=1 coherent_geology=1 lush_guild=1 horizon=1 per_feature_readback_required=1 visual_optics_only=1 full_group=0 attribution=0 owner=0 release=0"),Admitted);
        }else{
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_RICH_VISUAL candidate=1 mask=%u candidate_geometry=1 substrate=1 coherent_geology=1 lush_guild=1 horizon=1 per_feature_readback_required=1 visual_geo_only=1 full_group=0 attribution=0 owner=0 release=0"),Admitted);
        }
   }
   if(LandscapeSubstrate){FString A;FParse::Value(Args,TEXT("StudioHanamiPreview02TerrainSubstrate="),A);UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LANDSCAPE_SUBSTRATE arm=%s candidate_geometry=1 same_material=1 same_lighting=1 no_root_claim=1 owner=0 release=0"),*A);}
   if(HasHorizon){
    FString HorizonArm;FParse::Value(Args,TEXT("StudioHanamiPreview02Horizon="),HorizonArm);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LANDSCAPE_HORIZON arm=%s candidate_geometry=1 mask=%u visual_geo_only=%d full_group=%d independent_photometric=0 native_geometry_pending=1 same_camera_claim=0 owner=0 release=0"),*HorizonArm,Admitted,int32(HasLandscapeGeo),int32(!HasLandscapeGeo));
 }
 if(HasLandscape){
    const bool ValleyCandidate=Landscape==HanamiPreview02::LandscapeArm::Candidate;
     if(LandscapePhoto||(LandscapeSubstrate&&!HasLandscapeGeo)){
         UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LANDSCAPE candidate=1 mask=%u continuous_dry_valley=1 ground_continuity=3 oriented_litter=1 ground_guild=1 async_route=0 full_group=0 visual_optics_only=1 same_camera_claim=0 attribution=0 owner=0 release=0"),Admitted);
         FString LightArm;FParse::Value(Args,TEXT("StudioHanamiPreview02Photometric="),LightArm);
         if(LandscapePhoto){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LANDSCAPE_PHOTOMETRIC candidate_geometry=1 mask=%u ground_continuity=3 oriented_litter=1 ground_guild=1 independent_solar_arm=%s optical_only=1 new_geography_claim=0 new_long_claim=0 owner=0 release=0"),Admitted,*LightArm);}
     }else if(HasMappedWave){
         UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LANDSCAPE candidate=1 mask=%u continuous_dry_valley=1 ground_continuity=3 oriented_litter=1 ground_guild=1 async_route=0 full_group=0 mapped_water_only=1 same_camera_claim=0 attribution=0 owner=0 release=0"),Admitted);
     }else if(HasLandscapeGeo){
         UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LANDSCAPE candidate=%d mask=%u continuous_dry_valley=%d ground_continuity=3 oriented_litter=1 ground_guild=1 async_route=0 full_group=0 visual_geo_only=1 same_camera_claim=0 attribution=0 owner=0 release=0"),int32(ValleyCandidate),Admitted,int32(ValleyCandidate));
    }else{
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LANDSCAPE candidate=%d mask=%u continuous_dry_valley=%d ground_continuity=3 oriented_litter=1 ground_guild=1 async_route=1 full_group=1 same_camera_claim=0 attribution=0 owner=0 release=0"),int32(ValleyCandidate),Admitted,int32(ValleyCandidate));
    }
 }
 return Admitted;
}
#endif
}
bool HanamiPreview04Owner(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 static const bool Admitted=ReadPreview04Owner();return Admitted;
#else
 return false;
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
bool IsExactArtApronProfile(const FString& Dir,const FString& Revision){
 return FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronAggregateOptical-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronAggregate-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronShelf-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WaterRef-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WaterPacket-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WideLow-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WideLowWaterRef-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WideLowWaterPacket-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompound-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterRef-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterPacketOptical-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||
        FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterPacket-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
}
#endif
}
bool HanamiPreview02ArtSurfaceRiparianScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 static const bool Admitted=[](){
  if(!FApp::IsUnattended()||HanamiPreview02Mask()!=HanamiPreview02::GroundGuildCandidate)return false;
  FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir))return false;
  FPaths::NormalizeDirectoryName(Dir);
  const FString Revision=Genesis::RunningBuild::Revision;
  return Revision.Len()==40&&FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&(FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtSurfaceRiparian-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBank-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||IsExactArtApronProfile(Dir,Revision));
 }();
 return Admitted;
#else
 return false;
#endif
}
bool HanamiPreview02ArtCarpetBankScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 static const bool Admitted=[](){
  if(!HanamiPreview02ArtSurfaceRiparianScope())return false;
  FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir))return false;
  FPaths::NormalizeDirectoryName(Dir);
  const FString Revision=Genesis::RunningBuild::Revision;
  return FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBank-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||IsExactArtApronProfile(Dir,Revision);
 }();
 return Admitted;
#else
 return false;
#endif
}
bool HanamiPreview02ArtCarpetBankApronScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 static const bool Admitted=[](){
  if(!HanamiPreview02ArtCarpetBankScope()||!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiS02DirectionalApron")))return false;
  FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir))return false;
  FPaths::NormalizeDirectoryName(Dir);
  const FString Revision=Genesis::RunningBuild::Revision;
  return IsExactArtApronProfile(Dir,Revision);
 }();
 return Admitted;
#else
 return false;
#endif
}
int32 HanamiPreview02WaterPacketFramesArm(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!HanamiPreview02ArtCarpetBankApronScope())return 0;
 FString Dir,Arm;
 if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiWaterPacketFrames="),Arm))return 0;
 FPaths::NormalizeDirectoryName(Dir);
 const FString Revision=Genesis::RunningBuild::Revision;
 if(Arm==TEXT("reference")&&(FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WaterRef-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WideLowWaterRef-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterRef-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)))return 1;
 if(Arm==TEXT("candidate")&&(FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WaterPacket-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WideLowWaterPacket-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterPacketOptical-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterPacket-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)))return 2;
#endif
 return 0;
}
bool HanamiPreview02WideLowGrass(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!HanamiPreview02ArtCarpetBankApronScope()||!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWideLowGrass")))return false;
 FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;
 FPaths::NormalizeDirectoryName(Dir);const FString Revision=Genesis::RunningBuild::Revision;
 return FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WideLow-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WideLowWaterRef-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-WideLowWaterPacket-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompound-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterRef-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive)||FPaths::GetCleanFilename(Dir).Equals(FString::Printf(TEXT("WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApronCompoundWaterPacket-r01"),*Revision.Left(4)),ESearchCase::CaseSensitive);
#else
 return false;
#endif
}
namespace {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
bool Preview02LandscapeGeoTriage(){return HanamiPreview02Mask()==HanamiPreview02::GroundGuildCandidate&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02LandscapeGeoTriage"));}
bool Preview02GeoTriage(){return HanamiPreview02Mask()==HanamiPreview02::Transformation&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02GeoTriage"));}
bool Preview02OpticalTriage(){return (HanamiPreview02Mask()==HanamiPreview02::Transformation||(HanamiPreview02Mask()==HanamiPreview02::GroundGuildCandidate&&HanamiPreview02CompositeArm()==HanamiPreview02::WorldCompositeArm::Candidate))&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02OpticalTriage"));}
std::atomic<unsigned>& Preview02PhaseOwner(){static std::atomic<unsigned> Stage{unsigned(Preview02OpticalTriage()?HanamiPreview02::GroupPhase::Forest:(Preview02LandscapeGeoTriage()||Preview02GeoTriage())?HanamiPreview02::GroupPhase::Geography:HanamiPreview02::GroupPhase::Long)};return Stage;}
bool Preview02HasGroup(){
    if(!FApp::IsUnattended()||!HanamiPreview02Scope()||HanamiPreview02MappedWaveArm()!=0)return false;
    static const bool Group=[](){FString Value;return FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02Grouped="),Value)&&(Value==TEXT("control")||Value==TEXT("composed")||Value==TEXT("transformation")||Value==TEXT("transformation-control")||Value==TEXT("ground-guild"));}();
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
        if(Preview02OpticalTriage()){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_GROUP_START phase=3 mask=%u frame=%llu single_world=1 release=0"),HanamiPreview02Mask(),Frame);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_OPTICAL_TRIAGE historical_long_geo_only=1 skipped_long=1 skipped_geography=1 new_long_claim=0 new_geo_claim=0 release=0"));
        }else if(Preview02LandscapeGeoTriage()){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_GROUP_START phase=2 mask=%u frame=%llu single_world=1 release=0"),HanamiPreview02Mask(),Frame);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LANDSCAPE_GEO_TRIAGE skipped_long=1 new_long_claim=0 new_full_group_claim=0 same_camera_claim=0 owner=0 release=0"));
        }else if(Preview02GeoTriage()){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_GROUP_START phase=2 mask=%u frame=%llu single_world=1 release=0"),HanamiPreview02Mask(),Frame);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_GEO_TRIAGE historical_long_only=1 skipped_long=1 new_long_claim=0 release=0"));
        }else{
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_GROUP_START phase=1 mask=%u frame=%llu single_world=1 release=0"),HanamiPreview02Mask(),Frame);
        }}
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
