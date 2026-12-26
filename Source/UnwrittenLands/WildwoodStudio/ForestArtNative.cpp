#include "ForestArtNative.h"
#include "HanamiOuterCanopyLOD.h"
#include "StudioHanamiOuterCanopyNative.h"
#include "StudioRiverShoreContactQuery.h"
#include "StudioYoungGrowthNative.h"
#include "StudioBrackenNearNative.h"
#include "StudioHanamiMaterialEvidence.h"
#include "StudioOakRuntimeMaterialEvidence.h"
#include "StudioOakRuntimeMaterialPrivate.h"
#include "StudioShrubOpticalNative.h"
#include "StudioShrubPopulationNative.h"
#include "StudioHanamiThe8FloorNative.h"
#include "../Horizon.h"
#include "GameFramework/GameStateBase.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiThe8FloorPrivate.h") && __has_include("StudioHanamiThe8CResearchPrivate.h")
#include "StudioHanamiThe8FloorPrivate.h"
#include "StudioHanamiThe8CResearchPrivate.h"
#define STUDIO_HANAMI_C_RESEARCH_PIN 1
#else
#define STUDIO_HANAMI_C_RESEARCH_PIN 0
#endif
#include "StudioSSSTrial.h"
#include "GrassBoundsTrial.h"
#include "PrimitiveSceneProxy.h"
#include "RHI.h"
#include "StudioRoute.h"
#include "HanamiHorizonEcology.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiBeachRosePrivate.h")
#include "StudioHanamiBeachRosePrivate.h"
#define STUDIO_BEACH_ROSE_PIN 1
#else
#define STUDIO_BEACH_ROSE_PIN 0
#endif
#include "StudioLeafTintEndpoint.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StudioWoodOcclusion.h"
#include "CC0ProductionSources.h"
#include "GroundArtTrialSources.h"
#include "Misc/SecureHash.h"
#include "Misc/FileHelper.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "../Verdant/LanternPalette.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "StaticMeshResources.h"
#include "Rendering/NaniteResources.h"
#include "Rendering/NaniteStreamingManager.h"
#include "RenderingThread.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "CollisionQueryParams.h"
#include "Animation/TransformProviderData.h"
#include "SkinningDefinitions.h"
#include "DynamicWindSkeletalData.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "PhysicsEngine/BodySetup.h"
#include "Misc/Crc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformTime.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_EDITOR
#include "SkinnedAssetCompiler.h"
#include "AssetCompilingManager.h"
#include "IAssetCompilingManager.h"
#include "StaticMeshCompiler.h"
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiYoshinoBCPrivate.h")
#include "StudioHanamiYoshinoBCPrivate.h"
#define STUDIO_YOSHINO_BC_PIN 1
#else
#define STUDIO_YOSHINO_BC_PIN 0
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioYoshinoPrivate.h")
#include "StudioYoshinoPrivate.h"
#define STUDIO_YOSHINO_PIN 1
#else
#define STUDIO_YOSHINO_PIN 0
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiIndyAdultPrivate.h")
#include "StudioHanamiIndyAdultPrivate.h"
#define STUDIO_INDY_ADULT_PIN 1
#else
#define STUDIO_INDY_ADULT_PIN 0
#endif

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioOakCohortPrivate.h")
#include "StudioOakCohortPrivate.h"
#define STUDIO_OAK_COHORT_PIN 1
#else
#define STUDIO_OAK_COHORT_PIN 0
#endif
namespace WildwoodStudio::ForestArt
{
namespace Sources
{
#include "../Verdant/LanternAssets.inl"
inline constexpr const TCHAR* Aspen[]={TEXT("/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_A"),TEXT("/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_B"),TEXT("/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_C")};
inline constexpr const TCHAR* AlderYoung[]={TEXT("/Game/BlackAlder/Geometry/SimpleWind/SM_BlackAlder_Sapling_01"),TEXT("/Game/BlackAlder/Geometry/SimpleWind/SM_BlackAlder_Sapling_05"),TEXT("/Game/BlackAlder/Geometry/SimpleWind/SM_BlackAlder_Seedling_01")};
inline constexpr const TCHAR* AlderWindMPC=TEXT("/Game/MSPresets/MS_Foliage_Material/MaterialParameterCollection/MPC_GlobalFoliageActor");
inline constexpr const TCHAR* AlderWindLeaf=TEXT("/Game/BlackAlder/RuntimeWind/MI_BlackAlder_Sapling_TwoSided");
inline constexpr const TCHAR* Yoshino=TEXT("/Game/Megaplant_Library/Tree_Yoshino_Cherry/Tree_Yoshino_Cherry_01/SK_Yoshino_Cherry_01_A");
inline constexpr const TCHAR* OakCohort=TEXT("/Game/Megaplant_Library/Tree_English_Oak/Tree_English_Oak_Forest_01/SK_English_Oak_Forest_01_A");
inline constexpr const TCHAR* AspenYoung[]={TEXT("/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_D")};
}
static_assert(UE_ARRAY_COUNT(CC0ShrubMiddle)==Variants(Role::ShrubMiddle)&&UE_ARRAY_COUNT(CC0ShrubFringe)==Variants(Role::ShrubFringe)&&UE_ARRAY_COUNT(CC0Nettle)==Variants(Role::Nettle)&&UE_ARRAY_COUNT(CC0LivingMoss)==Variants(Role::LivingMoss)&&UE_ARRAY_COUNT(CC0ScanDeadfall)==Variants(Role::ScanDeadfall)&&UE_ARRAY_COUNT(CC0ScanRoot)==Variants(Role::ScanRoot));
static bool ShadeUnderstoryScope(const TCHAR* Args){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Dir,Transport,EVText,Value;float EV=0.f;
    if(LocalPreviewRequested()||ReviewedV2Requested()||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("StudioShadeUnderstoryTrial"))||
       FParse::Value(Args,TEXT("StudioShadeUnderstoryTrial="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir)||
       !FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
       !FParse::Value(Args,TEXT("StudioFixedEV="),EVText)||!LexTryParseString(EV,*EVText)||!FMath::IsNearlyEqual(EV,-4.614979f,.0001f))return false;
    FPaths::NormalizeDirectoryName(Dir);
    if(FPaths::IsRelative(Dir)||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
       !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-ShadeUnderstory-")))return false;
    for(const TCHAR* F:{TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioGroundTrial"),TEXT("WildwoodStudioCoverage"),TEXT("StudioCC0Production"),TEXT("StudioReferenceVolume"),TEXT("StudioLightingReadback"),TEXT("StudioSeatWitness"),TEXT("StudioGroundFootprintWitness"),TEXT("StudioGroundLifeWitness"),TEXT("StudioHydraulicWitness"),TEXT("StudioHydraulicCloseWitness"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("RenderOffscreen"),TEXT("SaveToUserDir")})if(!FParse::Param(Args,F))return false;
    for(const TCHAR* F:{TEXT("StudioShadeCoverageTrial"),TEXT("StudioHumidForestFloorTrial"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioGroundWeightsA"),TEXT("StudioGroundWeightsB"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioDuffBedsMaterial"),TEXT("StudioDuffBedsGeometry"),TEXT("StudioDuffTileableRockTrial"),TEXT("StudioDuffHabitatOpticsWitness"),TEXT("StudioDuffHabitatOpticsTrial"),TEXT("StudioPhotographicReliefTrial"),TEXT("StudioTileableRockTrial"),TEXT("StudioTileableRockWitness"),TEXT("StudioSteepSlopeMaterial"),TEXT("StudioSteepSlopeMaterialV2"),TEXT("StudioSteepSlopeMaterialV3"),TEXT("StudioSlopeFaceWitness"),TEXT("StudioRockShelfReliefTrial"),TEXT("StudioShelfTileableRockPair"),TEXT("StudioSlopeShelves"),TEXT("StudioGroundArtTrial"),TEXT("StudioLitterDrifts"),TEXT("StudioMossColonies"),TEXT("StudioCanopyGroundResponse"),TEXT("StudioCanopyTransect"),TEXT("StudioVendorGrassTrial"),TEXT("StudioVendorGrassDenseTrial"),TEXT("StudioVendorGrassMeadowTrial"),TEXT("StudioHanamiYoshinoTrial"),TEXT("StudioHanamiGeographySurvey"),TEXT("StudioHanamiWalk"),TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioGrassSwardPilot"),TEXT("StudioGrassSwardLush"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioHanamiSourceStudy"),TEXT("StudioMixedForestWalk"),TEXT("StudioOakCohort"),TEXT("StudioPveGapSurvey"),TEXT("StudioMaterialMatched"),TEXT("StudioSurfaceReadback"),TEXT("StudioReferenceGrade"),TEXT("StudioReferenceKey"),TEXT("StudioHighlightContrastTrial"),TEXT("StudioDirectKeyTrial"),TEXT("StudioWaveActionPreview"),TEXT("StudioWaterWeatherWitness"),TEXT("StudioWaterGustSeries")})if(FParse::Param(Args,F))return false;
    return !FParse::Value(Args,TEXT("StudioMaterialBuffer="),Value)&&!FParse::Value(Args,TEXT("StudioSlopeDiagnosticMode="),Value)&&!FParse::Value(Args,TEXT("StudioSlopeDiagnosticSequence="),Value);
#else
    return false;
#endif
}
static bool ShadeCoverageScope(const TCHAR* Args){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Dir,Transport,EVText,Value;float EV=0.f;
    if(LocalPreviewRequested()||ReviewedV2Requested()||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("StudioShadeCoverageTrial"))||
       FParse::Value(Args,TEXT("StudioShadeCoverageTrial="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir)||
       !FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
       !FParse::Value(Args,TEXT("StudioFixedEV="),EVText)||!LexTryParseString(EV,*EVText)||!FMath::IsNearlyEqual(EV,-4.614979f,.0001f))return false;
    FPaths::NormalizeDirectoryName(Dir);
    if(FPaths::IsRelative(Dir)||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
       !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-ShadeArea-")))return false;
    for(const TCHAR* F:{TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioGroundTrial"),TEXT("WildwoodStudioCoverage"),TEXT("StudioCC0Production"),TEXT("StudioReferenceVolume"),TEXT("StudioLightingReadback"),TEXT("StudioSeatWitness"),TEXT("StudioGroundFootprintWitness"),TEXT("StudioGroundLifeWitness"),TEXT("StudioHydraulicWitness"),TEXT("StudioHydraulicCloseWitness"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("RenderOffscreen"),TEXT("SaveToUserDir")})if(!FParse::Param(Args,F))return false;
    for(const TCHAR* F:{TEXT("StudioShadeUnderstoryTrial"),TEXT("StudioHumidForestFloorTrial"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioGroundWeightsA"),TEXT("StudioGroundWeightsB"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioDuffBedsMaterial"),TEXT("StudioDuffBedsGeometry"),TEXT("StudioDuffTileableRockTrial"),TEXT("StudioDuffHabitatOpticsWitness"),TEXT("StudioDuffHabitatOpticsTrial"),TEXT("StudioPhotographicReliefTrial"),TEXT("StudioTileableRockTrial"),TEXT("StudioTileableRockWitness"),TEXT("StudioSteepSlopeMaterial"),TEXT("StudioSteepSlopeMaterialV2"),TEXT("StudioSteepSlopeMaterialV3"),TEXT("StudioSlopeFaceWitness"),TEXT("StudioRockShelfReliefTrial"),TEXT("StudioShelfTileableRockPair"),TEXT("StudioSlopeShelves"),TEXT("StudioGroundArtTrial"),TEXT("StudioLitterDrifts"),TEXT("StudioMossColonies"),TEXT("StudioCanopyGroundResponse"),TEXT("StudioCanopyTransect"),TEXT("StudioVendorGrassTrial"),TEXT("StudioVendorGrassDenseTrial"),TEXT("StudioVendorGrassMeadowTrial"),TEXT("StudioHanamiYoshinoTrial"),TEXT("StudioHanamiGeographySurvey"),TEXT("StudioHanamiWalk"),TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioGrassSwardPilot"),TEXT("StudioGrassSwardLush"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioHanamiSourceStudy"),TEXT("StudioMixedForestWalk"),TEXT("StudioOakCohort"),TEXT("StudioPveGapSurvey"),TEXT("StudioMaterialMatched"),TEXT("StudioSurfaceReadback"),TEXT("StudioReferenceGrade"),TEXT("StudioReferenceKey"),TEXT("StudioHighlightContrastTrial"),TEXT("StudioDirectKeyTrial"),TEXT("StudioWaveActionPreview"),TEXT("StudioWaterWeatherWitness"),TEXT("StudioWaterGustSeries")})if(FParse::Param(Args,F))return false;
    return !FParse::Value(Args,TEXT("StudioMaterialBuffer="),Value)&&!FParse::Value(Args,TEXT("StudioSlopeDiagnosticMode="),Value)&&!FParse::Value(Args,TEXT("StudioSlopeDiagnosticSequence="),Value);
#else
    return false;
#endif
}
static bool CC0Enabled()
{
    if(WildwoodStudio::LocalPreviewCommandScope()||WildwoodStudio::HanamiLocalAttendedCommandScope())return true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    return FApp::IsUnattended()&&FParse::Param(Args,TEXT("StudioCC0Production"))&&FParse::Param(Args,TEXT("WildwoodStudioProject"))&&
        (FParse::Param(Args,TEXT("WildwoodStudioReview"))||FParse::Param(Args,TEXT("WildwoodStudioCoverage")))&&
        FParse::Param(Args,TEXT("WaymarkTest"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("SaveToUserDir"))&&FParse::Value(Args,TEXT("UserDir="),Dir)&&
        FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-"));
#else
    return false; // Until a separately qualified release admission exists.
#endif
}
static const GroundArtTrial::Source* GroundSpec(Role K,unsigned V)
{
    if(!GroundAccent(K)||V>=Variants(K)||GroundArtTrial::ApprovedCount!=13)return nullptr;
    const unsigned Index=K==Role::GroundBranch?V:K==Role::GroundTuft?3+V:8+V;
    return &GroundArtTrial::Sources[Index];
}
static bool GroundArtRequested()
{
    return FParse::Param(FCommandLine::Get(),TEXT("StudioGroundArtTrial"));
}
static bool DryBranchesRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02DryBranches"));}
static bool DryBranchesScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Dir;
    return DryBranchesRequested()&&!GroundArtRequested()&&FApp::IsUnattended()&&HanamiPreview02Scope()&&HanamiPreview02RichMapComposite()&&
      FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-DryBranches-"),ESearchCase::CaseSensitive);
#else
    return false;
#endif
}
static bool GroundArtSourceRequested(Role K){return GroundArtRequested()||(K==Role::GroundBranch&&DryBranchesScope());}
static bool GroundArtExactAdmission(FString& Error)
{
    if(!GroundArtRequested()&&!DryBranchesScope())return false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    if(!FApp::IsUnattended()||!FParse::Param(Args,TEXT("WildwoodStudioProject"))||
       !(FParse::Param(Args,TEXT("WildwoodStudioReview"))||FParse::Param(Args,TEXT("WildwoodStudioCoverage")))||
       !FParse::Param(Args,TEXT("WaymarkTest"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
       !FParse::Param(Args,TEXT("SaveToUserDir"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||
       !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
       !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-"))||
       GroundArtTrial::ApprovedCount!=13||GroundArtTrial::SealCount<26||
       FCString::Strlen(GroundArtTrial::ReceiptSHA1)!=40||FCString::Strlen(GroundArtTrial::ReceiptSHA256)!=64)
    {Error=TEXT("Ground art trial exact private approval missing");return false;}
    const auto Match=[](const FString& Path,const TCHAR* Expected)
    {
        TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;
        uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);
        return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
    };
    if(!Match(FPaths::Combine(Dir,TEXT("StudioGroundArtTrialReceipt.json")),GroundArtTrial::ReceiptSHA1))
    {Error=TEXT("Ground art trial receipt differs from approved native fresh source");return false;}
    for(unsigned I=0;I<GroundArtTrial::SealCount;++I)
    {
        const auto& S=GroundArtTrial::Seals[I];const FString File=S.File;
        if((!File.StartsWith(TEXT("Content/Foundry/StudioGroundArtCC0/"))&&
            File!=TEXT("Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset"))||
            File.Contains(TEXT(".."))||!Match(FPaths::Combine(FPaths::ProjectDir(),File),S.SHA1))
        {Error=TEXT("Ground art trial exact native package seal differs");return false;}
    }
    for(unsigned I=0;I<GroundArtTrial::ApprovedCount;++I)
    {
        const auto& S=GroundArtTrial::Sources[I];
        if(!S.Package||!S.Material||!S.Triangles||!S.Slots||S.WidthM<=0.||S.DepthM<=0.||S.HeightM<=0.)
        {Error=TEXT("Ground art exact approved source table invalid");return false;}
    }
    if(DryBranchesScope()){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DRY_BRANCH_SOURCE_SEALS exact_table=13 source_forms=3 low_candidates=2 receipt_sha256=%s owner=0 release=0"),GroundArtTrial::ReceiptSHA256);}
    else {UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_ART_TRIAL admitted=13 fresh_receipt_sha256=%s actual_visual_pending=1"),GroundArtTrial::ReceiptSHA256);}
    return true;
#else
    Error=TEXT("Ground art trial cannot run in ordinary gameplay or shipping");return false;
#endif
}
static const CC0Source* CC0Spec(Role K,unsigned V)
{
    if(V>=Variants(K))return nullptr;
    switch(K){case Role::ShrubMiddle:return &CC0ShrubMiddle[V];case Role::ShrubFringe:return &CC0ShrubFringe[V];
    case Role::Nettle:return &CC0Nettle[V];case Role::LivingMoss:return &CC0LivingMoss[V];
    case Role::ScanDeadfall:return &CC0ScanDeadfall[V];case Role::ScanRoot:return &CC0ScanRoot[V];default:return nullptr;}
}
const TCHAR* SourcePackage(Role K,unsigned VariantIndex)
{
    if(VariantIndex>=Variants(K))return nullptr;
    if(const auto* S=CC0Spec(K,VariantIndex))return S->Package;
    if(const auto* S=GroundSpec(K,VariantIndex))return S->Package;
    switch(K){
    case Role::Spruce:return Sources::Spruce[VariantIndex];case Role::Aspen:return Sources::Aspen[VariantIndex];case Role::OakCohort:return Sources::OakCohort;case Role::Yoshino:return VariantIndex==0?Sources::Yoshino:VariantIndex==YoshinoBC::B?TEXT("/Game/Megaplant_Library/Tree_Yoshino_Cherry/Tree_Yoshino_Cherry_01/SK_Yoshino_Cherry_01_B"):VariantIndex==YoshinoBC::C?TEXT("/Game/Megaplant_Library/Tree_Yoshino_Cherry/Tree_Yoshino_Cherry_01/SK_Yoshino_Cherry_01_C"):VariantIndex==IndyAdultYoshinoVariant?TEXT("/Game/CherryBlossomTrees/Meshes/Trees/SK_Cherry_A_Blossom"):nullptr;
    case Role::BeachRose:{
        constexpr const TCHAR* Rose[]={TEXT("/Game/Megaplant_Library/Shrub_Beach_Rose/Shrub_Beach_Rose_01/SK_Beach_Rose_01_A"),TEXT("/Game/Megaplant_Library/Shrub_Beach_Rose/Shrub_Beach_Rose_01/SK_Beach_Rose_01_B"),TEXT("/Game/Megaplant_Library/Shrub_Beach_Rose/Shrub_Beach_Rose_01/SK_Beach_Rose_01_C"),TEXT("/Game/Megaplant_Library/Shrub_Beach_Rose/Shrub_Beach_Rose_01/SK_Beach_Rose_01_D")};return VariantIndex<UE_ARRAY_COUNT(Rose)?Rose[VariantIndex]:nullptr;}
    case Role::SpruceYoung:return Sources::SpruceSapling[VariantIndex];case Role::AspenYoung:return Sources::AspenYoung[VariantIndex];case Role::AlderYoung:return Sources::AlderYoung[VariantIndex];
    case Role::Fern:return Sources::Fern[VariantIndex];case Role::Grass:return Sources::Grass[VariantIndex];case Role::Flower:return Sources::Flower[VariantIndex];
    case Role::Moss:return Sources::Moss[VariantIndex];case Role::Stone:return Sources::Stone[VariantIndex];case Role::Root:return Sources::Roots[VariantIndex];
    case Role::Deadwood:return Sources::Log[VariantIndex];case Role::Stump:return Sources::Stump[VariantIndex];case Role::Cliff:return Sources::Cliff[VariantIndex];default:return nullptr;}
}
FString ExactObjectPath(const TCHAR* Package)
{
    if(!Package)return {};
    const FString Path=Package;FString Name;
    if(!Path.Split(TEXT("/"),nullptr,&Name,ESearchCase::CaseSensitive,ESearchDir::FromEnd))return {};
    return Path+TEXT(".")+Name;
}
template<class T>T* Resolve(const TCHAR* Package)
{
    const FString Path=ExactObjectPath(Package);return Path.IsEmpty()?nullptr:LoadObject<T>(nullptr,*Path);
}
namespace
{
// The studio art path is independent of Lantern's full palette validation.
// Unlike that legacy path, it formerly read asynchronous render data just
// after LoadObject. Wait only on the exact eight required skinned objects,
// never substitute a regular tree or relax the actual Nanite-data gate.
struct FSkinReadiness
{
    bool Loaded=false,ExactSource=false,Compiling=false,RenderData=false,NaniteData=false,Materials=false,Bounds=false;
    int32 AssetNanite=-1;
    bool Ready()const{return Loaded&&ExactSource&&!Compiling&&AssetNanite!=0&&RenderData&&NaniteData&&Materials&&Bounds;}
};
FSkinReadiness InspectSkin(USkeletalMesh* Mesh,Role K,unsigned VariantIndex,const TCHAR* Stage)
{
    FSkinReadiness Out;Out.Loaded=Mesh!=nullptr;Out.ExactSource=Mesh&&Mesh->GetPathName()==ExactObjectPath(SourcePackage(K,VariantIndex));Out.Compiling=Mesh&&Mesh->IsCompiling();
    // Query renderer/asset data only after async ownership has completed.
    if(Mesh&&!Out.Compiling)
    {
#if WITH_EDITORONLY_DATA
        Out.AssetNanite=int32(Mesh->IsNaniteEnabled());
#endif
        const auto* Data=Mesh->GetResourceForRendering();Out.RenderData=Data!=nullptr;Out.NaniteData=Data&&Data->HasValidNaniteData();
        Out.Materials=!Mesh->GetMaterials().IsEmpty();for(const auto& Mat:Mesh->GetMaterials())if(!Mat.MaterialInterface)Out.Materials=false;
        const FBox Bounds=Mesh->GetBounds().GetBox();const FVector D=Bounds.GetSize();Out.Bounds=Bounds.IsValid&&D.GetMin()>0.&&!D.ContainsNaN();
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SKIN_ADMISSION stage=%s role=%u variant=%u requested=%s actual=%s loaded=%d exact_source=%d compiling=%d asset_nanite=%d render_data=%d nanite_data=%d materials=%d bounds=%d ready=%d"),Stage,unsigned(K),VariantIndex,SourcePackage(K,VariantIndex),*GetPathNameSafe(Mesh),int32(Out.Loaded),int32(Out.ExactSource),int32(Out.Compiling),Out.AssetNanite,int32(Out.RenderData),int32(Out.NaniteData),int32(Out.Materials),int32(Out.Bounds),int32(Out.Ready()));
    return Out;
}
FString SkinFailure(const FSkinReadiness& State,Role K,unsigned V)
{
    const TCHAR* Reason=!State.Loaded?TEXT("object load"):!State.ExactSource?TEXT("source redirect or mismatch"):State.Compiling?TEXT("async compilation still active"):
        State.AssetNanite==0?TEXT("authored Nanite disabled"):!State.RenderData?TEXT("missing render resource"):!State.NaniteData?TEXT("required valid Nanite render data absent"):
        !State.Materials?TEXT("material slots missing"):TEXT("native bounds invalid");
    return FString::Printf(TEXT("Studio skeletal source rejected (%s): %s asset_nanite=%d"),Reason,SourcePackage(K,V),State.AssetNanite);
}
bool EnsureSkinReady(USkeletalMesh* Mesh,Role K,unsigned V,FString& Error)
{
#if WITH_EDITOR
    if(Mesh&&Mesh->IsCompiling())
    {
        InspectSkin(Mesh,K,V,TEXT("tile_before_finish"));
        TStrongObjectPtr<USkeletalMesh> Keep(Mesh);TArray<USkinnedAsset*> Pending={Mesh};
        const double Start=FPlatformTime::Seconds();
        FSkinnedAssetCompilingManager::Get().FinishCompilation(Pending);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SKIN_FINISH scope=tile objects=1 seconds=%.3f"),FPlatformTime::Seconds()-Start);
    }
#endif
    // Only log a tile failure here; the complete measured palette has its own
    // exact per-source logs. Subsequent resident tiles still fail closed.
    if(Mesh&&Mesh->GetPathName()==ExactObjectPath(SourcePackage(K,V))&&!Mesh->IsCompiling()&&Mesh->GetResourceForRendering()&&Mesh->GetResourceForRendering()->HasValidNaniteData()&&!Mesh->GetMaterials().IsEmpty()&&Mesh->GetBounds().GetBox().IsValid)
        return true;
    const auto State=InspectSkin(Mesh,K,V,TEXT("tile_reject"));Error=SkinFailure(State,K,V);return false;
}
bool EnsureScanReady(UStaticMesh* Mesh,Role K,unsigned V,FString& Error)
{
#if WITH_EDITOR
    if(Mesh&&Mesh->IsCompiling())
    {
        TStrongObjectPtr<UStaticMesh> Keep(Mesh);TArray<UStaticMesh*> Pending={Mesh};const double Start=FPlatformTime::Seconds();
        FStaticMeshCompilingManager::Get().FinishCompilation(Pending);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SCAN_FINISH role=%u variant=%u source=%s objects=1 seconds=%.3f"),unsigned(K),V,SourcePackage(K,V),FPlatformTime::Seconds()-Start);
    }
#endif
    if(Mesh&&Mesh->GetPathName()==ExactObjectPath(SourcePackage(K,V))&&!Mesh->IsCompiling()&&Mesh->HasValidRenderData(true))return true;
    const bool Compiling=Mesh&&Mesh->IsCompiling();const bool Data=Mesh&&!Compiling&&Mesh->HasValidRenderData(true);
    Error=FString::Printf(TEXT("Studio scan rejected: %s loaded=%d compiling=%d render_data=%d"),SourcePackage(K,V),int32(Mesh!=nullptr),int32(Compiling),int32(Data));return false;
}
}
#if WITH_EDITOR
// UE5.9 exposes the registered DynamicWind manager via the public engine
// interface. Its object-specific override is not implemented. Finish only
// this manager, not unrelated static/skeletal/material/shader compilation.
// Exact requested metadata still must independently report ready afterwards.
static bool FinishDynamicWindMetadata(UDynamicWindSkeletalData& Meta,FString& Error)
{
    if(!Meta.IsCompiling())return true;
    IAssetCompilingManager* WindManager=nullptr;
    for(auto* Manager:FAssetCompilingManager::Get().GetRegisteredManagers())
        if(Manager&&Manager->GetAssetTypeName()==FName(TEXT("UE-DynamicWindMeshBoneData"))){
            if(WindManager){Error=TEXT("Ambiguous DynamicWind compiling manager");return false;}
            WindManager=Manager;
        }
    if(!WindManager){Error=TEXT("Missing exact DynamicWind compiling manager");return false;}
    const int32 Before=WindManager->GetNumRemainingAssets();
    WindManager->FinishAllCompilation();
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_METADATA_FINISH manager=UE-DynamicWindMeshBoneData before=%d after=%d exact_ready=%d unrelated_finish=0"),
        Before,WindManager->GetNumRemainingAssets(),int32(!Meta.IsCompiling()));
    if(Meta.IsCompiling()){Error=TEXT("Exact DynamicWind metadata still compiling");return false;}
    return true;
}
#endif
static bool AdmitOakCohort(CrownMetrics& Measured,FString& Error,FStudioWindModeLease& Wind)
{
    if(!OakCohortRequested())return true;
#if STUDIO_OAK_COHORT_PIN
    FString Dir;
    if(!OakCohortCommandScope()||!Measured.CC0Production||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||!OakCohortPrivate::ApprovedWoodProfile){Error=TEXT("Exact private oak cohort scope and wood profile required");return false;}
    const auto Match=[](const FString& File,const TCHAR* Expected){
        TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.IsEmpty())return false;
        uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
    };
    if(!OakRuntimeMaterialPrivate::Approved||!Match(Dir/TEXT("StudioOakRuntimeMaterialReceipt.json"),OakRuntimeMaterialPrivate::ReceiptSHA1)||UE_ARRAY_COUNT(OakRuntimeMaterialPrivate::GraphFiles)!=24||UE_ARRAY_COUNT(OakRuntimeMaterialPrivate::GraphSHA1)!=24){Error=TEXT("Private Oak fresh plugin-disabled runtime material approval required; do not render fallback oak");return false;}
    TSet<FString> RuntimeGraphSeen;for(int32 GraphIndex=0;GraphIndex<24;++GraphIndex){const FString GraphFile=OakRuntimeMaterialPrivate::GraphFiles[GraphIndex];if(!GraphFile.StartsWith(TEXT("Content/Megaplant_Library/RuntimeMaterials/"))||GraphFile.Contains(TEXT(".."))||RuntimeGraphSeen.Contains(GraphFile)||!Match(FPaths::Combine(FPaths::ProjectDir(),GraphFile),OakRuntimeMaterialPrivate::GraphSHA1[GraphIndex])){Error=TEXT("Exact Oak shared runtime material graph seal differs");return false;}RuntimeGraphSeen.Add(GraphFile);}
    if(!Match(Dir/TEXT("StudioOakCohortReceipt.json"),OakCohortPrivate::ReceiptSHA1)||UE_ARRAY_COUNT(OakCohortPrivate::ContentFiles)!=46||UE_ARRAY_COUNT(OakCohortPrivate::ContentSHA1)!=46){Error=TEXT("Exact Oak cohort authority receipt differs");return false;}
    TSet<FString> Seen;
    for(int32 I=0;I<46;++I){
        const FString File=OakCohortPrivate::ContentFiles[I];
        if(!File.StartsWith(TEXT("Content/Megaplant_Library/Tree_English_Oak/"))||File.Contains(TEXT(".."))||Seen.Contains(File)||!Match(FPaths::Combine(FPaths::ProjectDir(),File),OakCohortPrivate::ContentSHA1[I])){Error=TEXT("Exact Oak original source package seal differs");return false;}Seen.Add(File);
    }
    auto* Mesh=Resolve<USkeletalMesh>(Sources::OakCohort);if(!EnsureSkinReady(Mesh,Role::OakCohort,0,Error))return false;
    if(!Mesh->IsNaniteAssembly()||!Mesh->HasCachedNaniteAssemblyReferences()||Mesh->HasAnyDependenciesCompiling()||!Mesh->GetSkeleton()){Error=TEXT("Actual Oak assembled source not ready");return false;}
    auto* Meta=const_cast<UDynamicWindSkeletalData*>(Mesh->GetAssetUserData<UDynamicWindSkeletalData>());
    if(!Meta||!Meta->bIsEnabled||Meta->GetOuter()!=Mesh||Meta->SimulationGroups.Num()!=3||Mesh->GetRefSkeleton().GetRawBoneNum()!=636){Error=TEXT("Exact Oak native root/branch rig differs");return false;}
    if(Meta->MeshBoneData.Num()!=636&&!Meta->IsCompiling())Meta->RegenerateMeshBoneDataIfNeeded();
    // Only the explicit isolated fixture admits this cold source. Actual engine
    // derived cache readiness is required, with no authoring asset save.
    if(Meta->IsCompiling()&&!FinishDynamicWindMetadata(*Meta,Error))return false;
    int32 Trunks=0;for(const auto& G:Meta->SimulationGroups)Trunks+=G.bIsTrunkGroup?1:0;
    const auto* Data=Mesh->GetResourceForRendering();if(Meta->IsCompiling()||Meta->MeshBoneData.Num()!=636||Trunks!=1||!Data||!Data->HasValidNaniteData()||!Data->NaniteResourcesPtr){Error=TEXT("Actual Oak native derived wind source unavailable");return false;}
    const auto& A=Data->NaniteResourcesPtr->MeshBounds;const FBox B(FVector(A.Origin)-FVector(A.BoxExtent),FVector(A.Origin)+FVector(A.BoxExtent));const FBox Extended=Mesh->GetBounds().GetBox();
    if(!B.IsValid||!Extended.Min.Equals(B.Min,.01)||!Extended.Max.Equals(B.Max,.01)||
       !B.Min.Equals(FVector(-203.364594,-218.234665,-.279663),.2)||!B.Max.Equals(FVector(253.341034,206.963425,1768.402222),.2)){Error=TEXT("Actual Oak exact native assembled source bounds differ");return false;}
    const auto& Mats=Mesh->GetMaterials();if(Mats.Num()!=2||!Mats[0].MaterialInterface||!Mats[1].MaterialInterface||Mats[0].MaterialInterface->GetPathName()!=TEXT("/Game/Megaplant_Library/Tree_English_Oak/Materials/MI_English_Oak_Bark_01.MI_English_Oak_Bark_01")||Mats[1].MaterialInterface->GetPathName()!=TEXT("/Game/Megaplant_Library/Tree_English_Oak/Materials/MI_English_Oak_Foliage_01.MI_English_Oak_Foliage_01")){Error=TEXT("Exact original Oak bark/foliage material differs");return false;}
    TMap<FString,UTexture2D*> ActualOakTextures;if(!OakRuntimeMaterialEvidence::ReadPair(Mats[0].MaterialInterface.Get(),Mats[1].MaterialInterface.Get(),ActualOakTextures)){Error=TEXT("Actual Oak runtime parent or original bark/foliage texture bindings missing");return false;}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_OAK_RUNTIME_MATERIAL parent=%s bound_textures=%d exact_source=1 pve_editor_parent=0 fallback=0"),HanamiMaterialEvidence::RuntimeParent,ActualOakTextures.Num());
    const double Radius=OakCohortPrivate::ProxyRadiusM,Half=OakCohortPrivate::ProxyHalfHeightM;
    if(!(Radius>=.04&&Radius<=.48&&Half>=Radius&&Half<=2.&&FMath::IsFinite(Radius+Half))||!Wind.AdmitAsset(*Mesh,Error))return false;
    const FVector D=B.GetSize();Measured.Scans[unsigned(Role::OakCohort)][0]={D.X*.01,D.Y*.01,D.Z*.01};Measured.OakCohort=true;Measured.OakProxyRadiusM=Radius;Measured.OakProxyHalfHeightM=Half;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_OAK_COHORT_SOURCE source=%s bones=636 groups=3 width_m=%.6f depth_m=%.6f height_m=%.6f root_cm=%.6f proxy_radius_m=%.6f proxy_half_m=%.6f receipt_sha1=%s original_materials=1"),*Mesh->GetPathName(),D.X*.01,D.Y*.01,D.Z*.01,B.Min.Z,Radius,Half,OakCohortPrivate::ReceiptSHA1);
    return true;
#else
    (void)Measured;(void)Wind;Error=TEXT("No private actual Oak geometry/wood approval header");return false;
#endif
}
static bool AdmitYoshino(CrownMetrics& Measured,FString& Error,FStudioWindModeLease& Wind)
{
    if(!HanamiYoshinoRequested())return true;
#if STUDIO_YOSHINO_PIN
    FString Dir;
    if(!HanamiYoshinoCommandScope()||!Measured.CC0Production||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||!YoshinoPrivate::ApprovedWoodProfile){Error=TEXT("Exact private yoshino cohort scope and wood profile required");return false;}
    const auto Match=[](const FString& File,const TCHAR* Expected){
        TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.IsEmpty())return false;
        uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
    };
    if(!Match(Dir/TEXT("StudioYoshinoReceipt.json"),YoshinoPrivate::ReceiptSHA1)||UE_ARRAY_COUNT(YoshinoPrivate::ContentFiles)!=38||UE_ARRAY_COUNT(YoshinoPrivate::ContentSHA1)!=38){Error=TEXT("Exact Yoshino cohort authority receipt differs");return false;}
    TSet<FString> Seen;
    for(int32 I=0;I<38;++I){
        const FString File=YoshinoPrivate::ContentFiles[I];
        if(!File.StartsWith(TEXT("Content/Megaplant_Library/Tree_Yoshino_Cherry/"))||File.Contains(TEXT(".."))||Seen.Contains(File)||!Match(FPaths::Combine(FPaths::ProjectDir(),File),YoshinoPrivate::ContentSHA1[I])){Error=TEXT("Exact Yoshino private source package seal differs");return false;}Seen.Add(File);
    }
    auto* Mesh=Resolve<USkeletalMesh>(Sources::Yoshino);if(!EnsureSkinReady(Mesh,Role::Yoshino,0,Error))return false;
    if(!Mesh->IsNaniteAssembly()||!Mesh->HasCachedNaniteAssemblyReferences()||Mesh->HasAnyDependenciesCompiling()||!Mesh->GetSkeleton()){Error=TEXT("Actual Yoshino assembled source not ready");return false;}
    auto* Meta=const_cast<UDynamicWindSkeletalData*>(Mesh->GetAssetUserData<UDynamicWindSkeletalData>());
    if(!Meta||!Meta->bIsEnabled||Meta->GetOuter()!=Mesh||Meta->SimulationGroups.Num()!=3||Mesh->GetRefSkeleton().GetRawBoneNum()!=1958){Error=TEXT("Exact Yoshino native root/branch rig differs");return false;}
    if(Meta->MeshBoneData.Num()!=1958&&!Meta->IsCompiling())Meta->RegenerateMeshBoneDataIfNeeded();
    // Only the explicit isolated fixture admits this cold source. Actual engine
    // derived cache readiness is required, with no authoring asset save.
    if(Meta->IsCompiling()&&!FinishDynamicWindMetadata(*Meta,Error))return false;
    int32 Trunks=0;for(const auto& G:Meta->SimulationGroups)Trunks+=G.bIsTrunkGroup?1:0;
    const auto* Data=Mesh->GetResourceForRendering();if(Meta->IsCompiling()||Meta->MeshBoneData.Num()!=1958||Trunks!=1||!Data||!Data->HasValidNaniteData()||!Data->NaniteResourcesPtr){Error=TEXT("Actual Yoshino native derived wind source unavailable");return false;}
    const auto& A=Data->NaniteResourcesPtr->MeshBounds;const FBox B(FVector(A.Origin)-FVector(A.BoxExtent),FVector(A.Origin)+FVector(A.BoxExtent));const FBox Extended=Mesh->GetBounds().GetBox();
    if(!B.IsValid||!Extended.Min.Equals(B.Min,.01)||!Extended.Max.Equals(B.Max,.01)||
       !B.Min.Equals(FVector(-679.656403,-647.785034,-2.150024),.2)||!B.Max.Equals(FVector(687.931732,736.776367,844.095276),.2)){Error=TEXT("Actual Yoshino exact native assembled source bounds differ");return false;}
    const auto& Mats=Mesh->GetMaterials();if(Mats.Num()!=2||!Mats[0].MaterialInterface||!Mats[1].MaterialInterface||Mats[0].MaterialInterface->GetPathName()!=TEXT("/Game/Megaplant_Library/Tree_Yoshino_Cherry/Materials/MI_Yoshino_Cherry_01_Bark.MI_Yoshino_Cherry_01_Bark")||Mats[1].MaterialInterface->GetPathName()!=TEXT("/Game/Megaplant_Library/Tree_Yoshino_Cherry/Materials/MI_Yoshino_Cherry_01_Foliage.MI_Yoshino_Cherry_01_Foliage")){Error=TEXT("Exact Yoshino bark/foliage slot object identity differs");return false;}
    HanamiMaterialEvidence::FSurface BarkSurface,FoliageSurface;
    if(!HanamiMaterialEvidence::ReadRuntimeSurface(Mats[0].MaterialInterface.Get(),BarkSurface)||
       !HanamiMaterialEvidence::ReadRuntimeSurface(Mats[1].MaterialInterface.Get(),FoliageSurface)||
       BarkSurface.Blend!=int32(BLEND_Opaque)||BarkSurface.TwoSided!=0||
       FoliageSurface.Blend!=int32(BLEND_Opaque)||FoliageSurface.TwoSided!=1){Error=TEXT("Exact Yoshino migrated native runtime surface parent/properties differ");return false;}
    const double Radius=YoshinoPrivate::ProxyRadiusM,Half=YoshinoPrivate::ProxyHalfHeightM,Embed=YoshinoPrivate::ProxyEmbedM;
    if(!(Radius>=.04&&Radius<=.48&&Half>=Radius&&Half<=.45&&Embed>=.04&&Embed<=.20&&FMath::IsFinite(Radius+Half+Embed))||!Wind.AdmitAsset(*Mesh,Error))return false;
    const FVector D=B.GetSize();Measured.Scans[unsigned(Role::Yoshino)][0]={D.X*.01,D.Y*.01,D.Z*.01};Measured.Yoshino=true;Measured.YoshinoProxyRadiusM=Radius;Measured.YoshinoProxyHalfHeightM=Half;Measured.YoshinoProxyEmbedM=Embed;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_YOSHINO_SOURCE source=%s bones=1958 groups=3 width_m=%.6f depth_m=%.6f height_m=%.6f root_cm=%.6f proxy_radius_m=%.6f proxy_half_m=%.6f embed_m=%.6f receipt_sha1=%s exact_slot_paths=1 migrated_runtime_parent_readback=1 bark_parent=%s foliage_parent=%s bark_blend=%d foliage_blend=%d bark_two_sided=%d foliage_two_sided=%d bark_shading_mask=%u foliage_shading_mask=%u bark_opacity_clip=%.8f foliage_opacity_clip=%.8f"),*Mesh->GetPathName(),D.X*.01,D.Y*.01,D.Z*.01,B.Min.Z,Radius,Half,Embed,YoshinoPrivate::ReceiptSHA1,*BarkSurface.ParentPath,*FoliageSurface.ParentPath,BarkSurface.Blend,FoliageSurface.Blend,BarkSurface.TwoSided,FoliageSurface.TwoSided,BarkSurface.ShadingMask,FoliageSurface.ShadingMask,BarkSurface.OpacityMaskClip,FoliageSurface.OpacityMaskClip);
    return true;
#else
    (void)Measured;(void)Wind;Error=TEXT("No private actual Yoshino geometry/wood approval header");return false;
#endif
}
static bool AdmitYoshinoBC(CrownMetrics& Measured,FString& Error,FStudioWindModeLease& Wind)
{
    if(!HanamiBCRequested())return true;
#if STUDIO_YOSHINO_BC_PIN
    using namespace YoshinoBCPrivate;
    const auto Match=[](const FString& File,const TCHAR* Expected){
      TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.IsEmpty())return false;
      uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
    };
    FString Dir;if(!HanamiBCScope()||!Measured.Yoshino||!Measured.CC0Production||!ApprovedOpticalAndTestFloor||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||
       !Match(Dir/TEXT("StudioHanamiYoshinoBCReceipt.json"),ReceiptSHA1)||UE_ARRAY_COUNT(ContentFiles)!=48||UE_ARRAY_COUNT(ContentSHA1)!=48){Error=TEXT("Exact private BC source and test-floor receipt required");return false;}
    TSet<FString> Seen;
    for(int32 I=0;I<48;++I){const FString P=ContentFiles[I];if(!P.StartsWith(TEXT("Content/Megaplant_Library/"))||P.Contains(TEXT(".."))||Seen.Contains(P)||!Match(FPaths::Combine(FPaths::ProjectDir(),P),ContentSHA1[I])){Error=TEXT("BC dependency seal differs");return false;}Seen.Add(P);}
    for(unsigned V:{YoshinoBC::B,YoshinoBC::C}){
      const bool IsB=V==YoshinoBC::B;const int32 Bones=IsB?930:359,ExpectedBranches=IsB?176:56;
      const FVector Min=IsB?FVector(-439.774658,-398.067734,-.081299):FVector(-217.082352,-193.229362,-.663147);
      const FVector Max=IsB?FVector(529.719360,502.219254,731.781616):FVector(176.234146,226.606758,382.129517);
      auto* Mesh=Resolve<USkeletalMesh>(SourcePackage(Role::Yoshino,V));if(!EnsureSkinReady(Mesh,Role::Yoshino,V,Error)||!Mesh->IsNaniteAssembly()||!Mesh->HasCachedNaniteAssemblyReferences()||Mesh->HasAnyDependenciesCompiling()||!Mesh->GetSkeleton())return false;
      auto* Meta=const_cast<UDynamicWindSkeletalData*>(Mesh->GetAssetUserData<UDynamicWindSkeletalData>());const auto& Ref=Mesh->GetRefSkeleton();
      if(!Meta||!Meta->bIsEnabled||Meta->GetOuter()!=Mesh||Ref.GetRawBoneNum()!=Bones||Meta->SimulationGroups.Num()!=3)return false;
      TArray<int32> Children;Children.Init(0,Bones);for(int32 I=1;I<Bones;++I){const int32 P=Ref.GetRawParentIndex(I);if(P<0||P>=I)return false;++Children[P];}
      int32 Branches=0;for(int32 N:Children)Branches+=N>1?1:0;if(Branches!=ExpectedBranches)return false;
      if(Meta->MeshBoneData.Num()!=Bones&&!Meta->IsCompiling())Meta->RegenerateMeshBoneDataIfNeeded();
      if(Meta->IsCompiling()&&!FinishDynamicWindMetadata(*Meta,Error))return false;
      int32 Trunks=0;for(const auto& G:Meta->SimulationGroups)Trunks+=G.bIsTrunkGroup?1:0;
      const auto* Data=Mesh->GetResourceForRendering();if(Meta->IsCompiling()||Meta->MeshBoneData.Num()!=Bones||Trunks!=1||!Data||!Data->HasValidNaniteData()||!Data->NaniteResourcesPtr)return false;
      const auto& A=Data->NaniteResourcesPtr->MeshBounds;const FBox Bounds(FVector(A.Origin)-FVector(A.BoxExtent),FVector(A.Origin)+FVector(A.BoxExtent)),Extended=Mesh->GetBounds().GetBox();
      if(!Bounds.IsValid||!Extended.Min.Equals(Bounds.Min,.01)||!Extended.Max.Equals(Bounds.Max,.01)||!Bounds.Min.Equals(Min,.2)||!Bounds.Max.Equals(Max,.2))return false;
      const auto& M=Mesh->GetMaterials();HanamiMaterialEvidence::FSurface Bark,Foliage;
      if(M.Num()!=2||!M[0].MaterialInterface||!M[1].MaterialInterface||
         M[0].MaterialInterface->GetPathName()!=TEXT("/Game/Megaplant_Library/Tree_Yoshino_Cherry/Materials/MI_Yoshino_Cherry_01_Bark.MI_Yoshino_Cherry_01_Bark")||
         M[1].MaterialInterface->GetPathName()!=TEXT("/Game/Megaplant_Library/Tree_Yoshino_Cherry/Materials/MI_Yoshino_Cherry_01_Foliage.MI_Yoshino_Cherry_01_Foliage")||
         !HanamiMaterialEvidence::ReadRuntimeSurface(M[0].MaterialInterface.Get(),Bark)||!HanamiMaterialEvidence::ReadRuntimeSurface(M[1].MaterialInterface.Get(),Foliage)||
         Bark.Blend!=int32(BLEND_Opaque)||Bark.TwoSided!=0||Foliage.Blend!=int32(BLEND_Opaque)||Foliage.TwoSided!=1||!Wind.AdmitAsset(*Mesh,Error))return false;
      const auto D=Bounds.GetSize();Measured.Scans[unsigned(Role::Yoshino)][V]={D.X*.01,D.Y*.01,D.Z*.01};
      UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BC_SOURCE variant=%u source=%s bones=%d branches=%d native_scale=1 actual_width_m=%.6f actual_depth_m=%.6f actual_height_m=%.6f source_profile_and_test_floor=1 world_pending=1"),V,*Mesh->GetPathName(),Bones,Branches,D.X*.01,D.Y*.01,D.Z*.01);
    }
    Measured.YoshinoBC=true;return true;
#else
    (void)Measured;(void)Wind;Error=TEXT("No private exact BC source contour/optical/test-floor approval");return false;
#endif
}
static bool AdmitIndyAdult(CrownMetrics& Measured,FString& Error,FStudioWindModeLease& Wind)
{
    if(!HanamiIndyAdultRequested())return true;
#if STUDIO_INDY_ADULT_PIN
    using namespace IndyAdultPrivate;
    FString Dir;
    if(!Measured.Yoshino||!HanamiYoshinoCommandScope()||!HanamiMappedV7Requested()||!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiNaturalPassageTrial"))||
        !ApprovedResearchMotion||!ApprovedSourceSolidFit||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||UE_ARRAY_COUNT(ContentFiles)!=UE_ARRAY_COUNT(ContentSHA1))
    {Error=TEXT("Indy adult private research differential/source fit admission required");return false;}
    const auto Match=[](const FString& File,const TCHAR* Expected){
        TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.IsEmpty())return false;
        uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
    };
    if(!Match(Dir/TEXT("StudioHanamiIndyAdultReceipt.json"),ReceiptSHA1)){Error=TEXT("Exact Indy adult private source receipt mismatch");return false;}
    TSet<FString> Seen;
    for(int32 I=0;I<UE_ARRAY_COUNT(ContentFiles);++I){const FString File=ContentFiles[I];
        if(!File.StartsWith(TEXT("Content/CherryBlossomTrees/"))||File.Contains(TEXT(".."))||Seen.Contains(File)||!Match(FPaths::Combine(FPaths::ProjectDir(),File),ContentSHA1[I]))
        {Error=TEXT("Exact Indy adult private source dependency mismatch");return false;}Seen.Add(File);}
    auto* Mesh=Resolve<USkeletalMesh>(SourcePackage(Role::Yoshino,IndyAdultYoshinoVariant));
    if(!EnsureSkinReady(Mesh,Role::Yoshino,IndyAdultYoshinoVariant,Error)||!Mesh->IsNaniteAssembly()||!Mesh->HasCachedNaniteAssemblyReferences()||Mesh->HasAnyDependenciesCompiling()||!Mesh->GetSkeleton())return false;
    auto* Meta=const_cast<UDynamicWindSkeletalData*>(Mesh->GetAssetUserData<UDynamicWindSkeletalData>());
    const auto& Ref=Mesh->GetRefSkeleton();if(!Meta||!Meta->bIsEnabled||Meta->GetOuter()!=Mesh||Ref.GetRawBoneNum()!=1044||Meta->SimulationGroups.Num()!=Groups)return false;
    TArray<int32> Children;Children.Init(0,1044);for(int32 I=1;I<1044;++I){const int32 Parent=Ref.GetParentIndex(I);if(Parent<0||Parent>=I)return false;++Children[Parent];}
    int32 BranchParents=0;for(int32 N:Children)BranchParents+=N>1?1:0;if(BranchParents!=254)return false;
    if(Meta->MeshBoneData.Num()!=1044&&!Meta->IsCompiling())Meta->RegenerateMeshBoneDataIfNeeded();
    if(Meta->IsCompiling()&&!FinishDynamicWindMetadata(*Meta,Error))return false;
    int32 Trunks=0;for(const auto& G:Meta->SimulationGroups)Trunks+=G.bIsTrunkGroup?1:0;
    const auto* Data=Mesh->GetResourceForRendering();if(Meta->IsCompiling()||Meta->MeshBoneData.Num()!=1044||Trunks!=1||!Data||!Data->HasValidNaniteData()||!Data->NaniteResourcesPtr)return false;
    const auto& Native=Data->NaniteResourcesPtr->MeshBounds;const FBox B(FVector(Native.Origin)-FVector(Native.BoxExtent),FVector(Native.Origin)+FVector(Native.BoxExtent)),Extended=Mesh->GetBounds().GetBox();
    if(!B.IsValid||!Extended.Min.Equals(B.Min,.01)||!Extended.Max.Equals(B.Max,.01)||!B.Min.Equals(MinCm,.2)||!B.Max.Equals(MaxCm,.2))return false;
    const auto& Mats=Mesh->GetMaterials();if(Mats.Num()!=2||!Mats[0].MaterialInterface||!Mats[1].MaterialInterface||
        Mats[0].MaterialInterface->GetPathName()!=TEXT("/Game/CherryBlossomTrees/Materials/Bark/MI_Cherry_Bark.MI_Cherry_Bark")||
        Mats[1].MaterialInterface->GetPathName()!=TEXT("/Game/CherryBlossomTrees/Materials/Foliage/MI_CherryBlossom_Foliage.MI_CherryBlossom_Foliage"))return false;
    if(!FMath::IsNearlyEqual(ProxyRadiusM,.04,1.e-8)||!FMath::IsNearlyEqual(ProxyHalfHeightM,.35,1.e-8)||!FMath::IsNearlyEqual(ProxyEmbedM,.17,1.e-8)||!FMath::IsNearlyEqual(SeatRadiusM,.3720318458622274,1.e-8)||!Wind.AdmitAsset(*Mesh,Error))return false;
    const FVector D=B.GetSize();Measured.Scans[unsigned(Role::Yoshino)][IndyAdultYoshinoVariant]={D.X*.01,D.Y*.01,D.Z*.01};
    Measured.IndyAdult=true;Measured.IndyAdultRadiusM=ProxyRadiusM;Measured.IndyAdultHalfM=ProxyHalfHeightM;Measured.IndyAdultEmbedM=ProxyEmbedM;Measured.IndyAdultSeatM=SeatRadiusM;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_INDY_ADULT_SOURCE source=%s native_scale=1 research_only=1 strict_final_optical=0 bones=1044 branch_parents=254 width_m=%.6f depth_m=%.6f height_m=%.6f receipt_sha1=%s exact_original_materials=1 source_fit=1 shared_world_motion_pending=1"),*Mesh->GetPathName(),D.X*.01,D.Y*.01,D.Z*.01,ReceiptSHA1);
    return true;
#else
    (void)Measured;(void)Wind;Error=TEXT("No exact private Indy adult independent approval header");return false;
#endif
}
// No public approval and no inferred geometry from file names/reference
// bounds. The future private header is issued only after the actual isolated
// assembled physical/root/optical/motion receipt, exact 56-package closure,
// reviewed transfer and individual variant approvals. Shared tree provider is
// the only dynamic wind mechanism; no clone of owner weather or pigment.
static bool AdmitBeachRose(CrownMetrics& Measured,FString& Error,FStudioWindModeLease& Wind)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiBeachRoseTrial")))return true;
#if STUDIO_BEACH_ROSE_PIN
    using namespace BeachRosePrivate;
    static_assert(UE_ARRAY_COUNT(Approved)==HanamiBeachRose::Forms&&UE_ARRAY_COUNT(Optical)==HanamiBeachRose::Forms&&UE_ARRAY_COUNT(BranchMotion)==HanamiBeachRose::Forms&&UE_ARRAY_COUNT(AssembledRootFit)==HanamiBeachRose::Forms&&UE_ARRAY_COUNT(MinCm)==HanamiBeachRose::Forms&&UE_ARRAY_COUNT(MaxCm)==HanamiBeachRose::Forms&&UE_ARRAY_COUNT(RootCm)==HanamiBeachRose::Forms&&UE_ARRAY_COUNT(RootRadiusM)==HanamiBeachRose::Forms&&UE_ARRAY_COUNT(SeatRadiusM)==HanamiBeachRose::Forms&&UE_ARRAY_COUNT(EmbedM)==HanamiBeachRose::Forms);
    FString Dir;if(!HanamiBeachRoseScope()||!Measured.CC0Production||!Measured.Yoshino||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||UE_ARRAY_COUNT(ContentFiles)!=56||UE_ARRAY_COUNT(ContentSHA1)!=56){Error=TEXT("Exact Beach Rose private scope/closure required");return false;}
    const auto Match=[](const FString& File,const TCHAR* Expected){TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.IsEmpty())return false;uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);};
    if(!Match(Dir/TEXT("StudioHanamiBeachRoseReceipt.json"),ReceiptSHA1)){Error=TEXT("Exact Beach Rose private reviewed receipt required");return false;}
    TSet<FString> Seen;for(int32 I=0;I<UE_ARRAY_COUNT(ContentFiles);++I){const FString File=ContentFiles[I];
        if((!File.StartsWith(TEXT("Content/Megaplant_Library/Shrub_Beach_Rose/"))&&!File.StartsWith(TEXT("Content/Megaplant_Library/RuntimeMaterials/")))||File.Contains(TEXT(".."))||Seen.Contains(File)||!Match(FPaths::Combine(FPaths::ProjectDir(),File),ContentSHA1[I])){Error=TEXT("Beach Rose exact private source dependency differs");return false;}Seen.Add(File);}
    unsigned Accepted=0;
    for(unsigned V=0;V<HanamiBeachRose::Forms;++V){
        if(!Approved[V])continue; // never use a held variant or substitute another species
        Error=FString::Printf(TEXT("Exact Beach Rose native form %u eligibility/readback failed"),V);
        if(!Optical[V]||!BranchMotion[V]||!AssembledRootFit[V]){Error=TEXT("Beach Rose individual source gate not complete");return false;}
        auto* Mesh=Resolve<USkeletalMesh>(SourcePackage(Role::BeachRose,V));
        if(!EnsureSkinReady(Mesh,Role::BeachRose,V,Error)||!Mesh->IsNaniteAssembly()||!Mesh->HasCachedNaniteAssemblyReferences()||Mesh->HasAnyDependenciesCompiling()||!Mesh->GetSkeleton())return false;
        auto* Meta=const_cast<UDynamicWindSkeletalData*>(Mesh->GetAssetUserData<UDynamicWindSkeletalData>());const auto& Ref=Mesh->GetRefSkeleton();const int32 Bones=int32(HanamiBeachRose::NativeBones[V]);
        if(!Meta||!Meta->bIsEnabled||Meta->GetOuter()!=Mesh||Ref.GetRawBoneNum()!=Bones||Meta->SimulationGroups.Num()!=3)return false;
        TArray<int32> Children;Children.Init(0,Bones);for(int32 I=1;I<Bones;++I){const int32 Parent=Ref.GetParentIndex(I);if(Parent<0||Parent>=I)return false;++Children[Parent];}
        int32 Branches=0,Trunks=0;for(int32 N:Children)Branches+=N>1?1:0;for(const auto& G:Meta->SimulationGroups)Trunks+=G.bIsTrunkGroup?1:0;
        if(Branches!=int32(HanamiBeachRose::NativeBranchParents[V])||Trunks!=1)return false;
        if(Meta->MeshBoneData.Num()!=Bones&&!Meta->IsCompiling())Meta->RegenerateMeshBoneDataIfNeeded();if(Meta->IsCompiling()&&!FinishDynamicWindMetadata(*Meta,Error))return false;
        const auto* Data=Mesh->GetResourceForRendering();if(Meta->IsCompiling()||Meta->MeshBoneData.Num()!=Bones||!Data||!Data->HasValidNaniteData()||!Data->NaniteResourcesPtr)return false;
        const auto& Actual=Data->NaniteResourcesPtr->MeshBounds;const FBox B(FVector(Actual.Origin)-FVector(Actual.BoxExtent),FVector(Actual.Origin)+FVector(Actual.BoxExtent)),Extended=Mesh->GetBounds().GetBox();
        if(!B.IsValid||!Extended.Min.Equals(B.Min,.01)||!Extended.Max.Equals(B.Max,.01)||!B.Min.Equals(MinCm[V],.2)||!B.Max.Equals(MaxCm[V],.2)||!RootCm[V].Equals(FVector(0.,0.,B.Min.Z),1.))return false;
        const auto& Mats=Mesh->GetMaterials();if(Mats.Num()!=2||!Mats[0].MaterialInterface||!Mats[1].MaterialInterface||Mats[0].MaterialInterface->GetPathName()!=TEXT("/Game/Megaplant_Library/Shrub_Beach_Rose/Materials/MI_Beach_Rose_01_Bark.MI_Beach_Rose_01_Bark")||Mats[1].MaterialInterface->GetPathName()!=TEXT("/Game/Megaplant_Library/Shrub_Beach_Rose/Materials/MI_Beach_Rose_01_Foliage.MI_Beach_Rose_01_Foliage"))return false;
        HanamiMaterialEvidence::FSurface Bark,Foliage;
        if(!HanamiMaterialEvidence::ReadRuntimeSurface(Mats[0].MaterialInterface.Get(),Bark)||!HanamiMaterialEvidence::ReadRuntimeSurface(Mats[1].MaterialInterface.Get(),Foliage)||Bark.ParentPath!=BarkParent||Foliage.ParentPath!=FoliageParent||Bark.Blend!=BarkBlend||Foliage.Blend!=FoliageBlend||Bark.TwoSided!=BarkTwoSided||Foliage.TwoSided!=FoliageTwoSided)return false;
        HanamiBeachRose::Form F{true,B.Min.X*.01,B.Max.X*.01,B.Min.Y*.01,B.Max.Y*.01,B.Min.Z*.01,B.Max.Z*.01,RootRadiusM[V],SeatRadiusM[V],EmbedM[V]};
        if(!F.Valid()||!Wind.AdmitAsset(*Mesh,Error))return false;
        const FVector D=B.GetSize();Measured.Scans[unsigned(Role::BeachRose)][V]={D.X*.01,D.Y*.01,D.Z*.01};Measured.BeachRoseForms[V]=F;++Accepted;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BEACH_ROSE_SOURCE variant=%u source=%s width=%.6f depth=%.6f height=%.6f bones=%d branches=%d assembled_root=1 exact_original_materials=1 private_optics=1 shared_wind=1 native_scale=1 root_radius_m=%.6f seat_radius_m=%.6f embed_m=%.6f receipt_sha1=%s"),V,*Mesh->GetPathName(),D.X*.01,D.Y*.01,D.Z*.01,Bones,Branches,F.RootRadius,F.SeatRadius,F.Embed,ReceiptSHA1);
    }
    Measured.BeachRoseTrial=Accepted>0;if(!Measured.BeachRoseTrial)Error=TEXT("No individually approved Beach Rose form");else Error.Reset();return Measured.BeachRoseTrial;
#else
    (void)Measured;(void)Wind;Error=TEXT("No private actual Beach Rose assembled physical/optical/motion approval header");return false;
#endif
}
static bool AdmitHanamiCResearch(FString& Error){
    if(!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiThe8CResearch")))return true;
#if STUDIO_HANAMI_C_RESEARCH_PIN
    FString Dir;if(!HanamiThe8CResearchScope()||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||!HanamiCResearchPrivate::ApprovedResearch||UE_ARRAY_COUNT(HanamiThe8FloorPrivate::Paths)!=42||UE_ARRAY_COUNT(HanamiThe8FloorPrivate::SHA1)!=42)return false;
    const auto Match=[](const FString& File,const TCHAR* Wanted){TArray<uint8> Bytes;if(!Wanted||FCString::Strlen(Wanted)!=40||!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.IsEmpty())return false;uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Wanted,ESearchCase::IgnoreCase);};
    if(!Match(Dir/TEXT("StudioHanamiThe8CResearchReceipt.json"),HanamiCResearchPrivate::ReceiptSHA1)){Error=TEXT("Exact C research receipt absent");return false;}
    for(int32 I=0;I<42;++I)if(!Match(FPaths::Combine(FPaths::ProjectDir(),HanamiThe8FloorPrivate::Paths[I]),HanamiThe8FloorPrivate::SHA1[I])){Error=TEXT("Exact C research original package seal differs");return false;}
    const auto* S=HanamiThe8FloorNative::Source(2);auto* Mesh=LoadObject<UStaticMesh>(nullptr,S->Mesh);auto* Mat=Mesh?Mesh->GetMaterial(0):nullptr;
    if(!Mesh||!Mat||Mesh->IsCompiling()||!Mesh->HasValidRenderData(true)||Mesh->GetPathName()!=S->Mesh||Mat->GetPathName()!=S->Material||!Mat->IsTwoSided()||Mesh->GetStaticMaterials().Num()!=1||!Mesh->GetBoundingBox().Min.Equals(S->Min,.25)||!Mesh->GetBoundingBox().Max.Equals(S->Max,.25)){Error=TEXT("Exact C research native source geometry/material absent");return false;}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_C_RESEARCH_SOURCE variant=2 supports=66 natural_scale=1 directional_source_review=1 final_root_motion_qualified=0 amplitude_si_calibrated=0 production=0"));return true;
#else
    Error=TEXT("Private C research approval absent");return false;
#endif
}
// A small fixed set of actual previously-loaded scan variants that repeatedly
// recompiled in c3fb after their last resident component retired. This is a
// disposable typed scope only; it never loads new content, retains all assets,
// or grants a new owner/default route.
static bool RetainMeasuredScanForRichFixture(Role Kind,unsigned VariantIndex)
{
    if(!WildwoodStudio::HanamiPreview02RichMapComposite()||!FApp::IsUnattended())return false;
    switch(Kind){
        case Role::AlderYoung:return VariantIndex==2;
        case Role::ShrubFringe:return VariantIndex==1||VariantIndex==2;
        case Role::Nettle:return VariantIndex<=3;
        case Role::LivingMoss:return VariantIndex==0||VariantIndex==3||VariantIndex==4||VariantIndex==6||VariantIndex==7;
        case Role::ScanRoot:return VariantIndex==0;
        default:return false;
    }
}
static constexpr int32 MeasuredScanLeaseCap=13;
static uint32 MeasuredScanLeaseKey(Role Kind,unsigned VariantIndex){return (uint32(Kind)<<16)|uint32(VariantIndex);}
bool MeasureNativeCrowns(CrownMetrics& Out,FString& Error,FStudioWindModeLease& Wind)
{
    Out=CrownMetrics{};
    if((GroundArtRequested()||DryBranchesRequested())&&!GroundArtExactAdmission(Error))return false;
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioGroundArtVariations"))&&!GroundArtRequested()){Error=TEXT("Ground art visual variations require exact private asset admission");return false;}
    if(!IsInGameThread()){Error=TEXT("Native crown admission requires the game thread.");return false;}
    struct FSource{Role Kind;unsigned Variant;TStrongObjectPtr<USkeletalMesh> Asset;};
    TArray<FSource> Loaded;Loaded.Reserve(8);
#if WITH_EDITOR
    TArray<USkinnedAsset*> Pending;Pending.Reserve(8);
#endif
    for(Role K:{Role::Spruce,Role::Aspen,Role::SpruceYoung,Role::AspenYoung})for(unsigned V=0;V<Variants(K);++V)
    {
        auto* Mesh=Resolve<USkeletalMesh>(SourcePackage(K,V));
        InspectSkin(Mesh,K,V,TEXT("loaded"));
        Loaded.Add(FSource{K,V,TStrongObjectPtr<USkeletalMesh>(Mesh)});
#if WITH_EDITOR
        if(Mesh&&Mesh->IsCompiling())Pending.Add(Mesh);
#endif
    }
    if(Loaded.Num()!=8){Error=TEXT("Studio skeletal palette size mismatch");return false;}
#if WITH_EDITOR
    if(!Pending.IsEmpty())
    {
        const double Start=FPlatformTime::Seconds();
        FSkinnedAssetCompilingManager::Get().FinishCompilation(Pending);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SKIN_FINISH scope=palette objects=%d seconds=%.3f"),Pending.Num(),FPlatformTime::Seconds()-Start);
    }
#endif
    bool Eligible=true;
    for(const auto& Source:Loaded)
    {
        const auto State=InspectSkin(Source.Asset.Get(),Source.Kind,Source.Variant,TEXT("finished"));
        if(!State.Ready()){if(Eligible)Error=SkinFailure(State,Source.Kind,Source.Variant);Eligible=false;}
    }
    if(!Eligible)return false;
    // Admit the eight exact stable mesh identities before any tile registers.
    for(const auto& Source:Loaded)if(!Wind.AdmitAsset(*Source.Asset.Get(),Error))return false;
    CrownMetrics Measured;
    for(const auto& Source:Loaded)
    {
        const Role K=Source.Kind;const unsigned V=Source.Variant;
        const FVector Dimensions=Source.Asset->GetBounds().GetBox().GetSize();
        Measured.Scans[unsigned(K)][V]={.01*Dimensions.X,.01*Dimensions.Y,.01*Dimensions.Z};
        if(!Measured.Scans[unsigned(K)][V].Valid()){Error=TEXT("Invalid native tree dimensions for ecology");return false;}
        if(!Mature(K)){UE_LOG(LogTemp,Display,TEXT("STUDIO_YOUNG_SOURCE role=%u variant=%u source=%s height_m=%.5f width_m=%.5f depth_m=%.5f"),unsigned(K),V,*Source.Asset->GetPathName(),.01*Dimensions.Z,.01*Dimensions.X,.01*Dimensions.Y);continue;}
        const double Width=.01*FMath::Sqrt(Dimensions.X*Dimensions.Y);
        auto& Widths=K==Role::Spruce?Measured.SpruceWidthM:Measured.AspenWidthM;Widths[V]=Width;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CROWN_SOURCE role=%u variant=%u source=%s width_m=%.3f depth_m=%.3f height_m=%.3f mean_footprint_m=%.3f"),unsigned(K),V,*Source.Asset->GetPathName(),.01*Dimensions.X,.01*Dimensions.Y,.01*Dimensions.Z,Width);
    }
    if(!Measured.Valid()){Error=TEXT("Invalid measured crown palette");return false;}
    // Read the exact already-licensed static scan dimensions, not generic
    // invented foliage radii. Uniform source-scale bounds drive mass placement
    // and projected coverage. Existing material/Nanite admission unchanged.
    for(unsigned R=0;R<unsigned(Role::Count);++R)
    {
        const Role K=Role(R);if(K==Role::BeachRose||Mature(K)||(Young(K)&&!StaticYoung(K))||(CC0(K)&&!CC0Enabled())||(GroundAccent(K)&&!GroundArtSourceRequested(K)))continue;
        for(unsigned V=0;V<Variants(K);++V)
        {
            auto* Mesh=Resolve<UStaticMesh>(SourcePackage(K,V));
            if(!EnsureScanReady(Mesh,K,V,Error))return false;
            const FBox Box=Mesh->GetBoundingBox();const FVector D=Box.GetSize();
            ScanDimensions Size{.01*D.X,.01*D.Y,.01*D.Z};
            if(!Box.IsValid||!Size.Valid()){Error=FString::Printf(TEXT("Invalid Studio ground scan bounds: %s"),SourcePackage(K,V));return false;}
            if(const auto* S=CC0Spec(K,V)){
                if(FMath::Abs(Size.WidthM-S->WidthM)>.002||FMath::Abs(Size.DepthM-S->DepthM)>.002||FMath::Abs(Size.HeightM-S->HeightM)>.002||
                    Mesh->GetStaticMaterials().Num()!=1||!Mesh->GetMaterial(0)||Mesh->GetMaterial(0)->GetPathName()!=S->Material)
                {Error=FString::Printf(TEXT("Studio CC0 exact native source bounds/material changed: %s"),S->Package);return false;}
                UE_LOG(LogTemp,Display,TEXT("STUDIO_CC0_SOURCE role=%u variant=%u source=%s width_m=%.7f depth_m=%.7f height_m=%.7f"),R,V,S->Package,Size.WidthM,Size.DepthM,Size.HeightM);
            }
            if(const auto* S=GroundSpec(K,V))
            {
                if(FMath::Abs(Size.WidthM-S->WidthM)>.0002||FMath::Abs(Size.DepthM-S->DepthM)>.0002||
                    FMath::Abs(Size.HeightM-S->HeightM)>.0002||FMath::Abs(Box.Min.Z-S->RootZCm)>.02||
                    Mesh->GetNumLODs()<1||uint32(Mesh->GetNumTriangles(0))!=S->Triangles||uint32(Mesh->GetStaticMaterials().Num())!=S->Slots)
                {Error=TEXT("Ground art actual source shape or triangle count mismatch");return false;}
                const auto* Body=Mesh->GetBodySetup();if(Body&&(Body->AggGeom.GetElementCount()>0||Body->GetCollisionTraceFlag()==CTF_UseComplexAsSimple))
                {Error=TEXT("Ground art unexpected source collision");return false;}
                for(int32 I=0;I<Mesh->GetStaticMaterials().Num();++I)
                {
                    const auto* M=Mesh->GetMaterial(I);if(!M||M->GetPathName()!=S->Material||M->GetBlendMode()!=BLEND_Opaque||!M->IsTwoSided())
                    {Error=TEXT("Ground art original opaque material mismatch");return false;}
                }
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_ACCENT_SOURCE role=%u variant=%u mesh=%s material=%s triangles=%u opaque=1 rooted=%d"),R,V,S->Package,S->Material,S->Triangles,int32(GroundAccentLiving(K)));
            }
            Measured.Scans[R][V]=Size;
            if(WildwoodStudio::HanamiPreview02PhysicalMicroClasts()&&(K==Role::Root||K==Role::Moss||K==Role::Stone)){
                const int32 ClastTri=Mesh->GetNumTriangles(0);if(ClastTri<=0)return false;
                const unsigned ClastBank=K==Role::Root?0u:K==Role::Moss?1u:2u;Measured.FloorClastLod0[ClastBank][V]=unsigned(ClastTri);
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FLOOR_CLAST_SOURCE role=%u variant=%u actual_lod0=%d width_m=%.6f depth_m=%.6f height_m=%.6f"),R,V,ClastTri,Size.WidthM,Size.DepthM,Size.HeightM);
            }
            if(WildwoodStudio::HanamiPreview02CanopyPassage()&&(K==Role::ShrubFringe||K==Role::Nettle)){const int32 Tri=Mesh->GetNumTriangles(0);if(Tri<=0)return false;Measured.LowForestApronLod0[K==Role::Nettle?1:0][V]=unsigned(Tri);UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LOW_FOREST_SOURCE role=%u variant=%u triangles=%d source_scale=1"),R,V,Tri);}
            if(RetainMeasuredScanForRichFixture(K,V)&&!Wind.RetainValidatedStaticScan(*Mesh,K,V,Error))return false;
            if(K==Role::Grass||K==Role::Fern||K==Role::ShrubMiddle){const int32 Tri=Mesh->GetNumTriangles(0);if(Tri>0)Measured.HabitatRecoveryLod0[R][V]=unsigned(Tri);
                if(WildwoodStudio::HanamiPreview02Has(WildwoodStudio::HanamiPreview02::GroundGuildRecovery))UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GUILD_SOURCE role=%u variant=%u source=%s actual_lod0_triangles=%d width_m=%.6f depth_m=%.6f height_m=%.6f"),R,V,*Mesh->GetPathName(),Tri,Size.WidthM,Size.DepthM,Size.HeightM);}

            if(StaticYoung(K)){
                UE_LOG(LogTemp,Display,TEXT("STUDIO_ALDER_SOURCE role=%u variant=%u source=%s width_m=%.5f depth_m=%.5f height_m=%.5f"),R,V,*Mesh->GetPathName(),Size.WidthM,Size.DepthM,Size.HeightM);
            }else if(!CC0(K)){ UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_SOURCE role=%u variant=%u source=%s width_m=%.5f depth_m=%.5f height_m=%.5f"),R,V,*Mesh->GetPathName(),Size.WidthM,Size.DepthM,Size.HeightM);}
        }
    }
    Measured.HanamiSpringCarpetArt=WildwoodStudio::HanamiPreview02ArtOverhaul();
    Measured.CC0Production=CC0Enabled();Measured.GroundArtTrial=GroundArtRequested();Measured.HanamiDryBranches=DryBranchesScope();Measured.GroundArtVariations=Measured.GroundArtTrial&&FParse::Param(FCommandLine::Get(),TEXT("StudioGroundArtVariations"));Measured.SpatialLayers=true;Measured.GeologicalLayers=true;
    Measured.MossColonies=Measured.CC0Production&&(ReviewedV2Requested()?
        (ReviewedV2CommandMask()&ReviewedPreview::Bit(ReviewedPreview::Feature::MossColonies))!=0:
        FParse::Param(FCommandLine::Get(),TEXT("StudioMossColonies")));
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioShadeUnderstoryTrial"))&&!ShadeUnderstoryScope(FCommandLine::Get())){Error=TEXT("Shade understory exact disposable scope refused");return false;}
    Measured.ShadeUnderstory=ShadeUnderstoryScope(FCommandLine::Get());
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioShadeCoverageTrial"))&&!ShadeCoverageScope(FCommandLine::Get())){Error=TEXT("Shade area exact disposable scope refused");return false;}
    Measured.ShadeCoverage=ShadeCoverageScope(FCommandLine::Get());
    Measured.CanopyGroundResponse=Measured.CC0Production&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioCanopyGroundResponse"));
    const bool SwardPilot=FParse::Param(FCommandLine::Get(),TEXT("StudioGrassSwardPilot")),SwardLush=FParse::Param(FCommandLine::Get(),TEXT("StudioGrassSwardLush"));
    if((SwardPilot||SwardLush)&&(!Measured.CanopyGroundResponse||(SwardPilot&&SwardLush)||Measured.GroundArtTrial||!FParse::Param(FCommandLine::Get(),TEXT("StudioCC0Production"))||!FParse::Param(FCommandLine::Get(),TEXT("StudioSeatWitness")))){Error=TEXT("Grass sward requires exact isolated canopy response and one tier");return false;}
    Measured.GrassSwardTier=SwardLush?2u:SwardPilot?1u:0u;
    if(!AdmitHanamiCResearch(Error))return false;
    const TCHAR* Args=FCommandLine::Get();
    const bool FernTrial=FParse::Param(Args,TEXT("StudioFernNaturalScale")),FernReadback=FParse::Param(Args,TEXT("StudioFernScaleReadback"));
    if(FernTrial||FernReadback){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        FString Dir;
        if(!FernReadback||!FApp::IsUnattended()||ReviewedV2Requested()||!Measured.CC0Production||Measured.GroundArtTrial||Measured.MossColonies||
            Measured.CanopyGroundResponse||SwardPilot||SwardLush||FParse::Param(Args,TEXT("StudioSlopePockets"))||
            FParse::Param(Args,TEXT("StudioLitterDrifts"))||FParse::Param(Args,TEXT("StudioBiomePopulationTrial"))||
            !FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||!FParse::Param(Args,TEXT("WildwoodStudioProject"))||
            !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("StudioSeatWitness"))||
            !FParse::Param(Args,TEXT("StudioCC0Production"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
            !FParse::Param(Args,TEXT("SaveToUserDir"))||!FParse::Value(Args,TEXT("UserDir="),Dir)||
            !FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
            !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-FernScale-")))
        {Error=TEXT("Native fern-scale experiment requires isolated coverage and exact independent sources");return false;}
#else
        Error=TEXT("Native fern-scale experiment unavailable outside isolated editor review");return false;
#endif
    }
    Measured.FernNaturalScale=FernTrial;
    Measured.SlopePockets=Measured.CC0Production&&FParse::Param(FCommandLine::Get(),TEXT("StudioSlopePockets"));if(!AdmitYoshino(Measured,Error,Wind)||!AdmitYoshinoBC(Measured,Error,Wind)||!AdmitIndyAdult(Measured,Error,Wind)||!AdmitBeachRose(Measured,Error,Wind))return false;
    if(!AdmitOakCohort(Measured,Error,Wind)||!YoungGrowthNative::Admit(Wind,Error))return false;Out=Measured;return true;
}
#if UE_BUILD_DEVELOPMENT
bool VerifyPrivateCookedPalette(FString& Error)
{
    // Explicit disposable packaged route, not ordinary gameplay or editor authoring.
    // Every advertised source must be independently loadable from the cooked game.
    for(unsigned R=0;R<unsigned(Role::Count);++R){
        const auto K=Role(R);if((CC0(K)&&!CC0Enabled())||GroundAccent(K)||K==Role::OakCohort||K==Role::Yoshino||K==Role::BeachRose)continue;
        for(unsigned V=0;V<Variants(K);++V){
            const TCHAR* Path=SourcePackage(K,V);bool Valid=false;
            if(Mature(K)||(Young(K)&&!StaticYoung(K)))Valid=EnsureSkinReady(Resolve<USkeletalMesh>(Path),K,V,Error);
            else{
                auto* Mesh=Resolve<UStaticMesh>(Path);
                Valid=EnsureScanReady(Mesh,K,V,Error)&&!Mesh->GetStaticMaterials().IsEmpty();
                if(Valid)for(int32 I=0;I<Mesh->GetStaticMaterials().Num();++I)if(!Mesh->GetMaterial(I))Valid=false;
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_COOKED_ASSET role=%u variant=%u source=%s admitted=%d"),R,V,Path,int32(Valid));
            if(!Valid){if(Error.IsEmpty())Error=FString::Printf(TEXT("Studio cooked source failed: %s"),Path);return false;}
        }
    }
    for(const TCHAR* Path:{TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingGrass"),TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingFern"),TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingFlower"),Sources::AlderWindLeaf}){
        const auto* M=Resolve<UMaterialInterface>(Path);
        const bool Valid=M&&M->GetPathName()==ExactObjectPath(Path)&&M->IsTwoSided();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COOKED_DEPENDENCY source=%s admitted=%d"),Path,int32(Valid));
        if(!Valid){Error=FString::Printf(TEXT("Studio cooked living ground failed: %s"),Path);return false;}
    }
    for(const TCHAR* Path:{TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind"),Sources::AlderWindMPC})
    {
        const auto* MPC=Resolve<UMaterialParameterCollection>(Path);const bool Valid=MPC&&MPC->GetPathName()==ExactObjectPath(Path);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_COOKED_DEPENDENCY source=%s admitted=%d"),Path,int32(Valid));
        if(!Valid){Error=TEXT("Studio cooked wind collection missing");return false;}
    }
    return true;
}
#endif
void RetireTile(AActor& Owner,FNativeTile& Tile)
{
    if(Tile.TravelGrassSupplement){RetireTile(Owner,*Tile.TravelGrassSupplement);Tile.TravelGrassSupplement.Reset();}
    for(int32 I=Tile.Components.Num()-1;I>=0;--I)
        if(auto* Component=Tile.Components[I].Get())
        {Owner.RemoveInstanceComponent(Component);Component->DestroyComponent();}
    Tile=FNativeTile{};
}
static bool SamePose(const FTransform& A,const FTransform& B){return A.Equals(B,.005);}
static FTransform Transform(const Placement& P,const FBox& Bounds,bool Tree)
{
    const FVector D=Bounds.GetSize();
    const double MaxDim=FMath::Max3(D.X,D.Y,D.Z);
    if(!(P.Scale>0.)||!Bounds.IsValid||MaxDim<=0.)return FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector);
    // Trees keep natural authored height and pivot; low plants preserve real
    // proportions instead of fitting an unrelated old procedural silhouette.
    const double Scale=P.TargetLengthM>0.?FMath::Min(2.,100.*P.TargetLengthM/MaxDim):P.Scale;
    const FVector N=Tree?FVector::UpVector:FVector(P.NX,P.NY,P.NZ).GetSafeNormal();
    const auto Rot=FRotationMatrix::MakeFromZX(N,FVector(FMath::Cos(P.Yaw),FMath::Sin(P.Yaw),0.)).ToQuat();
    FTransform Pose(Rot,FVector(P.X*100.,P.Y*100.,P.Z*100.),FVector(Scale));
    const FVector Heel=P.The8CResearch?FVector(0.,0.,HanamiMeadowCResearch::RootPlaneCm):Tree?FVector(0.,0.,Bounds.Min.Z):FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z);
    Pose.AddToTranslation(-Pose.TransformVector(Heel));return Pose;
}
static bool BindMaterial(UHierarchicalInstancedStaticMeshComponent& Batch,UStaticMesh& Mesh,Role K,unsigned V)
{
    if(const auto* S=CC0Spec(K,V))
    {
        if(!CC0Enabled()||Mesh.GetStaticMaterials().Num()!=1)return false;
        const auto* M=Mesh.GetMaterial(0);
        return M&&Batch.GetMaterial(0)==M&&M->GetPathName()==S->Material&&
            (CC0Living(K)?M->GetBlendMode()==BLEND_Masked&&M->IsTwoSided():M->GetBlendMode()==BLEND_Opaque);
    }
    if(const auto* S=GroundSpec(K,V))
    {
        if(!GroundArtSourceRequested(K)||uint32(Mesh.GetStaticMaterials().Num())!=S->Slots)return false;
        for(int32 I=0;I<Mesh.GetStaticMaterials().Num();++I)
        {
            const auto* M=Mesh.GetMaterial(I);
            if(!M||Batch.GetMaterial(I)!=M||M->GetPathName()!=S->Material||M->GetBlendMode()!=BLEND_Opaque||!M->IsTwoSided())return false;
        }
        return true;
    }
    if(StaticYoung(K))
    {
        // Exact prior actual333 static derivative, not a generic material or
        // transform sway. No fallback to unbound source or failed variants.
        auto* Leaf=Resolve<UMaterialInterface>(Sources::AlderWindLeaf);
        auto* MPC=Resolve<UMaterialParameterCollection>(Sources::AlderWindMPC);
        if(!MPC||MPC->GetPathName()!=ExactObjectPath(Sources::AlderWindMPC)||!Leaf||Leaf->GetPathName()!=ExactObjectPath(Sources::AlderWindLeaf)||!Leaf->IsTwoSided()||
            !Verdant::Lantern::BindStaticSourceMaterials(Batch)||!Verdant::Lantern::StaticSourceMaterialsMatch(Batch))return false;
        bool Found=false;
        for(int32 I=0;I<Mesh.GetStaticMaterials().Num();++I)
        {
            const auto* Mat=Batch.GetMaterial(I);
            if(!Mat)return false;
            if(Mat==Leaf)Found=true;
        }
        return Found;
    }
    const bool Alive=Rooted(K);
    const TCHAR* ExpectedSource=K==Role::Grass?TEXT("/Game/Foundry/Scans/Grass/grass_medium_01_2k/Materials/grass_medium_01.grass_medium_01"):
        K==Role::Fern?TEXT("/Game/Foundry/Scans/Fern/fern_02_2k/Materials/fern_02.fern_02"):
        K==Role::Flower?TEXT("/Game/Foundry/Scans/Flower/dandelion_01_2k/Materials/dandelion_01.dandelion_01"):nullptr;
    const auto SSSArm=SSSTrial::Selection(Batch.GetWorld());
    if(SSSArm==SSSTrial::Arm::Invalid)return false;
    const TCHAR* Derivative=(K==Role::Grass||K==Role::Fern)?SSSTrial::Package(SSSArm,K==Role::Grass):
        K==Role::Flower?TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingFlower"):nullptr;
    auto* LivingMaterial=Alive?Resolve<UMaterialInterface>(Derivative):nullptr;
    if(Alive&&!LivingMaterial)return false;
    bool Matched=false;
    for(int32 I=0;I<Mesh.GetStaticMaterials().Num();++I)
    {
        auto* Original=Mesh.GetMaterial(I);if(!Original)return false;
        if(Alive&&Original->GetPathName()==ExpectedSource)
        {
            const auto ExpectedBlend=K==Role::Grass?BLEND_Opaque:Original->GetBlendMode();
            if(LivingMaterial->GetBlendMode()!=ExpectedBlend||!LivingMaterial->IsTwoSided())return false;
            if((K==Role::Grass||K==Role::Fern)&&SSSArm!=SSSTrial::Arm::Ordinary&&
               (LivingMaterial->GetPathName()!=SSSTrial::ObjectPath(SSSArm,K==Role::Grass)||
                !LivingMaterial->GetShadingModels().HasShadingModel(MSM_TwoSidedFoliage)||
                !FMath::IsNearlyEqual(LivingMaterial->GetMaxWorldPositionOffsetDisplacement(),45.f)))return false;
            Batch.SetMaterial(I,LivingMaterial);Matched=true;
            if(Batch.GetMaterial(I)!=LivingMaterial)return false;
        }
        else if(Batch.GetMaterial(I)!=Original)return false;
    }
    return !Alive||Matched;
}
// No normal/owner-preview route can opt in. This is a private exact
// 1600p temporal A/B, same environment and shadows, only one HISM species.
static bool GrassBoundsScope(const UWorld* World)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    return World&&World->IsGameWorld()&&World->GetNetMode()==NM_Standalone&&FApp::IsUnattended()&&
        FParse::Param(Args,TEXT("StudioGrassBoundsWitness"))&&FParse::Param(Args,TEXT("StudioTemporal1600"))&&
        FParse::Param(Args,TEXT("WildwoodStudioProject"))&&FParse::Param(Args,TEXT("WildwoodStudioCoverage"))&&
        FParse::Param(Args,TEXT("WaymarkTest"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
        FParse::Param(Args,TEXT("StudioLightingReadback"))&&FParse::Param(Args,TEXT("StudioMaterialMatched"))&&
        FParse::Param(Args,TEXT("StudioCC0Production"))&&FParse::Param(Args,TEXT("WildwoodStudioGroundTrial"))&&
        !FParse::Param(Args,TEXT("StudioGroundArtTrial"))&&!FParse::Param(Args,TEXT("StudioGroundEcologyV3"))&&
        !FParse::Param(Args,TEXT("StudioGroundAccentMacro"))&&!FParse::Param(Args,TEXT("StudioSlopePockets"))&&
        !FParse::Param(Args,TEXT("WildwoodStudioWaterOpticsTrial"))&&
        FParse::Param(Args,TEXT("SaveToUserDir"))&&FParse::Value(Args,TEXT("UserDir="),Dir)&&
        FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&
        FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-"));
#else
    return false;
#endif
}
static void ApplyGrassBoundsWitness(UHierarchicalInstancedStaticMeshComponent& Batch,const UStaticMesh& Mesh,
                                   const UWorld* World,Role Kind,unsigned VariantIndex,Contact How)
{
    using namespace GrassBoundsTrial;
    if(!GrassBoundsScope(World)||Kind!=Role::Grass)return;
    const bool ExactGrass=How==Contact::Rooted&&VariantIndex<Variants(Kind)&&
        Mesh.GetPathName()==ExactObjectPath(SourcePackage(Kind,VariantIndex));
    const bool SingleSlot=Mesh.GetStaticMaterials().Num()==1&&Batch.GetNumMaterials()==1;
    const auto* Mat=SingleSlot?Batch.GetMaterial(0):nullptr;
    const bool ExactMat=Mat&&Mat->GetPathName()==TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingGrass.MI_LivingGrass");
    const Input Admission{true,FParse::Param(FCommandLine::Get(),TEXT("StudioGrassTightBounds")),
        ExactGrass,ExactMat,Mat&&Mat->IsUsingWorldPositionOffset_Concurrent(GMaxRHIShaderPlatform),
        Batch.bEvaluateWorldPositionOffset,Batch.CastShadow&&Batch.bCastDynamicShadow,
        Batch.ShadowCacheInvalidationBehavior==EShadowCacheInvalidationBehavior::Auto,
        Mat?double(Mat->GetMaxWorldPositionOffsetDisplacement()):0.};
    const bool Admitted=Eligible(Admission);const float DesiredScale=Scale(Admission);
    if(Admitted&&Admission.Request)Batch.SetBoundsScale(DesiredScale);
    Batch.ComponentTags.Add(TEXT("StudioGrassBoundsProbe"));
    Batch.ComponentTags.Add(Admitted?FName(TEXT("StudioGrassBoundsEligible")):FName(TEXT("StudioGrassBoundsFallback")));
    if(DesiredScale==TightScale)Batch.ComponentTags.Add(TEXT("StudioGrassBoundsTight"));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_GRASS_BOUNDS_ADMISSION request=%d eligible=%d variant=%u source=%s material=%s exact_grass=%d exact_mat=%d material_wpo=%d component_wpo=%d max_wpo_cm=%.3f dynamic_shadow=%d auto_invalidation=%d scale=%.3f"),
        int32(Admission.Request),int32(Admitted),VariantIndex,*Mesh.GetPathName(),*GetPathNameSafe(Mat),
        int32(Admission.ExactRootedGrass),int32(Admission.ExactMaterial),int32(Admission.MaterialWPO),int32(Admission.ComponentWPO),
        Admission.EffectiveWPOCm,int32(Admission.DynamicShadow),int32(Admission.AutoInvalidation),Batch.BoundsScale);
}
static void LogGrassBoundsWitness(AActor& Owner,const FString& Stage)
{
    if(!GrassBoundsScope(Owner.GetWorld()))return;
    struct FObserved
    {
        const FPrimitiveSceneProxy* Proxy=nullptr;
        FVector ComponentExtent=FVector::ZeroVector;
        int32 Instances=0,StartCull=0,EndCull=0;
        bool Eligible=false,Tight=false;
        float Scale=0.f;
    };
    TArray<FObserved> Rows;
    TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Batches(&Owner);
    for(const auto* Batch:Batches)
    {
        if(!IsValid(Batch)||!Batch->IsRegistered()||!Batch->ComponentHasTag(TEXT("StudioGrassBoundsProbe")))continue;
        FObserved Row;Row.Proxy=Batch->GetSceneProxy();Row.ComponentExtent=Batch->Bounds.BoxExtent;
        Row.Instances=Batch->GetInstanceCount();Batch->GetCullDistances(Row.StartCull,Row.EndCull);
        Row.Eligible=Batch->ComponentHasTag(TEXT("StudioGrassBoundsEligible"));
        Row.Tight=Batch->ComponentHasTag(TEXT("StudioGrassBoundsTight"));Row.Scale=Batch->BoundsScale;Rows.Add(Row);
    }
    const bool Requested=FParse::Param(FCommandLine::Get(),TEXT("StudioGrassTightBounds"));
    const uint64 Frame=GFrameCounter;
    // Registered primitive destruction is queued after this readback; no
    // UObject access on RT. No render state or material mutation here.
    ENQUEUE_RENDER_COMMAND(StudioGrassBoundsReadback)([Rows=MoveTemp(Rows),Stage,Requested,Frame](FRHICommandListImmediate&)
    {
        int32 EligibleCount=0,TightCount=0,FallbackCount=0,Missing=0,Invalid=0,Instances=0;
        double Volume=0.,MinPadding=1.e30;
        for(const auto& Row:Rows)
        {
            Instances+=Row.Instances;EligibleCount+=int32(Row.Eligible);TightCount+=int32(Row.Tight);
            FallbackCount+=int32(!Row.Eligible);
            if(!Row.Proxy){++Missing;continue;}
            const FVector Extent=Row.Proxy->GetBounds().BoxExtent;
            Volume+=8.*Extent.X*Extent.Y*Extent.Z;
            if(!Row.Eligible)continue;
            const double Pad=(Extent-Row.ComponentExtent).GetMin();MinPadding=FMath::Min(MinPadding,Pad);
            if(!FMath::IsNearlyEqual(Row.Scale,Requested?GrassBoundsTrial::TightScale:GrassBoundsTrial::ExistingScale,.01f)||
                Row.Tight!=Requested||!Row.Proxy->EvaluateWorldPositionOffset()||!Row.Proxy->CastsDynamicShadow()||
                Row.Proxy->GetShadowCacheInvalidationBehavior()!=EShadowCacheInvalidationBehavior::Auto||
                !FMath::IsNearlyEqual(Row.Proxy->GetMaxWorldPositionOffsetExtent(),45.f,.01f)||Pad<44.9||
                Row.StartCull!=4240||Row.EndCull!=5300)++Invalid;
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_GRASS_BOUNDS_STAGE stage=%s game_frame=%llu render_frame=%u request=%d batches=%d instances=%d eligible=%d tight=%d fallback=%d missing_proxy=%d invalid=%d min_padding_cm=%.3f proxy_volume_cm3=%.3f"),
            *Stage,Frame,GFrameNumberRenderThread,int32(Requested),Rows.Num(),Instances,EligibleCount,TightCount,FallbackCount,Missing,Invalid,
            EligibleCount>0?MinPadding:-1.,Volume);
    });
}

// Read-only timing attribution for the explicit disposable rich native fixture.
// No staged components or partial stock: canonical BuildTile remains one transaction.
struct FStudioNativeSeatAttribution
{
    struct FBatch {uint32 SourceKey=0;int32 Count=0;double Setup=0.,Poses=0.,Add=0.,Register=0.,Readback=0.;};
    bool Enabled=false;
    double Origin=0.,AfterInitialSeat=0.,AfterGroups=0.,SetupBegin=0.,PoseBegin=0.,AddBegin=0.,RegisterBegin=0.,ReadbackBegin=0.;
    TArray<FBatch,TInlineAllocator<32>> Batches;
    explicit FStudioNativeSeatAttribution(bool InEnabled):Enabled(InEnabled){if(Enabled)Origin=FPlatformTime::Seconds();}
    void InitialSeatDone(){if(Enabled)AfterInitialSeat=FPlatformTime::Seconds();}
    void GroupBegin(){if(Enabled)SetupBegin=FPlatformTime::Seconds();}
    void PosesBegin(){if(Enabled)PoseBegin=FPlatformTime::Seconds();}
    void AddInstancesBegin(){if(Enabled)AddBegin=FPlatformTime::Seconds();}
    void RegistrationBegin(){if(Enabled)RegisterBegin=FPlatformTime::Seconds();}
    void ReadbackStarted(){if(Enabled)ReadbackBegin=FPlatformTime::Seconds();}
    void GroupDone(uint32 InSourceKey,int32 InCount){
        if(!Enabled)return;
        const double End=FPlatformTime::Seconds();
        Batches.Add({InSourceKey,InCount,(PoseBegin-SetupBegin)*1000.,(AddBegin-PoseBegin)*1000.,
            (RegisterBegin-AddBegin)*1000.,(ReadbackBegin-RegisterBegin)*1000.,(End-ReadbackBegin)*1000.});
    }
    void GroupsDone(){if(Enabled)AfterGroups=FPlatformTime::Seconds();}
    void Report(int32 X,int32 Y,int32 Roots,uint64 FrameNumber)const{
        if(!Enabled)return;
        const double End=FPlatformTime::Seconds(),Total=(End-Origin)*1000.;
        if(Total<12.)return;
        double SetupSum=0.,PoseSum=0.,AddSum=0.,RegisterSum=0.,ReadbackSum=0.;
        for(const FBatch& B:Batches){SetupSum+=B.Setup;PoseSum+=B.Poses;AddSum+=B.Add;RegisterSum+=B.Register;ReadbackSum+=B.Readback;}
        const double Initial=(AfterInitialSeat-Origin)*1000.,Final=(End-AfterGroups)*1000.;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_NATIVE_SEAT_TIMING frame=%llu tile=%d,%d roots=%d groups=%d total_ms=%.3f initial_seat_group_ms=%.3f setup_ms=%.3f pose_proxy_ms=%.3f add_instances_ms=%.3f register_ms=%.3f post_readback_ms=%.3f final_validate_ms=%.3f atomic=1"),
            static_cast<unsigned long long>(FrameNumber),X,Y,Roots,Batches.Num(),Total,Initial,SetupSum,PoseSum,AddSum,RegisterSum,ReadbackSum,Final);
        for(const FBatch& B:Batches)if(B.Setup+B.Poses+B.Add+B.Register+B.Readback>=2.){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_NATIVE_SEAT_GROUP frame=%llu tile=%d,%d key=%08x roots=%d setup_ms=%.3f pose_proxy_ms=%.3f add_instances_ms=%.3f register_ms=%.3f post_readback_ms=%.3f atomic=1"),
                static_cast<unsigned long long>(FrameNumber),X,Y,B.SourceKey,B.Count,B.Setup,B.Poses,B.Add,B.Register,B.Readback);
        }
    }
};
static FORCENOINLINE bool ValidateFloorClastNative(const TilePlan& Plan,const FNativeTile& Out,FString& Error,UPrimitiveComponent* TerrainSurface,bool SeatWitness)
{
    if(!Plan.FloorClastIds.empty()){
        const auto Fail=[&](const TCHAR* Reason){Error=Reason;return false;};
        if(!WildwoodStudio::HanamiPreview02PhysicalMicroClasts()||!SeatWitness||Plan.FloorClastIds.size()>28||Plan.FloorClastGroups>8||Plan.FloorClastTriangles>180000||!TerrainSurface)return Fail(TEXT("Floor clast source budget or owner"));
        unsigned ClastCost=0,ClastRoots=0,ClastStones=0;double ClastMaxContact=0.;
        for(const auto ClastId:Plan.FloorClastIds){
            const auto Proposed=std::find_if(Plan.Items.begin(),Plan.Items.end(),[&](const Placement& P){return P.Id==ClastId;});
            const FSeatedItem* Found=nullptr;for(const auto& Item:Out.SeatedItems)if(Item.Id==ClastId){if(Found)return Fail(TEXT("Floor clast duplicate source"));Found=&Item;}
            if(Proposed==Plan.Items.end()||!Found||Found->PhysicalCollider.IsValid()||Found->Kind!=Proposed->Kind||Found->Variant!=Proposed->Variant||Proposed->Interaction!=Contact::None)return Fail(TEXT("Floor clast actual identity/contact"));
            const auto* ClastComponent=Cast<UInstancedStaticMeshComponent>(Found->Component.Get());FTransform ClastPose;
            if(!ClastComponent||!ClastComponent->IsRegistered()||ClastComponent->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||ClastComponent->CanEverAffectNavigation()||!ClastComponent->GetStaticMesh()||Found->StaticIndex<0||!ClastComponent->GetInstanceTransform(Found->StaticIndex,ClastPose,true)||!ClastPose.GetScale3D().Equals(FVector(Proposed->Scale),.0001))return Fail(TEXT("Floor clast actual source pose"));
            const auto ClastBounds=ClastComponent->GetStaticMesh()->GetBoundingBox();const double Crest=ClastBounds.GetSize().Z*.01*Proposed->Scale-Proposed->EmbedM;
            if(Crest<.035||Crest>.115)return Fail(TEXT("Floor clast true source height"));
            const FVector ClastHeel(ClastBounds.GetCenter().X,ClastBounds.GetCenter().Y,ClastBounds.Min.Z);
            for(double U:{-1.,0.,1.})for(double V:{-1.,0.,1.}){
                const auto ClastPoint=ClastPose.TransformPosition(ClastHeel+FVector(U*ClastBounds.GetExtent().X,V*ClastBounds.GetExtent().Y,0.))+FVector(0,0,Proposed->EmbedM*100.);
                FCollisionQueryParams ClastParams(SCENE_QUERY_STAT(HanamiClastSupport),true);FHitResult ClastHit;
                if(!TerrainSurface->LineTraceComponent(ClastHit,ClastPoint+FVector(0,0,12.),ClastPoint-FVector(0,0,12.),ClastParams)||ClastHit.GetComponent()!=TerrainSurface||ClastHit.ImpactNormal.Z<.90)return Fail(TEXT("Floor clast native oriented support missing"));
                const double Residual=FMath::Abs(ClastHit.ImpactPoint.Z-ClastPoint.Z);if(Residual>1.5)return Fail(TEXT("Floor clast actual terrain support differs"));ClastMaxContact=FMath::Max(ClastMaxContact,Residual);
            }
            ClastCost+=unsigned(ClastComponent->GetStaticMesh()->GetNumTriangles(0));ClastRoots+=Found->Kind==Role::Root;ClastStones+=Found->Kind!=Role::Root;
        }
        if(ClastCost!=Plan.FloorClastTriangles)return Fail(TEXT("Floor clast actual source ledger mismatch"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FLOOR_CLAST_TILE tile=%d,%d eligible=%u groups=%u actual=%u root=%u stone=%u actual_lod0=%u max_support_cm=%.6f actual_oriented_nine_supports=1 nonblocking=1 existing_stock_retained=1 live_tree_root_claim=0 source_physics_interaction_claim=0 optical=0 release=0"),Plan.X,Plan.Y,Plan.FloorClastEligible,Plan.FloorClastGroups,ClastRoots+ClastStones,ClastRoots,ClastStones,ClastCost,ClastMaxContact);
    }
    return true;
}
static bool ReadOuterSkinGeometry(const USkeletalMesh& Mesh,uint64& Fallback,uint64& Source)
{
    Fallback=Source=0;if(Mesh.IsCompiling())return false;
    const auto* Data=Mesh.GetResourceForRendering();if(!Data||!Data->HasValidNaniteData()||!Data->NaniteResourcesPtr||Data->LODRenderData.IsEmpty())return false;
    for(const auto& L:Data->LODRenderData){const int32 Tri=L.GetTotalFaces();if(Tri<=0)return false;Fallback=FMath::Max(Fallback,uint64(Tri));}
    Source=Data->NaniteResourcesPtr->NumInputTriangles;return Source>0&&Fallback>0;
}
bool BuildTile(AActor& Owner,USceneComponent& Root,const TilePlan& Plan,FNativeTile& Out,FString& Error,FStudioWindModeLease& Wind,UPrimitiveComponent* TerrainSurface,bool SupplementalTravel)
{
    if(SupplementalTravel&&!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02TravelGrassStock"))){Error=TEXT("Travel supplemental native scope missing");return false;}
    FStudioNativeSeatAttribution NativeSeatTiming(!SupplementalTravel&&WildwoodStudio::HanamiPreview02RichMapComposite()&&FApp::IsUnattended());
    const std::size_t AreaCount=std::size_t(std::count_if(Plan.Items.begin(),Plan.Items.end(),[](const Placement& P){return P.Group==Assembly::ShadeCoverage;}));
    if(AreaCount&&(!ShadeCoverageScope(FCommandLine::Get())||AreaCount!=Plan.Items.size()||AreaCount>ShadeCoverageCap)){Error=TEXT("Invalid separate shade area owner");return false;}
    const std::size_t SwardCount=std::size_t(std::count_if(Plan.Items.begin(),Plan.Items.end(),[](const Placement& P){return P.Group==Assembly::GrassSward;}));
    // Supplemental broad-field geometry owns its own bounded capacity;
    // it must never consume or replace the canonical and V9 sward quotas.
    std::size_t FieldCount=0;unsigned FieldNear=0,FieldTall=0;double FieldProjection=0.;
    TMap<uint64,unsigned> FieldPatches;
    for(const auto& Item:Plan.Items)if(Item.Group==Assembly::GrassField){
        const auto* Source=HanamiBroadField::Find(Item.Variant);
        if(!Source||Item.Kind!=Role::Grass||Item.Interaction!=Contact::Rooted||!Item.AssemblyId||!Item.ParentId||
            !HanamiBroadField::Budget(FieldNear,FieldTall,*Source)){Error=TEXT("Invalid supplemental broad-field source, parent or triangle budget");return false;}
        ++FieldCount;++FieldPatches.FindOrAdd(Item.AssemblyId);
        (Source->Tall?FieldTall:FieldNear)+=Source->Triangles;FieldProjection+=Source->ProjectionM2;
    }
    for(const auto& Pair:FieldPatches)if(Pair.Value<HanamiBroadField::PerPatchMinimum){Error=TEXT("Invalid supplemental broad-field patch root count");return false;}
    const bool FieldScope=FieldCount>0&&HanamiBroadFieldEnabled();
    const bool SeparateBudget=HanamiBroadField::NativeBudget(Plan.Items.size(),SwardCount,FieldCount,TileBudget,
        Ecology::GrassSwardCap(Plan.GrassSwardTier),FieldScope,FieldNear,FieldTall,unsigned(FieldPatches.Num()));
    const bool ExactField=FieldCount==Plan.HanamiFieldRoots&&FieldNear==Plan.HanamiFieldNearTriangles&&FieldTall==Plan.HanamiFieldTallTriangles&&
        unsigned(FieldPatches.Num())==Plan.HanamiFieldPatches&&FMath::IsNearlyEqual(FieldProjection,Plan.HanamiFieldSourceProjectionM2,1.e-6)&&
        std::isfinite(Plan.HanamiFieldEligibleM2)&&Plan.HanamiFieldEligibleM2>=0.&&Plan.HanamiFieldEligibleM2<=double(FieldPatches.Num())*HanamiBroadField::PatchM*HanamiBroadField::PatchM&&
        FieldProjection>=Plan.HanamiFieldEligibleM2*HanamiBroadField::MinProjectionRatio;
    if(FieldCount||Plan.HanamiFieldRoots)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BROAD_FIELD_ADMISSION tile=%d,%d ordinary=%d sward=%d field=%d patches=%d source_triangles_near=%u source_triangles_tall=%u ordinary_cap=%u sward_cap=%u field_cap=%u exact_field=%d separate_budget=%d release=0"),
        Plan.X,Plan.Y,int32(Plan.Items.size()-SwardCount-FieldCount),int32(SwardCount),int32(FieldCount),FieldPatches.Num(),FieldNear,FieldTall,
        TileBudget,Ecology::GrassSwardCap(Plan.GrassSwardTier),HanamiBroadField::RootCap,int32(ExactField),int32(SeparateBudget));
    if(SwardCount!=Plan.GrassSwardAccepted||!ExactField||!SeparateBudget||!Out.Components.IsEmpty()||!Root.IsRegistered()||Root.GetOwner()!=&Owner)
    {Error=TEXT("Invalid isolated Studio tile owner or separate native budget");return false;}
    Out=FNativeTile{};
    const bool SeatWitness=FParse::Param(FCommandLine::Get(),TEXT("StudioSeatWitness"));
    FString ShrubDir;const bool CompleteShrubSeats=SeatWitness&&(WildwoodStudio::ShrubOptical::Scope(Owner,ShrubDir)||WildwoodStudio::ShrubPopulation::Scope(Owner,ShrubDir));
    const bool CompleteRiverRockSeats=SeatWitness&&(WildwoodStudio::RiverRockDryCommandScope()||WildwoodStudio::HanamiPreview02ArtOverhaul());
    const bool CompleteCloverSeats=SeatWitness&&WildwoodStudio::HanamiCloverPocketScope();
    FString BloomPocketArm;const bool CompleteBloomSeats=SeatWitness&&(HanamiPreview02Has(HanamiPreview02::BloomPockets)||(FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiBloomPockets="),BloomPocketArm)&&(BloomPocketArm==TEXT("control")||BloomPocketArm==TEXT("candidate"))));
    FString DenseLitterArm;const bool CompleteDenseSeats=SeatWitness&&(HanamiPreview02Scope()||(FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiDenseLitter="),DenseLitterArm)&&(DenseLitterArm==TEXT("control")||DenseLitterArm==TEXT("candidate"))));
    FString The8Dir;const bool CompleteThe8Seats=SeatWitness&&WildwoodStudio::HanamiThe8FloorNative::Scope(Owner,The8Dir);
    if(SeatWitness)Out.SeatedItems.Reserve(int32(Plan.Items.size()));
    if(!TerrainSurface)TerrainSurface=Cast<UPrimitiveComponent>(&Root);
    if(!TerrainSurface||!TerrainSurface->IsRegistered()||TerrainSurface->GetOwner()!=&Owner)
    {Error=TEXT("Studio art requires registered actual terrain collision surface");return false;}
    const FTransform Frame=Root.GetComponentTransform();
    const auto Seat=[&](Placement& P)
    {
        const FVector Predicted(P.X*100.,P.Y*100.,(P.Z+P.EmbedM)*100.);const FVector Anchor=Frame.TransformPosition(Predicted);
        FHitResult Hit;
        if(!TerrainSurface->LineTraceComponent(Hit,Anchor+FVector(0,0,200.),Anchor-FVector(0,0,200.),FCollisionQueryParams::DefaultQueryParam)||!Hit.ImpactNormal.IsNormalized()||Hit.ImpactNormal.Z<.55)return false;
        const FVector Local=Frame.InverseTransformPosition(Hit.ImpactPoint);const FVector N=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal();
        const double Delta=FMath::Abs(Local.Z-Predicted.Z);if(Delta>60.)return false;
        if(P.Kind==Role::Yoshino&&P.Variant==IndyAdultYoshinoVariant){
            constexpr double SeatCm=37.20318458622274;
            for(unsigned Q=0;Q<8;++Q){const double A=Q*Pi/4.;const FVector Around=Frame.TransformPosition(FVector(Predicted.X+SeatCm*std::cos(A),Predicted.Y+SeatCm*std::sin(A),Predicted.Z));FHitResult Rim;
                if(!TerrainSurface->LineTraceComponent(Rim,Around+FVector(0,0,200.),Around-FVector(0,0,200.),FCollisionQueryParams::DefaultQueryParam)||Rim.ImpactNormal.Z<.96||FMath::Abs(Rim.ImpactPoint.Z-Hit.ImpactPoint.Z)>11.)return false;}
        }

        if(P.Kind==Role::Yoshino&&YoshinoBC::Variant(P.Variant)){
            const YoshinoBC::Physical BC{P.YoshinoProxyRadiusM,P.YoshinoProxyHalfHeightM,P.EmbedM,.35,P.YoshinoBCOffsetX,P.YoshinoBCOffsetY};
            if(!HanamiBCScope()||P.Scale!=1.||P.Interaction!=Contact::Trunk||!YoshinoBC::Exact(P.Variant,BC)||N.Z<.995||Delta>1.5||Hit.GetComponent()!=TerrainSurface)return false;
            for(unsigned Q=0;Q<8;++Q){const double A=Q*Pi/4.;const FVector Around=Frame.TransformPosition(FVector(Predicted.X+35.*std::cos(A),Predicted.Y+35.*std::sin(A),Predicted.Z));FHitResult Rim;
                if(!TerrainSurface->LineTraceComponent(Rim,Around+FVector(0,0,100.),Around-FVector(0,0,100.),FCollisionQueryParams::DefaultQueryParam)||!Rim.bBlockingHit||Rim.GetComponent()!=TerrainSurface||Rim.ImpactNormal.Z<.995||FMath::Abs(Rim.ImpactPoint.Z-Hit.ImpactPoint.Z)>2.5)return false;}
        }
        if(P.Kind==Role::BeachRose){
            if(!HanamiBeachRoseScope()||P.Scale!=1.||P.Interaction!=Contact::Rooted||P.BeachRoseSeatRadiusM<=0.||P.BeachRoseSeatRadiusM>.30||N.Z<.95||Delta>1.5)return false;
            for(unsigned Q=0;Q<8;++Q){const double A=Q*Pi/4.,R=100.*P.BeachRoseSeatRadiusM;const FVector Around=Frame.TransformPosition(FVector(Predicted.X+R*std::cos(A),Predicted.Y+R*std::sin(A),Predicted.Z));FHitResult Rim;
                if(!TerrainSurface->LineTraceComponent(Rim,Around+FVector(0,0,100.),Around-FVector(0,0,100.),FCollisionQueryParams::DefaultQueryParam)||!Rim.bBlockingHit||Rim.GetComponent()!=TerrainSurface||Rim.ImpactNormal.Z<.95||FMath::Abs(Rim.ImpactPoint.Z-Hit.ImpactPoint.Z)>2.5)return false;}
        }
        Out.MaxSeatDeltaCm=FMath::Max(Out.MaxSeatDeltaCm,Delta);P.Z=Local.Z*.01-P.EmbedM;P.NX=N.X;P.NY=N.Y;P.NZ=N.Z;return true;
    };
    // Index by exact mesh variant and collision class. Material-only variants
    // are never silently substituted for missing owned source assets.
    struct FGroup {Role Kind;unsigned Variant;Contact How;bool Sward,The8C,Field,Horizon;TArray<Placement> Items;};
    TMap<uint32,FGroup> Groups;
    unsigned ActualShadeUnderstory=0;std::array<unsigned,4> ActualShadeRoles{};unsigned ActualRecoveryRoots=0,ActualRecoveryTriangles=0,ActualLushRoots=0,ActualLushTriangles=0;std::array<unsigned,3> ActualRecoveryGuilds{},ActualLushGuilds{};
    TSet<uint64> SeenIds;
    for(const auto& P:Plan.Items)
    {
        if((P.Kind==Role::Yoshino&&P.Variant!=0&&!(YoshinoBC::Variant(P.Variant)&&HanamiBCScope())&&(P.Variant!=IndyAdultYoshinoVariant||!HanamiIndyAdultRequested()))||SeenIds.Contains(P.Id)||!Owns(P,Plan.X,Plan.Y)||!SourcePackage(P.Kind,P.Variant)||!std::isfinite(P.X+P.Y+P.Z+P.Scale+P.NX+P.NY+P.NZ+P.Yaw)||P.Scale<=0.)
        {Error=TEXT("Invalid stable Studio assembly placement");Out=FNativeTile{};return false;}
        SeenIds.Add(P.Id);
        const bool Sward=P.Group==Assembly::GrassSward,Field=P.Group==Assembly::GrassField;
        if(P.HorizonRoot&&(!HanamiPreview02HorizonCandidate()||!SeatWitness||P.Kind!=Role::Grass||P.Group!=Assembly::GroundMass||P.Interaction!=Contact::Rooted||P.Scale!=1.||P.HabitatRecoveryTriangles||!HanamiHorizonEcology::Find(P.Variant))){Error=TEXT("Invalid isolated horizon supplemental source");return false;}
        if(P.The8CResearch&&(!Sward||!HanamiThe8CResearchScope()||P.Scale!=1.||P.EmbedM!=HanamiMeadowCResearch::EmbedM||P.HeelRadiusM!=HanamiMeadowCResearch::ReserveM)){Error=TEXT("Invalid C research root");return false;}
        if(Sward&&(P.Kind!=Role::Grass||P.Interaction!=Contact::Rooted||P.Variant>=3||!P.ParentId||P.GrassSwardLight<.62)){Error=TEXT("Invalid isolated grass sward child");return false;}
        if(Field&&(P.Kind!=Role::Grass||P.Interaction!=Contact::Rooted||!HanamiBroadFieldEnabled()||!HanamiBroadField::Find(P.Variant)||!P.ParentId||P.GrassSwardLight<HanamiMeadowEcotone::OpenMinimumLight||P.Scale!=1.||P.HeelRadiusM!=HanamiBroadField::HeelM)){Error=TEXT("Invalid isolated broad meadow field root");return false;}
        const uint32 Key=(uint32(P.Kind)<<16)|(uint32(P.Variant)<<8)|uint32(P.Interaction)|(Sward?0x80000000u:0u)|(P.The8CResearch?0x40000000u:0u)|(Field?0x20000000u:0u)|(P.HorizonRoot?0x10000000u:0u);
        auto* Existing=Groups.Find(Key);if(!Existing)Existing=&Groups.Add(Key,FGroup{P.Kind,P.Variant,P.Interaction,Sward,P.The8CResearch,Field,P.HorizonRoot,{}});
        Placement Seated=P;if(!Seat(Seated)){Error=TEXT("Studio actual terrain seat differs from physical field or is unavailable");Out=FNativeTile{};return false;}
        Existing->Items.Add(Seated);Out.IdDigest=Mix(Out.IdDigest^P.Id);
    }
    TArray<uint32> Keys;Groups.GetKeys(Keys);Keys.Sort();
    NativeSeatTiming.InitialSeatDone();
    const auto Fail=[&](const FString& Why){Error=Why;RetireTile(Owner,Out);return false;};
    const auto Attach=[&](USceneComponent* Component)
    {
        Component->SetupAttachment(&Root);Owner.AddInstanceComponent(Component);Out.Components.Add(Component);
        Component->ComponentTags.Add(TEXT("WildwoodStudioArt"));
    };
    for(uint32 Key:Keys)
    {
        NativeSeatTiming.GroupBegin();
        const auto& Group=Groups.FindChecked(Key);const bool Alder=StaticYoung(Group.Kind);const bool Rose=Group.Kind==Role::BeachRose;const bool Tree=Rose||Mature(Group.Kind)||(Young(Group.Kind)&&!Alder);
        const TCHAR* Package=Group.The8C?TEXT("/Game/CherryBlossom/Meshs/Plants/Grass/SM_grass_C"):SourcePackage(Group.Kind,Group.Variant);TArray<FTransform> Poses;Poses.Reserve(Group.Items.Num());
        if(Tree)
        {
            auto* Art=Resolve<USkeletalMesh>(Package);
            FString Readiness;
            if(!EnsureSkinReady(Art,Group.Kind,Group.Variant,Readiness))return Fail(Readiness);
            // The plugin blended amplitude is initially -1 before its first render resolve.
            if(!Verdant::Lantern::HasDynamicWind(Owner.GetWorld()))return Fail(TEXT("Native Studio DynamicWind subsystem unavailable"));
            const FBox Bounds=Art->GetBounds().GetBox();if(!Bounds.IsValid||Bounds.GetSize().Z<=0.)return Fail(TEXT("Invalid tree bounds"));
            auto* Batch=NewObject<UInstancedSkinnedMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);Attach(Batch);
            Batch->ComponentTags.Add(Rose?TEXT("StudioNativeFloweringShrub"):TEXT("StudioNativeTree"));Batch->SetSkinnedAssetAndUpdate(Art);Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetCanEverAffectNavigation(false);
            if(!Rose&&!(Group.Kind==Role::Yoshino&&(Group.Variant==IndyAdultYoshinoVariant||YoshinoBC::Variant(Group.Variant)))&&!Wind.ApplyLeafTint(*Owner.GetWorld(),*Art,*Batch,Readiness))return Fail(Readiness);
            Batch->SetGenerateOverlapEvents(false);Batch->SetCastShadow(true);Batch->SetEvaluateWorldPositionOffset(true);
            const bool OuterCull=Mature(Group.Kind)&&WildwoodStudio::HanamiOuterCanopyNative::Requested();
            if(OuterCull){uint64 Fallback=0,Input=0;if(!ReadOuterSkinGeometry(*Art,Fallback,Input))return Fail(TEXT("Outer mature source native LOD data unavailable"));}
            Batch->SetCullDistances(OuterCull?27000:Rose?11600:17000,OuterCull?35000:Rose?14500:23000);
            if(OuterCull){int32 Begin=0,End=0;Batch->GetCullDistances(Begin,End);if(Begin!=27000||End!=35000)return Fail(TEXT("Outer canonical mature cull readback mismatch"));}
            // The renderer batches by (asset unique ID, provider unique ID),
            // not provider class. Creating a UObject per tile duplicates the
            // full raw skeleton * eight poses * current/previous allocation.
            auto* Provider=Wind.ProviderFor(*Owner.GetWorld(),*Art);
            if(!Provider)return Fail(TEXT("Shared Studio wind asset/provider admission failed"));
            Batch->SetTransformProvider(Provider);
            if(Batch->GetTransformProvider()!=Provider)return Fail(TEXT("Studio wind provider identity mismatch"));
            NativeSeatTiming.PosesBegin();
            for(const auto& P:Group.Items){const FTransform Pose=Transform(P,Bounds,true);if(!Pose.IsValid()||Pose.GetScale3D().GetMin()<=0.)return Fail(TEXT("Invalid tree pose"));Poses.Add(Pose);}
            TArray<int32> Anim;Anim.Init(0,Poses.Num());NativeSeatTiming.AddInstancesBegin();const auto Ids=Batch->AddInstances(Poses,Anim,true,false);NativeSeatTiming.RegistrationBegin();Batch->RegisterComponent();NativeSeatTiming.ReadbackStarted();
            if(!Batch->IsRegistered()||Batch->GetInstanceCount()!=Poses.Num()||Ids.Num()!=Poses.Num()||Batch->GetTransformProvider()!=Provider)return Fail(TEXT("Skeletal instance/provider registration mismatch"));
            if(Group.Kind==Role::OakCohort){TMap<FString,UTexture2D*> Actual;if(!OakRuntimeMaterialEvidence::ReadPair(Batch->GetMaterial(0),Batch->GetMaterial(1),Actual))return Fail(TEXT("Actual registered Oak runtime surface missing"));}
            if(WildwoodStudio::WoodOcclusionRequested()&&Mature(Group.Kind)){
                auto* Wood=WildwoodStudio::MakeStudioWoodCarrier(Owner,*Art);
                if(!Wood)return Fail(TEXT("Actual bark-only wood SDF admission absent"));
                Attach(Wood);Wood->AddInstances(Poses,false,false,false);Wood->RegisterComponent();
                if(!Wood->IsRegistered()||Wood->GetInstanceCount()!=Poses.Num())return Fail(TEXT("Actual wood carrier registration differs"));
                for(int32 J=0;J<Poses.Num();++J){FTransform Actual;if(!Wood->GetInstanceTransform(J,Actual,false)||!SamePose(Actual,Poses[J]))return Fail(TEXT("Actual wood carrier pose differs"));}
                UE_LOG(LogTemp,Display,TEXT("STUDIO_WOOD_CARRIER source=%s asset=%s count=%d exact_poses=1 wood_triangles=%d"),*Art->GetPathName(),*Wood->GetStaticMesh()->GetPathName(),Poses.Num(),Wood->GetStaticMesh()->GetNumTriangles(0));
            }
            for(int32 I=0;I<Poses.Num();++I)
            {
                FTransform Actual;if(!Batch->GetInstanceTransform(Ids[I],Actual,false)||!SamePose(Actual,Poses[I]))return Fail(TEXT("Native tree pose readback failed"));
                const FMatrix44f Matrix(Actual.ToMatrixWithScale());Out.PoseDigest=FCrc::MemCrc32(&Matrix,sizeof(Matrix),Out.PoseDigest);
                // Native skeletal geometry uses a separate trunk-only query
                // capsule; never collide with the entire crown. Measured scale
                // is explicit, art must still be visually qualified for fit.
                const auto& P=Group.Items[I];
                if(SeatWitness&&(!Mature(P.Kind)||CompleteShrubSeats||CompleteThe8Seats||CompleteRiverRockSeats||CompleteCloverSeats||CompleteDenseSeats||CompleteBloomSeats||WildwoodStudio::HanamiPreview02MappedWoodlandScope()||P.Kind==Role::OakCohort||P.Kind==Role::Yoshino))
                {
                    FSeatedItem Item;Item.Id=P.Id;Item.AssemblyId=P.AssemblyId;Item.Kind=P.Kind;Item.Variant=P.Variant;Item.Component=Batch;Item.SkinId=Ids[I];
                    Item.SourceHeel=FVector(0,0,Bounds.Min.Z);Item.InitialHeelWorld=Batch->GetComponentTransform().TransformPosition(Actual.TransformPosition(Item.SourceHeel));Item.EmbedCm=P.EmbedM*100.;
                    Out.SeatedItems.Add(MoveTemp(Item));
                }
                if(Rose){
                    if(P.Scale!=1.||P.OriginalVisualRole!=Role::ShrubMiddle||P.Interaction!=Contact::Rooted||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Batch->CanEverAffectNavigation()||Batch->GetGenerateOverlapEvents())return Fail(TEXT("Beach Rose original rooted native-scale visual role differs"));
                    const FVector Heel=Batch->GetComponentTransform().TransformPosition(Actual.TransformPosition(FVector(0,0,Bounds.Min.Z)));FHitResult Ground;
                    if(!TerrainSurface->LineTraceComponent(Ground,Heel+FVector(0,0,100.),Heel-FVector(0,0,100.),FCollisionQueryParams::DefaultQueryParam)||!Ground.bBlockingHit||Ground.GetComponent()!=TerrainSurface||FMath::Abs(Heel.Z-Ground.ImpactPoint.Z+P.EmbedM*100.)>1.)return Fail(TEXT("Actual Beach Rose native root contact differs"));
                    ++Out.RootedGroundInstances;if(P.Group==Assembly::ShadeUnderstory){++ActualShadeUnderstory;++ActualShadeRoles[1];}
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BEACH_ROSE_INSTANCE tile=%d,%d id=%016llx source=%s variant=%u original_variant=%u xy_m=%.6f,%.6f native_scale=1 original_root_id=1 actual_pose=1 actual_root=1 root_ring=8 shared_provider=1 native_collision=0 nav=0"),Plan.X,Plan.Y,static_cast<unsigned long long>(P.Id),*Art->GetPathName(),P.Variant,P.OriginalVisualVariant,P.X,P.Y);
                    continue;
                }
                if(P.Interaction!=Contact::Trunk)continue;
                const double Height=Bounds.GetSize().Z*Poses[I].GetScale3D().Z;
                const bool Oak=P.Kind==Role::OakCohort,Cherry=P.Kind==Role::Yoshino;
                const float RadiusCm=float(Cherry?100.*P.YoshinoProxyRadiusM:Oak?100.*P.OakProxyRadiusM:FMath::Clamp(Height*(Mature(P.Kind)?.014:.012),4.,Mature(P.Kind)?48.:17.));
                const float HalfHeight=float(Cherry?100.*P.YoshinoProxyHalfHeightM:Oak?100.*P.OakProxyHalfHeightM:FMath::Clamp(Height*.15,25.,200.));
                if((Oak||Cherry)&&(!(Cherry?HanamiYoshinoCommandScope():OakCohortCommandScope())||!FMath::IsNearlyEqual(P.Scale,1.,1.e-8)||RadiusCm<4.f||RadiusCm>48.f||HalfHeight<RadiusCm||HalfHeight>200.f||(Cherry&&(HalfHeight>45.f||P.EmbedM<.04||P.EmbedM>.20))))return Fail(TEXT("Exact reviewed mature broadleaf trunk proxy invalid"));
                auto* Trunk=NewObject<UCapsuleComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);Attach(Trunk);
                Trunk->SetCapsuleSize(RadiusCm,FMath::Max(RadiusCm,HalfHeight));
                const bool BCGrowth=Cherry&&YoshinoBC::Variant(P.Variant);FVector ExpectedCollider(P.X*100.,P.Y*100.,(P.Z+P.EmbedM)*100.+HalfHeight);
                if(BCGrowth){
                    const YoshinoBC::Physical BC{P.YoshinoProxyRadiusM,P.YoshinoProxyHalfHeightM,P.EmbedM,.35,P.YoshinoBCOffsetX,P.YoshinoBCOffsetY};double X=0.,Y=0.;
                    if(!HanamiBCScope()||!YoshinoBC::Exact(P.Variant,BC)||!YoshinoBC::Rotated(BC,P.Yaw,X,Y)||!Actual.GetRotation().RotateVector(FVector(BC.OffsetX*100.,BC.OffsetY*100.,0.)).Equals(FVector(X*100.,Y*100.,0.),.001))return Fail(TEXT("BC actual source yaw offset differs"));
                    ExpectedCollider+=FVector(X*100.,Y*100.,0.);
                }
                Trunk->SetRelativeLocation(ExpectedCollider);
                Trunk->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Trunk->SetCollisionObjectType(ECC_WorldStatic);Trunk->SetCollisionResponseToAllChannels(ECR_Block);Trunk->SetGenerateOverlapEvents(false);Trunk->SetCanEverAffectNavigation(false);Trunk->SetHiddenInGame(true);Trunk->RegisterComponent();
                if(!Trunk->IsRegistered())return Fail(TEXT("Tree trunk collider failed"));++Out.TreeColliders;
                if(P.BankSeat.Valid){
                    if(P.Kind!=Role::Aspen&&P.Kind!=Role::Spruce)return Fail(TEXT("Bank root source role changed"));
                    const FVector Heel=Batch->GetComponentTransform().TransformPosition(Actual.TransformPosition(FVector(0,0,Bounds.Min.Z)));FHitResult Ground;
                    // UE5.9 direct component geometry hit does not classify a channel Block.
                    // Ignore only this exact just-registered trunk capsule, never the terrain
                    // owner or other geometry. Require independent real blocking Visibility.
                    FCollisionQueryParams BankRootParams(SCENE_QUERY_STAT(HanamiBankTreeActualRoot),true);BankRootParams.AddIgnoredComponent(Trunk);
                    RiverSuccession::ShoreContactReadback ContactProof;
                    const bool Pair=TerrainSurface&&RiverSuccession::ExactShoreTerrainContact(*TerrainSurface,Heel+FVector(0,0,100.),Heel-FVector(0,0,100.),BankRootParams,Ground,ContactProof);
                    const double HeelError=Pair?FMath::Abs(Heel.Z-Ground.ImpactPoint.Z+P.EmbedM*100.):1000000.;
                    if(!Pair||Ground.GetComponent()!=TerrainSurface||!Ground.bBlockingHit||HeelError>1.||
                       RadiusCm>=100.*P.BankSeat.RootRadiusM||P.BankSeat.WetProbeM<=P.BankSeat.RootRadiusM||
                       P.BankSeat.WetProbeM>P.BankSeat.EnvelopeRadiusM||Trunk->CanEverAffectNavigation()){
                        UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_BANK_TREE_CONTACT_HOLD id=%016llx component_hit=%d component_block=%d component_identity=%d world_hit=%d world_block=%d world_identity=%d response_blocks=%d pair_delta_cm=%.6f"),
                            static_cast<unsigned long long>(P.Id),int32(ContactProof.ComponentReported),int32(ContactProof.ComponentBlocking),int32(ContactProof.ComponentIdentity),int32(ContactProof.WorldReported),int32(ContactProof.WorldBlocking),int32(ContactProof.WorldIdentity),int32(ContactProof.SurfaceBlocks),ContactProof.DeltaCm);
                        return Fail(TEXT("Actual bank root native heel or footprint differs"));
                    }
                    if(!SeatWitness||Out.SeatedItems.Num()==0||Out.SeatedItems.Last().Id!=P.Id)return Fail(TEXT("Actual bank exact seat owner readback missing"));
                    Out.SeatedItems.Last().PhysicalCollider=Trunk;
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BANK_TREE_CONTACT_PAIR id=%016llx component_hit=1 component_block=%d world_block=1 same_surface=1 pair_delta_cm=%.6f heel_error_cm=%.6f exact_own_trunk_ignored=1 other_geometry_retained=1"),
                        static_cast<unsigned long long>(P.Id),int32(ContactProof.ComponentBlocking),ContactProof.DeltaCm,HeelError);
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BANK_TREE_INSTANCE tile=%d,%d id=%016llx role=%u variant=%u xy_m=%.6f,%.6f root_radius_m=%.6f wet_probe_m=%.6f source_envelope_m=%.6f actual_registered=1 actual_pose=1 actual_root=1 planned_support_samples=16 actual_optical_overhang=0"),
                        Plan.X,Plan.Y,static_cast<unsigned long long>(P.Id),unsigned(P.Kind),P.Variant,P.X,P.Y,P.BankSeat.RootRadiusM,P.BankSeat.WetProbeM,P.BankSeat.EnvelopeRadiusM);
                }
                if(P.ExistingBankWetM>0.){
                    if(P.BankSeat.Valid||P.ExistingBankWetM<=P.HeelRadiusM||P.ExistingBankWetM>P.ExistingBankEnvelopeM)
                        return Fail(TEXT("Existing bank envelope observation invalid"));
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_EXISTING_BANK_CROWN tile=%d,%d id=%016llx role=%u variant=%u xy_m=%.6f,%.6f heel_radius_m=%.6f wet_probe_m=%.6f source_envelope_m=%.6f actual_registered=1 actual_pose=1 existing_root=1 new_root_support_claim=0 actual_optical_overhang=0"),
                        Plan.X,Plan.Y,static_cast<unsigned long long>(P.Id),unsigned(P.Kind),P.Variant,P.X,P.Y,P.HeelRadiusM,P.ExistingBankWetM,P.ExistingBankEnvelopeM);
                }
                if(Oak||Cherry){
                    const FVector Centre=Trunk->GetComponentLocation(),Axis=FVector::ForwardVector*(RadiusCm+25.);
                    FHitResult ContactHit;const bool Physical=Trunk->LineTraceComponent(ContactHit,Centre+Axis,Centre-Axis,FCollisionQueryParams::DefaultQueryParam);
                    if(!Trunk->IsQueryCollisionEnabled()||Batch->IsQueryCollisionEnabled()||!Physical||!FMath::IsNearlyEqual(Trunk->GetScaledCapsuleRadius(),RadiusCm,.02f)||!FMath::IsNearlyEqual(Trunk->GetScaledCapsuleHalfHeight(),HalfHeight,.02f))return Fail(TEXT("Actual mature broadleaf trunk query/mesh collision readback differs"));
                    UE_LOG(LogTemp,Display,TEXT("%s tile=%d,%d id=%016llx x_m=%.6f y_m=%.6f z_m=%.6f scale=1 proxy_radius_cm=%.6f proxy_half_cm=%.6f embed_m=%.6f actual_registered=1 actual_pose=1 actual_trunk_query=1 mesh_query=0"),Cherry?TEXT("STUDIO_HANAMI_YOSHINO_INSTANCE"):TEXT("STUDIO_OAK_COHORT_INSTANCE"),Plan.X,Plan.Y,static_cast<unsigned long long>(P.Id),P.X,P.Y,P.Z+P.EmbedM,RadiusCm,HalfHeight,P.EmbedM);
                }
                if(BCGrowth){
#if STUDIO_YOSHINO_BC_PIN
                    const FVector Heel=Batch->GetComponentTransform().TransformPosition(Actual.TransformPosition(FVector(0,0,Bounds.Min.Z)));FHitResult Ground;
                    if(!TerrainSurface->LineTraceComponent(Ground,Heel+FVector(0,0,200.),Heel-FVector(0,0,200.),FCollisionQueryParams::DefaultQueryParam)||Ground.GetComponent()!=TerrainSurface||FMath::Abs(Heel.Z-Ground.ImpactPoint.Z+P.EmbedM*100.)>1.||!Trunk->GetComponentLocation().Equals(Frame.TransformPosition(ExpectedCollider),.01))return Fail(TEXT("BC exact actual root and collider location"));
                    const FVector QueryCentre=Trunk->GetComponentLocation(),Axis=FVector::ForwardVector*(RadiusCm+25.);
                    FHitResult ComponentContact,WorldContact;const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(HanamiBCActualWorldCapsule),false);
                    if(!Trunk->LineTraceComponent(ComponentContact,QueryCentre+Axis,QueryCentre-Axis,QueryParams)||
                       !Owner.GetWorld()->LineTraceSingleByChannel(WorldContact,QueryCentre+Axis,QueryCentre-Axis,ECC_Visibility,QueryParams)||
                       ComponentContact.GetComponent()!=Trunk||WorldContact.GetComponent()!=Trunk||FVector::Dist(ComponentContact.ImpactPoint,WorldContact.ImpactPoint)>.05||
                       Trunk->CanEverAffectNavigation()||Trunk->GetGenerateOverlapEvents())return Fail(TEXT("BC actual world/component source capsule mismatch"));
                    const auto* BarkContacts=P.Variant==YoshinoBC::B?YoshinoBCPrivate::BContacts:YoshinoBCPrivate::CContacts;
                    const int32 Count=P.Variant==YoshinoBC::B?int32(UE_ARRAY_COUNT(YoshinoBCPrivate::BContacts)):int32(UE_ARRAY_COUNT(YoshinoBCPrivate::CContacts));
                    if(Count<3||Count>1024)return Fail(TEXT("BC exact native source plane contact count"));
                    double MaxContact=0.;for(int32 K=0;K<Count;++K){const FVector Point=Batch->GetComponentTransform().TransformPosition(Actual.TransformPosition(BarkContacts[K]));FHitResult Hit;
                       if(!TerrainSurface->LineTraceComponent(Hit,Point+FVector(0,0,100.),Point-FVector(0,0,100.),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=TerrainSurface||!Hit.bBlockingHit||Hit.ImpactNormal.Z<.995)return Fail(TEXT("BC actual bark terrain support"));
                       MaxContact=FMath::Max(MaxContact,FMath::Abs(Point.Z-Hit.ImpactPoint.Z));}
                    if(MaxContact>2.5)return Fail(TEXT("BC actual native bark terrain contact tolerance"));
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BC_INSTANCE tile=%d,%d variant=%u id=%016llx old_role=%u old_variant=%u actual_pose=1 actual_root=1 native_scale=1 root_ring=8 actual_bark_contacts=%d max_contact_cm=%.6f exact_capsule_offset=1 actual_trunk_query=1 actual_world_query=1 mesh_query=0 no_nav=1"),Plan.X,Plan.Y,P.Variant,static_cast<unsigned long long>(P.Id),unsigned(P.OriginalVisualRole),P.OriginalVisualVariant,Count,MaxContact);
#else
                    return Fail(TEXT("BC actual source support unavailable"));
#endif
                }
                if(P.Kind==Role::Yoshino&&P.Variant==IndyAdultYoshinoVariant){
                    const FVector Heel=Batch->GetComponentTransform().TransformPosition(Actual.TransformPosition(FVector(0,0,Bounds.Min.Z)));
                    FHitResult Ground;if(!TerrainSurface->LineTraceComponent(Ground,Heel+FVector(0,0,200.),Heel-FVector(0,0,200.),FCollisionQueryParams::DefaultQueryParam)||FMath::Abs(Heel.Z-Ground.ImpactPoint.Z+P.EmbedM*100.)>1.)return Fail(TEXT("Actual Indy mature source root seat differs"));
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_INDY_ADULT_INSTANCE tile=%d,%d id=%016llx source=%s x_m=%.6f y_m=%.6f native_scale=1 actual_pose=1 actual_registered=1 actual_root_seat=1 root_ring=8 actual_trunk_query=1 mesh_query=0 research_only=1"),Plan.X,Plan.Y,static_cast<unsigned long long>(P.Id),*Art->GetPathName(),P.X,P.Y);
                }
                if(SeatWitness&&(!Mature(P.Kind)||CompleteShrubSeats||CompleteThe8Seats||CompleteRiverRockSeats||CompleteCloverSeats||CompleteDenseSeats||CompleteBloomSeats||WildwoodStudio::HanamiPreview02MappedWoodlandScope()||P.Kind==Role::OakCohort||P.Kind==Role::Yoshino))Out.SeatedItems.Last().PhysicalCollider=Trunk;
            }
        }
        else
        {
            const bool RetainedScan=RetainMeasuredScanForRichFixture(Group.Kind,Group.Variant);
            auto* Art=RetainedScan?Wind.FindValidatedStaticScan(*Owner.GetWorld(),Group.Kind,Group.Variant):Resolve<UStaticMesh>(Package);FString Readiness;
            // Never silently reload or synchronously finish a lost sealed
            // static scan on a live tile in this measured experiment.
            if(RetainedScan&&(!Art||Art->IsCompiling()))return Fail(TEXT("Studio retained measured scan identity/readiness lost"));
            if(Group.The8C){const auto* S=HanamiThe8FloorNative::Source(2);if(!Art||Art->GetPathName()!=S->Mesh||Art->IsCompiling()||!Art->HasValidRenderData(true)||!Art->GetBoundingBox().Min.Equals(S->Min,.25)||!Art->GetBoundingBox().Max.Equals(S->Max,.25))return Fail(TEXT("Exact C research source changed"));}
            else if(!EnsureScanReady(Art,Group.Kind,Group.Variant,Readiness))return Fail(Readiness);
            const FBox Bounds=Art->GetBoundingBox();if(!Bounds.IsValid||Bounds.GetSize().GetMin()<=0.)return Fail(TEXT("Invalid scanned bounds"));
            const auto* FieldSource=Group.Field?HanamiBroadField::Find(Group.Variant):nullptr;
            if(Group.Field&&(!FieldSource||Art->GetNumTriangles(0)<=0||unsigned(Art->GetNumTriangles(0))>FieldSource->Triangles||
               FMath::Abs(Bounds.GetSize().X*.01-FieldSource->WidthM)>.01||FMath::Abs(Bounds.GetSize().Y*.01-FieldSource->DepthM)>.01||FMath::Abs(Bounds.GetSize().Z*.01-FieldSource->HeightM)>.01))
                return Fail(TEXT("Broad field native source geometry budget or bounds changed"));
            const bool Alive=Rooted(Group.Kind),Solid=Group.How==Contact::Obstacle;
            if(Group.Horizon){const auto* Src=HanamiHorizonEcology::Find(Group.Variant);const auto* Dims=HanamiBroadField::Find(Group.Variant);if(!Src||!Dims||!HanamiHorizonEcology::NativeSource(Group.Variant,unsigned(Art->GetNumTriangles(0)),Bounds.GetSize().Z*.01)||std::string_view(TCHAR_TO_UTF8(Package))!=Src->Package||FMath::Abs(Bounds.GetSize().X*.01-Dims->WidthM)>.001||FMath::Abs(Bounds.GetSize().Y*.01-Dims->DepthM)>.001)return Fail(TEXT("Horizon actual native original source package/triangles/bounds mismatch"));}
            const auto* Body=Art->GetBodySetup();
            const bool AuthoredSolid=Solid&&Body&&(Body->AggGeom.GetElementCount()>0||Body->GetCollisionTraceFlag()==CTF_UseComplexAsSimple);
            // A private import may omit authored simple collision. Keep the
            // source mesh untouched and create a conservative interior box
            // from its actual transformed bounds, explicitly counted as a
            // fit requiring rendered/physical review, not source collision.
            auto* Batch=NewObject<UHierarchicalInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);Attach(Batch);
            Verdant::Lantern::ConfigureStaticRendering(*Batch,Art);Batch->SetStaticMesh(Art);
            if(Group.The8C){
                auto* Mat=Art->GetMaterial(0);auto* Island=Cast<AIsland>(&Owner);
                if(!Island||!Mat||Batch->GetMaterial(0)!=Mat||Mat->GetPathName()!=HanamiThe8FloorNative::Source(2)->Material||!Mat->IsTwoSided())return Fail(TEXT("Exact authored C research material changed"));
                const auto* Clock=Owner.GetWorld()->GetGameState();const double Now=Clock?Clock->GetServerWorldTimeSeconds():Owner.GetWorld()->GetTimeSeconds();const auto Actual=Island->WindAt(Now);
                if(Actual.ContainsNaN())return Fail(TEXT("Actual C research owner wind unavailable"));const bool Calm=Actual.Size()<.03;const auto Basis=Calm?FVector2D(1.,0.):Actual.GetSafeNormal();
                const TCHAR* Axis[]={TEXT("Normalized Wind Direction X Axis"),TEXT("Normalized Wind Direction Y Axis")};
                const TCHAR* Rot[]={TEXT("Max Rotation 1"),TEXT("Max Rotation 2"),TEXT("Max Rotation 3"),TEXT("Max Rotation 4")};
                const float Authored[]={.03f,0.f,10.f,.009174f};
                const auto Scalar=[](UMaterialInterface* M,const TCHAR* Name,float& Out){return M->GetScalarParameterValue(FHashedMaterialParameterInfo(Name),Out);};
                const auto Vector=[](UMaterialInterface* M,const TCHAR* Name,FLinearColor& Out){return M->GetVectorParameterValue(FHashedMaterialParameterInfo(Name),Out);};
                float Phase=0,Horizontal=0;if(!Scalar(Mat,TEXT("Wind Speed"),Phase)||!Scalar(Mat,TEXT("Wind Horizontal Speed "),Horizontal)||!FMath::IsNearlyEqual(Phase,.25f,.00001f)||!FMath::IsNearlyEqual(Horizontal,0.f,.00001f))return Fail(TEXT("Exact authored C phase changed"));
                for(int32 I=0;I<4;++I){float V=0;if(!Scalar(Mat,Rot[I],V)||!FMath::IsNearlyEqual(V,Authored[I],.00001f))return Fail(TEXT("Exact authored C rotation changed"));}
                FLinearColor X,Y;if(!Vector(Mat,Axis[0],X)||!Vector(Mat,Axis[1],Y)||!X.Equals(FLinearColor(1,0,0,1),.00001f)||!Y.Equals(FLinearColor(0,1,0,1),.00001f))return Fail(TEXT("Actual original C basis changed"));
                auto* MID=UMaterialInstanceDynamic::Create(Mat,Batch);if(!MID)return Fail(TEXT("Actual C research MID unavailable"));
                const FLinearColor BX(float(Basis.X),float(Basis.Y),X.B,X.A),BY(float(-Basis.Y),float(Basis.X),Y.B,Y.A);
                MID->SetVectorParameterValue(Axis[0],BX);MID->SetVectorParameterValue(Axis[1],BY);if(Calm)MID->SetScalarParameterValue(Rot[0],0.f);
                Batch->SetMaterial(0,MID);float ActualPhase=0,ActualHorizontal=0;
                if(Batch->GetMaterial(0)!=MID||MID->Parent!=Mat||!Vector(MID,Axis[0],X)||!Vector(MID,Axis[1],Y)||!X.Equals(BX,.00001f)||!Y.Equals(BY,.00001f)||!Scalar(MID,TEXT("Wind Speed"),ActualPhase)||!Scalar(MID,TEXT("Wind Horizontal Speed "),ActualHorizontal)||!FMath::IsNearlyEqual(ActualPhase,Phase,.00001f)||!FMath::IsNearlyEqual(ActualHorizontal,Horizontal,.00001f))return Fail(TEXT("Exact C research MID readback differs"));
                for(int32 I=0;I<4;++I){float V=0;if(!Scalar(MID,Rot[I],V)||!FMath::IsNearlyEqual(V,I==0&&Calm?0.f:Authored[I],.00001f))return Fail(TEXT("Actual C authored rotation readback differs"));}
                Batch->ComponentTags.Add(TEXT("HanamiCResearch"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_C_RESEARCH_OWNER clock=%.6f owner_mps=%.6f,%.6f fixed_admission_basis=%.6f,%.6f authored_phase=%.6f,%.6f source_rotation=%.6f continual_direction_not_qualified=1 amplitude_si_calibrated=0"),Now,Actual.X,Actual.Y,Basis.X,Basis.Y,double(Phase),double(Horizontal),Calm?0.:double(Authored[0]));
            }
            else if(!BindMaterial(*Batch,*Art,Group.Kind,Group.Variant))return Fail(FString::Printf(TEXT("Source scan material mapping failed: %s"),Package));
            Batch->SetCollisionEnabled(AuthoredSolid?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
            if(AuthoredSolid){Batch->SetCollisionObjectType(ECC_WorldStatic);Batch->SetCollisionResponseToAllChannels(ECR_Block);}
            Batch->SetCanEverAffectNavigation(false);Batch->SetGenerateOverlapEvents(false);Batch->SetCastShadow(true);Batch->SetEvaluateWorldPositionOffset(Alive||Alder);
            if(Alder){Batch->ComponentTags.Add(TEXT("StudioAlderUnderwood"));Batch->SetBoundsScale(1.35f);}
            if(Alive){Batch->ComponentTags.Add(TEXT("GroundContactRooted"));Batch->SetBoundsScale(1.55f);Out.RootedGroundInstances+=unsigned(Group.Items.Num());}
            ApplyGrassBoundsWitness(*Batch,*Art,Owner.GetWorld(),Group.Kind,Group.Variant,Group.How);
            if(AuthoredSolid)Out.PhysicalScanInstances+=unsigned(Group.Items.Num());
            if(Alive){
                // All native rooted materials share this actual mesh-local CPD ABI.
                // In particular the scan Fern/Grass/Flower WPO returns zero if
                // PlantHeight (CPD21) is left at its material default of zero.
                const FVector Heel(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z),Size=Bounds.GetSize();
                if((Group.Kind==Role::Fern||Group.Kind==Role::Grass||Group.Kind==Role::Flower)&&Size.Z<1.)
                    return Fail(TEXT("Studio authentic scan has invalid living-ground root height"));
                Batch->SetCustomPrimitiveDataFloat(20,float(Heel.Z));Batch->SetCustomPrimitiveDataFloat(21,float(Size.Z));
                Batch->SetCustomPrimitiveDataFloat(22,float(Heel.X));Batch->SetCustomPrimitiveDataFloat(23,float(Heel.Y));
            }
            const bool AreaLayer=AreaCount>0;
            const int32 End=Group.Horizon?11200:AreaLayer?1400:Group.Field?(FieldSource->Tall?4200:2300):Group.Sward?2300:Alder||Group.Kind==Role::ShrubMiddle?14500:Solid?(GeologicalRock(Group.Kind)?17200:13000):Group.Kind==Role::LivingMoss?1100:(CC0Living(Group.Kind)||GroundAccentLiving(Group.Kind))?2400:Alive?5300:3300;
            Batch->SetCullDistances(Group.Horizon?9000:AreaLayer?900:Group.Field?(FieldSource->Tall?3200:1800):Group.Sward?1100:End*4/5,End);Batch->SetWorldPositionOffsetDisableDistance(End);
            TArray<TWeakObjectPtr<UPrimitiveComponent>> Colliders;if(SeatWitness)Colliders.Reserve(Group.Items.Num());
            NativeSeatTiming.PosesBegin();
            for(const auto& P:Group.Items)
            {
                if(SeatWitness)Colliders.AddDefaulted();
                const FTransform Pose=Transform(P,Bounds,Alder);if(!Pose.IsValid()||Pose.GetScale3D().GetMin()<=0.)return Fail(TEXT("Invalid scan pose"));Poses.Add(Pose);
                if(Group.The8C){
                    const auto* S=HanamiThe8FloorNative::Source(2);if(!TerrainSurface||S->SupportCount!=66||!P.The8CResearch)return Fail(TEXT("C research root source support unavailable"));
                    for(int32 I=0;I<S->SupportCount;++I){const FVector V=Frame.TransformPosition(Pose.TransformPosition(S->Support[I]));FHitResult Hit;
                        if(!TerrainSurface->LineTraceComponent(Hit,V+FVector(0,0,8.),V-FVector(0,0,8.),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=TerrainSurface||V.Z-Hit.ImpactPoint.Z>S->GapCm||Hit.ImpactPoint.Z-V.Z>S->BuryCm)return Fail(TEXT("C research actual 66-point root support failed"));}
                }
                if(Alder&&P.Interaction==Contact::Trunk)
                {
                    // Same conservative young trunk-only proxy as native
                    // skeletal saplings, based on actual source dimensions.
                    if(P.Variant>=2||P.Scale<.93||P.Scale>1.07||P.TargetLengthM!=0.)return Fail(TEXT("Invalid native-scale Alder trunk placement"));
                    const double Height=Bounds.GetSize().Z*Pose.GetScale3D().Z;
                    const float RadiusCm=float(FMath::Clamp(Height*.012,4.,17.));
                    const float HalfHeight=float(FMath::Clamp(Height*.15,25.,200.));
                    auto* Trunk=NewObject<UCapsuleComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);Attach(Trunk);
                    Trunk->SetCapsuleSize(RadiusCm,FMath::Max(RadiusCm,HalfHeight));Trunk->SetRelativeLocation(FVector(P.X*100.,P.Y*100.,(P.Z+P.EmbedM)*100.+HalfHeight));
                    Trunk->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Trunk->SetCollisionObjectType(ECC_WorldStatic);Trunk->SetCollisionResponseToAllChannels(ECR_Block);Trunk->SetGenerateOverlapEvents(false);Trunk->SetCanEverAffectNavigation(false);Trunk->SetHiddenInGame(true);Trunk->RegisterComponent();
                    if(!Trunk->IsRegistered())return Fail(TEXT("Alder trunk collider failed"));++Out.TreeColliders;
                    if(SeatWitness)Colliders.Last()=Trunk;
                }
                else if(Alder&&(P.Variant!=2||P.Interaction!=Contact::None||P.Scale<.93||P.Scale>1.07||P.TargetLengthM!=0.))
                    return Fail(TEXT("Invalid visual-only Alder seedling placement"));
                if(Solid&&!AuthoredSolid)
                {
                    auto* Shape=NewObject<UBoxComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);Attach(Shape);
                    const FVector E=Bounds.GetExtent()*Pose.GetScale3D();
                    const FVector Fit=Group.Kind==Role::ScanRoot?FVector(.40,.40,.68):P.Group==Assembly::Bedrock?FVector(.55,.55,.65):FVector(.82,.82,.72);
                    Shape->SetBoxExtent(FVector(FMath::Max(1.,Fit.X*E.X),FMath::Max(1.,Fit.Y*E.Y),FMath::Max(1.,Fit.Z*E.Z)));
                    Shape->SetRelativeLocation(Pose.TransformPosition(Bounds.GetCenter()-FVector(0.,0.,.15*Bounds.GetExtent().Z)));Shape->SetRelativeRotation(Pose.GetRotation());
                    Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Shape->SetCollisionObjectType(ECC_WorldStatic);Shape->SetCollisionResponseToAllChannels(ECR_Block);Shape->SetGenerateOverlapEvents(false);Shape->SetCanEverAffectNavigation(false);Shape->SetHiddenInGame(true);Shape->RegisterComponent();
                    if(!Shape->IsRegistered())return Fail(TEXT("Scanned obstacle fit collider failed"));++Out.FallbackScanColliders;
                    if(P.Group==Assembly::Bedrock)UE_LOG(LogTemp,Display,TEXT("STUDIO_BEDROCK_PROXY id=%016llx source=%s conservative_interior=1 actual_mesh_collision=0"),P.Id,Package);
                    if(SeatWitness)Colliders.Last()=Shape;
                }
            }
            Batch->InstancingRandomSeed=int32(Mix(uint64(uint32(Plan.X))<<32^uint32(Plan.Y)^Key)&0x7ffffffeull)+1;
            NativeSeatTiming.AddInstancesBegin();Batch->AddInstances(Poses,false,false,false);NativeSeatTiming.RegistrationBegin();Batch->RegisterComponent();NativeSeatTiming.ReadbackStarted();
            if(!Batch->IsRegistered()||Batch->GetInstanceCount()!=Poses.Num())return Fail(TEXT("Scanned assembly registration mismatch"));
            if(Alive){
                const auto& D=Batch->GetCustomPrimitiveData().Data;
                const FVector Heel(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z);
                const bool Correct=D.IsValidIndex(23)&&D[20]==float(Heel.Z)&&D[21]==float(Bounds.GetSize().Z)&&D[22]==float(Heel.X)&&D[23]==float(Heel.Y)&&Batch->bEvaluateWorldPositionOffset;
                if(!Correct)return Fail(TEXT("Studio actual rooted WPO data readback failed"));
                if(AreaCount){UE_LOG(LogTemp,Display,TEXT("STUDIO_SHADE_AREA_ROOTED_BATCH role=%u variant=%u count=%d heel_z=%.6f height=%.6f wpo=1"),unsigned(Group.Kind),Group.Variant,Batch->GetInstanceCount(),D[20],D[21]);}
                else if(GroundAccentLiving(Group.Kind))
                {
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_ACCENT_ROOTED_BATCH role=%u variant=%u count=%d heel_z=%.6f height=%.6f heel_x=%.6f heel_y=%.6f wpo=1"),unsigned(Group.Kind),Group.Variant,Batch->GetInstanceCount(),D[20],D[21],D[22],D[23]);
                }
                else if(CC0Living(Group.Kind))
                {
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_CC0_ROOTED_BATCH role=%u variant=%u count=%d heel_z=%.6f height=%.6f heel_x=%.6f heel_y=%.6f wpo=1"),unsigned(Group.Kind),Group.Variant,Batch->GetInstanceCount(),D[20],D[21],D[22],D[23]);
                }
                else if(FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioCoverage")))
                {
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_SCAN_ROOTED_BATCH tile=%d,%d role=%u variant=%u count=%d heel_z=%.6f height=%.6f heel_x=%.6f heel_y=%.6f wpo=1 registered=1"),
                        Plan.X,Plan.Y,unsigned(Group.Kind),Group.Variant,Batch->GetInstanceCount(),D[20],D[21],D[22],D[23]);
                }
            }
            if(Alder)UE_LOG(LogTemp,Display,TEXT("STUDIO_ALDER_BATCH variant=%u source=%s material=%s wpo=%d actual_native_scale=1 count=%d"),
                Group.Variant,Package,Sources::AlderWindLeaf,int32(Batch->bEvaluateWorldPositionOffset),Batch->GetInstanceCount());
            const bool FernReadback=Group.Kind==Role::Fern&&FParse::Param(FCommandLine::Get(),TEXT("StudioFernScaleReadback"));
            double FernMinScale=1.e20,FernMaxScale=0.,FernMeanScale=0.;int32 FernPoseCount=0;
            for(int32 I=0;I<Poses.Num();++I)
            {
                FTransform Actual;if(!Batch->GetInstanceTransform(I,Actual,false)||!SamePose(Actual,Poses[I]))return Fail(TEXT("Native scan pose readback failed"));
                if(FernReadback){
                    const FVector NativeScale=Actual.GetScale3D();
                    if(Group.How!=Contact::Rooted||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
                        (!FMath::IsNearlyEqual(NativeScale.X,NativeScale.Y,.0001)||!FMath::IsNearlyEqual(NativeScale.X,NativeScale.Z,.0001))||!FMath::IsNearlyEqual(NativeScale.X,Group.Items[I].Scale,.0001))return Fail(TEXT("Actual rooted fern scale differs from planned uniform source"));
                    FernMinScale=FMath::Min(FernMinScale,NativeScale.X);FernMaxScale=FMath::Max(FernMaxScale,NativeScale.X);FernMeanScale+=NativeScale.X;++FernPoseCount;
                }
                const auto& P=Group.Items[I];
                if(Group.Horizon){
                    const FVector SourceHeel(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z),WorldHeel=Batch->GetComponentTransform().TransformPosition(Actual.TransformPosition(SourceHeel));
                    int32 StartCull=0,EndCull=0;Batch->GetCullDistances(StartCull,EndCull);FHitResult Ground;
                    if(!Batch->IsRegistered()||!Batch->ComponentHasTag(TEXT("GroundContactRooted"))||!Batch->bEvaluateWorldPositionOffset||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||!Actual.GetScale3D().Equals(FVector(1.),.0001)||StartCull!=9000||EndCull!=11200||!TerrainSurface->LineTraceComponent(Ground,WorldHeel+FVector(0,0,20.),WorldHeel-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)||Ground.GetComponent()!=TerrainSurface||Ground.ImpactNormal.Z<.89||FMath::Abs(Ground.ImpactPoint.Z-WorldHeel.Z-P.EmbedM*100.)>1.5)return Fail(TEXT("Horizon actual registered source root/cull contact mismatch"));
                    for(unsigned Rim=0;Rim<8;++Rim){const double Angle=2.*Pi*Rim/8.;const FVector Offset(9.*std::cos(Angle),9.*std::sin(Angle),0.);const FVector Point=Ground.ImpactPoint+Offset;FHitResult Hit;
                        if(!TerrainSurface->LineTraceComponent(Hit,Point+FVector(0,0,20.),Point-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=TerrainSurface||Hit.ImpactNormal.Z<.89||FMath::Abs(Hit.ImpactPoint.Z-(Ground.ImpactPoint.Z-(Ground.ImpactNormal.X*Offset.X+Ground.ImpactNormal.Y*Offset.Y)/Ground.ImpactNormal.Z))>3.5)return Fail(TEXT("Horizon actual eight-point terrain support mismatch"));}
                    ++Out.HorizonRoots;Out.HorizonTriangles+=HanamiHorizonEcology::Find(P.Variant)->Upper;
                }
                if(P.HabitatRecoveryTriangles){
                    namespace G=WildwoodStudio::HanamiGroundGuildRecovery;
                    const unsigned Guild=P.Kind==Role::Grass?0u:P.Kind==Role::Fern?1u:P.Kind==Role::ShrubMiddle?2u:3u;
                    const FVector NativeRecoveryScale=Actual.GetScale3D();
                    if(!WildwoodStudio::HanamiPreview02Has(WildwoodStudio::HanamiPreview02::GroundGuildRecovery)||!SeatWitness||!TerrainSurface||Guild>=3||P.Group!=Assembly::GroundMass||P.Interaction!=Contact::Rooted||
                        P.Scale!=1.||!NativeRecoveryScale.Equals(FVector(1.),.0001)||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||!Batch->bEvaluateWorldPositionOffset||
                        Art->GetNumTriangles(0)<=0||unsigned(Art->GetNumTriangles(0))!=P.HabitatRecoveryTriangles||P.HabitatRecoveryTriangles>(G::TriangleCap+(Plan.HabitatLush?HanamiLushGuild::ExtraTriangles:0u))-ActualRecoveryTriangles)return Fail(TEXT("Ground guild actual source geometry/cost or root scope changed"));
                    const FVector RecoverySourceHeel(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z);
                    const FVector RecoveryHeel=Batch->GetComponentTransform().TransformPosition(Actual.TransformPosition(RecoverySourceHeel));FHitResult RecoveryHit;
                    if(!TerrainSurface->LineTraceComponent(RecoveryHit,RecoveryHeel+FVector(0,0,20.),RecoveryHeel-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)||RecoveryHit.GetComponent()!=TerrainSurface||RecoveryHit.ImpactNormal.Z<.90||FMath::Abs(RecoveryHit.ImpactPoint.Z-RecoveryHeel.Z-P.EmbedM*100.)>1.5)return Fail(TEXT("Ground guild native terrain heel contact failed"));
                    if(P.HabitatLushRoot){if(!Plan.HabitatLush||!WildwoodStudio::HanamiPreview02LushGuildCandidate()||P.HabitatRecoveryTriangles>HanamiLushGuild::ExtraTriangles-ActualLushTriangles)return Fail(TEXT("Lush guild native scope or budget mismatch"));++ActualLushRoots;ActualLushTriangles+=P.HabitatRecoveryTriangles;++ActualLushGuilds[Guild];}
                    ++ActualRecoveryRoots;ActualRecoveryTriangles+=P.HabitatRecoveryTriangles;++ActualRecoveryGuilds[Guild];
                }
                if(P.Kind==Role::GroundBranch&&DryBranchesScope()){
                    if(!SeatWitness||!TerrainSurface||P.Variant<1||P.Variant>2||P.Scale!=1.||P.Interaction!=Contact::None||
                       P.EmbedM>.065||P.EmbedM<.012||!Actual.GetScale3D().Equals(FVector(1.),.0001)||
                       Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Batch->CanEverAffectNavigation()||Batch->GetGenerateOverlapEvents()||Batch->bEvaluateWorldPositionOffset)return Fail(TEXT("Dry branch native scope/low source differs"));
                    const FVector BranchExtent=Bounds.GetExtent(),BranchCenter=Bounds.GetCenter();double BranchMaxError=0.;
                    if(Bounds.GetSize().Z-P.EmbedM*100.>8.001)return Fail(TEXT("Dry branch exceeds nonblocking height"));
                    for(double BranchDX:{-1.,1.})for(double BranchDY:{-1.,1.}){
                        const FVector BranchLocal(BranchCenter.X+BranchDX*BranchExtent.X,BranchCenter.Y+BranchDY*BranchExtent.Y,Bounds.Min.Z);
                        const FVector BranchExpected=Batch->GetComponentTransform().TransformPosition(Actual.TransformPosition(BranchLocal))+Frame.TransformVector(FVector(0.,0.,P.EmbedM*100.));
                        FHitResult BranchGround;
                        if(!TerrainSurface->LineTraceComponent(BranchGround,BranchExpected+FVector(0,0,15.),BranchExpected-FVector(0,0,15.),FCollisionQueryParams::DefaultQueryParam)||BranchGround.GetComponent()!=TerrainSurface)return Fail(TEXT("Dry branch actual corner terrain support missing"));
                        const double BranchErrorCm=FMath::Abs(BranchGround.ImpactPoint.Z-BranchExpected.Z);BranchMaxError=FMath::Max(BranchMaxError,BranchErrorCm);
                        if(BranchErrorCm>2.2)return Fail(TEXT("Dry branch actual corner terrain residual exceeds source gate"));
                    }
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DRY_BRANCH_SEAT tile=%d,%d id=%016llx variant=%u source=%s actual_rays=4 max_error_cm=%.6f scale=1 no_collision=1 no_nav=1 wpo=0 optical=0"),Plan.X,Plan.Y,P.Id,P.Variant,Package,BranchMaxError);
                }
                if(P.OriginalVisualRole!=Role::Count)
                {
                    // Actual registered replacement only; preserve physical root/ID,
                    // no new gameplay authority or invented placement.
                    if(!GroundArtRequested()||!FParse::Param(FCommandLine::Get(),TEXT("StudioGroundArtVariations"))||
                        !GroundAccentLiving(P.Kind)||P.Interaction!=Contact::Rooted||
                        (P.OriginalVisualRole!=Role::Grass&&P.OriginalVisualRole!=Role::Flower)||
                        P.OriginalVisualVariant>=Variants(P.OriginalVisualRole)||P.OriginalVisualScale<=0.)
                        return Fail(TEXT("Invalid grounded visual substitution"));
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_ACCENT_REPLACEMENT tile=%d,%d id=%016llx old_role=%u old_variant=%u new_role=%u new_variant=%u xy_m=%.5f,%.5f old_scale=%.6f new_scale=%.6f same_root=1 native=1"),
                        Plan.X,Plan.Y,P.Id,unsigned(P.OriginalVisualRole),P.OriginalVisualVariant,unsigned(P.Kind),P.Variant,P.X,P.Y,P.OriginalVisualScale,P.Scale);
                }
                if(P.Group==Assembly::ShadeUnderstory||P.Group==Assembly::ShadeCoverage)
                {
                    // StudioWorld enables the existing V8 rooted shade population
                    // for every admitted typed Preview02 recipe as well as the
                    // legacy V8 diagnostic. Validate that same authority here;
                    // the independent ShadeCoverage scope is deliberately unchanged.
                    const bool ShadePopulationAdmitted=P.Group==Assembly::ShadeCoverage?ShadeCoverageScope(FCommandLine::Get()):
                        (ShadeUnderstoryScope(FCommandLine::Get())||WildwoodStudio::HanamiPreview02Scope()||HanamiSpringHabitatV8Scope());
                    if(!ShadePopulationAdmitted)return Fail(TEXT("Shade understory planned owner scope differs"));
                    if(!P.Id||P.Interaction!=Contact::Rooted||P.GroundCanopyLight<0.||P.GroundCanopyLight>.78||P.Scale<.86||P.Scale>1.040001||
                        (P.Kind!=Role::Fern&&P.Kind!=Role::ShrubMiddle&&P.Kind!=Role::ShrubFringe&&P.Kind!=Role::Nettle)||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||!Batch->bEvaluateWorldPositionOffset||Batch->CanEverAffectNavigation())
                        return Fail(TEXT("Shade understory actual rooted nonblocking source differs"));
                    const FVector Heel(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z);
                    const FVector Point=Frame.TransformPosition(Actual.TransformPosition(Heel)+FVector(0,0,P.EmbedM*100.));
                    FHitResult RootHit;
                    if(!TerrainSurface->LineTraceComponent(RootHit,Point+FVector(0,0,12.),Point-FVector(0,0,12.),FCollisionQueryParams::DefaultQueryParam)||FVector::Dist(RootHit.ImpactPoint,Point)>.10)
                        return Fail(TEXT("Shade understory actual terrain root seat differs"));
                    ++ActualShadeUnderstory;++ActualShadeRoles[ShadeRoleIndex(P.Kind)];
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_SHADE_UNDERSTORY_INSTANCE tile=%d,%d id=%016llx colony=%016llx role=%u variant=%u source=%s scale=%.6f width_m=%.6f depth_m=%.6f height_m=%.6f light=%.6f actual_root_error_cm=%.6f actual_pose=1 rooted_wpo=1 query=0 nav=0 area_layer=%d xy_m=%.6f,%.6f root_world_cm=%.6f,%.6f,%.6f"),Plan.X,Plan.Y,static_cast<unsigned long long>(P.Id),static_cast<unsigned long long>(P.AssemblyId),unsigned(P.Kind),P.Variant,Package,P.Scale,Bounds.GetSize().X*.01*P.Scale,Bounds.GetSize().Y*.01*P.Scale,Bounds.GetSize().Z*.01*P.Scale,P.GroundCanopyLight,FVector::Dist(RootHit.ImpactPoint,Point),int32(P.Group==Assembly::ShadeCoverage),P.X,P.Y,Point.X,Point.Y,Point.Z);
                }
                if(Group.Items[I].MossColony!=MossNiche::None)
                {
                    const auto& MossItem=Group.Items[I];const FVector Heel(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z);
                    const FVector LocalHeel=Actual.TransformPosition(Heel),Expected(MossItem.X*100.,MossItem.Y*100.,MossItem.Z*100.);
                    const double HeelDelta=FVector::Dist(LocalHeel,Expected);
                    if(Group.Kind!=Role::LivingMoss||MossItem.Interaction!=Contact::Rooted||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||HeelDelta>.05||MossItem.Scale<.89||MossItem.Scale>1.12)
                        return Fail(TEXT("Actual native rooted moss colony pose or collision invalid"));
                    double CornerDelta=0.;
                    for(double U:{-1.,1.})for(double V:{-1.,1.}){
                        const FVector Corner=Frame.TransformPosition(Actual.TransformPosition(Heel+FVector(U*Bounds.GetExtent().X,V*Bounds.GetExtent().Y,0.)));
                        FHitResult MossHit;
                        if(!TerrainSurface->LineTraceComponent(MossHit,Corner+FVector(0,0,20.),Corner-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)||!MossHit.ImpactNormal.IsNormalized()||MossHit.ImpactNormal.Z<.82)
                            return Fail(TEXT("Actual moss colony source footprint has no dry terrain support"));
                        CornerDelta=FMath::Max(CornerDelta,FMath::Abs(MossHit.ImpactPoint.Z-Corner.Z-MossItem.EmbedM*100.));
                    }
                    if(CornerDelta>.9)return Fail(TEXT("Actual moss colony source footprint deviates from terrain"));
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_MOSS_COLONY_INSTANCE tile=%d,%d id=%016llx colony=%016llx parent=%016llx niche=%u variant=%u source=%s scale=%.6f heel_delta_cm=%.6f corner_delta_cm=%.6f native_collision=0 rooted=1 actual_instance=1"),Plan.X,Plan.Y,
                        static_cast<unsigned long long>(MossItem.Id),static_cast<unsigned long long>(MossItem.AssemblyId),static_cast<unsigned long long>(MossItem.ParentId),unsigned(MossItem.MossColony),Group.Variant,Package,MossItem.Scale,HeelDelta,CornerDelta);
                }
                if(SeatWitness)
                {
                    FSeatedItem Item;Item.Id=P.Id;Item.AssemblyId=P.AssemblyId;Item.Kind=P.Kind;Item.Variant=P.Variant;Item.BroadFieldRoot=Group.Field;Item.HabitatRecoveryRoot=P.HabitatRecoveryTriangles!=0;Item.HorizonRoot=P.HorizonRoot;Item.Component=Batch;Item.StaticIndex=I;Item.PhysicalCollider=Colliders[I];
                    Item.SourceHeel=P.The8CResearch?FVector(0.,0.,HanamiMeadowCResearch::RootPlaneCm):Alder?FVector(0,0,Bounds.Min.Z):FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z);Item.InitialHeelWorld=Batch->GetComponentTransform().TransformPosition(Actual.TransformPosition(Item.SourceHeel));Item.EmbedCm=P.EmbedM*100.;
                    Out.SeatedItems.Add(MoveTemp(Item));
                }
                const FMatrix44f Matrix(Actual.ToMatrixWithScale());Out.PoseDigest=FCrc::MemCrc32(&Matrix,sizeof(Matrix),Out.PoseDigest);
            }
            if(FernReadback){
                if(FernPoseCount!=Batch->GetInstanceCount()||FernPoseCount<=0)return Fail(TEXT("Incomplete actual fern scale readback"));
                UE_LOG(LogTemp,Display,TEXT("STUDIO_FERN_SCALE_BATCH tile=%d,%d variant=%u count=%d scale_min=%.6f scale_max=%.6f scale_mean=%.6f width_max_m=%.6f depth_max_m=%.6f height_max_m=%.6f native_uniform=1 rooted=1 collision=0"),
                    Plan.X,Plan.Y,Group.Variant,FernPoseCount,FernMinScale,FernMaxScale,FernMeanScale/double(FernPoseCount),Bounds.GetSize().X*.01*FernMaxScale,Bounds.GetSize().Y*.01*FernMaxScale,Bounds.GetSize().Z*.01*FernMaxScale);
            }
        }
        if(Group.The8C)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_C_RESEARCH_TILE tile=%d,%d source=%s actual_registered=%d actual_support_per_root=66 native_scale=1 original_material_parent=1 wpo_authored=1 amplitude_si_calibrated=0 world_motion_qualified=0 stock_added=0 release=0"),Plan.X,Plan.Y,Package,Poses.Num());
        Out.Instances+=unsigned(Poses.Num());
        if(Group.Field){
            const auto* S=HanamiBroadField::Find(Group.Variant);const auto* ExactArt=Resolve<UStaticMesh>(Package);
            if(!S||!ExactArt)return Fail(TEXT("Broad field native registered source missing"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BROAD_FIELD_BATCH tile=%d,%d variant=%u source=%s count=%d source_triangles_upper=%u actual_lod0_triangles=%d tall=%d start_cull_cm=%d end_cull_cm=%d root_native_scale=1 rooted=1 actual_registered=1 optical_cover=0 release=0"),Plan.X,Plan.Y,Group.Variant,Package,Poses.Num(),S->Triangles,ExactArt->GetNumTriangles(0),int32(S->Tall),S->Tall?3200:1800,S->Tall?4200:2300);
        }
        if(Group.Sward){UE_LOG(LogTemp,Display,TEXT("STUDIO_GRASS_SWARD_BATCH tile=%d,%d role=5 variant=%u source=%s count=%d interaction=1 start_cull_cm=1100 end_cull_cm=2300 actual_registered=1"),Plan.X,Plan.Y,Group.Variant,Package,Poses.Num());}
        if(AreaCount){UE_LOG(LogTemp,Display,TEXT("STUDIO_SHADE_AREA_BATCH tile=%d,%d role=%u variant=%u source=%s count=%d"),Plan.X,Plan.Y,unsigned(Group.Kind),Group.Variant,Package,Poses.Num());}
        else if(Group.Sward){UE_LOG(LogTemp,Display,TEXT("STUDIO_ART_BATCH tile=%d,%d role=%u variant=%u source=%s count=%d interaction=%u sward=1"),Plan.X,Plan.Y,unsigned(Group.Kind),Group.Variant,Package,Poses.Num(),unsigned(Group.How));}
        else{UE_LOG(LogTemp,Display,TEXT("STUDIO_ART_BATCH tile=%d,%d role=%u variant=%u source=%s count=%d interaction=%u"),Plan.X,Plan.Y,unsigned(Group.Kind),Group.Variant,Package,Poses.Num(),unsigned(Group.How));}
        NativeSeatTiming.GroupDone(Key,Poses.Num());
    }
    NativeSeatTiming.GroupsDone();
    if(Out.HorizonRoots!=Plan.HorizonRoots||Out.HorizonTriangles!=Plan.HorizonTriangles||Out.HorizonRoots>HanamiHorizonEcology::MaxRootsPerChunk)return Fail(TEXT("Horizon exact registered source budget mismatch"));
    if(Plan.HorizonRoots)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HORIZON_NATIVE tile=%d,%d actual_roots=%u source_triangles_upper=%u cull_cm=9000,11200 same_canopy_contact_owner=1 exact_native_seat=1 separate_source_id=1 optical=0 release=0"),Plan.X,Plan.Y,Out.HorizonRoots,Out.HorizonTriangles);
    if(std::size_t(Out.Instances)!=Plan.Items.size())return Fail(TEXT("Studio placement total mismatch"));
    if(!Plan.LowForestApronIds.empty()){
        if(!SeatWitness||Plan.LowForestApronIds.size()>LowForestApronCap||Plan.LowForestApronTriangles>LowForestApronTriangleCap)return Fail(TEXT("Low forest apron source budget mismatch"));
        unsigned NativeTriangles=0,Fringe=0,Nettles=0;
        for(const auto Id:Plan.LowForestApronIds){const FSeatedItem* Found=nullptr;for(const auto& Item:Out.SeatedItems)if(Item.Id==Id){if(Found)return Fail(TEXT("Low forest duplicate native source"));Found=&Item;}
            if(!Found||Found->PhysicalCollider.IsValid()||(Found->Kind!=Role::ShrubFringe&&Found->Kind!=Role::Nettle))return Fail(TEXT("Low forest actual rooted native source missing"));
            const auto* Mesh=Cast<UInstancedStaticMeshComponent>(Found->Component.Get());FTransform Pose;
            if(!Mesh||!Mesh->IsRegistered()||Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||!Mesh->GetStaticMesh()||Found->StaticIndex<0||!Mesh->GetInstanceTransform(Found->StaticIndex,Pose,true)||!Pose.GetScale3D().Equals(FVector::OneVector,.0001))return Fail(TEXT("Low forest actual native pose/source changed"));
            NativeTriangles+=unsigned(Mesh->GetStaticMesh()->GetNumTriangles(0));Fringe+=Found->Kind==Role::ShrubFringe;Nettles+=Found->Kind==Role::Nettle;
        }
        if(NativeTriangles!=Plan.LowForestApronTriangles)return Fail(TEXT("Low forest actual native triangle ledger mismatch"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LOW_FOREST_APRON tile=%d,%d eligible=%u actual=%u shrub_fringe=%u nettle=%u actual_triangles=%u existing_stock_retained=1 native_scale=1 no_collision=1 optical=0 release=0"),Plan.X,Plan.Y,Plan.LowForestApronEligible,Fringe+Nettles,Fringe,Nettles,NativeTriangles);
    }
    if(!ValidateFloorClastNative(Plan,Out,Error,TerrainSurface,SeatWitness))return Fail(*Error);
    if(Plan.ArtFernPolicy){
        const auto PlannedFern=std::count_if(Plan.Items.begin(),Plan.Items.end(),[](const Placement& P){return P.Kind==Role::Fern;});
        const auto ActualFern=std::count_if(Out.SeatedItems.begin(),Out.SeatedItems.end(),[](const FSeatedItem& P){return P.Kind==Role::Fern;});
        if(!SeatWitness||PlannedFern!=ActualFern)return Fail(TEXT("Signature art actual fern role count mismatch"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_FERNS tile=%d,%d candidate_core_considered=%u candidate_core_rejected=%u actual_fern=%d seep_retained=1 exact_registered=1 release=0"),Plan.X,Plan.Y,Plan.ArtFernConsidered,Plan.ArtFernRejected,int32(ActualFern));
    }
    if(WildwoodStudio::HanamiPreview02Has(WildwoodStudio::HanamiPreview02::GroundGuildRecovery)){
        namespace G=WildwoodStudio::HanamiGroundGuildRecovery;
        if(ActualRecoveryRoots!=Plan.HabitatRecoveryRoots||ActualRecoveryTriangles!=Plan.HabitatRecoveryTriangles||ActualRecoveryGuilds!=Plan.HabitatRecoveryGuilds||ActualRecoveryRoots>G::RootCap+(Plan.HabitatLush?HanamiLushGuild::ExtraRoots:0u)||ActualRecoveryTriangles>G::TriangleCap+(Plan.HabitatLush?HanamiLushGuild::ExtraTriangles:0u)||ActualRecoveryRoots<ActualLushRoots||ActualRecoveryTriangles<ActualLushTriangles||ActualRecoveryRoots-ActualLushRoots>G::RootCap||ActualRecoveryTriangles-ActualLushTriangles>G::TriangleCap||ActualLushRoots!=Plan.HabitatLushRoots||ActualLushTriangles!=Plan.HabitatLushTriangles||ActualLushRoots>HanamiLushGuild::ExtraRoots||ActualLushTriangles>HanamiLushGuild::ExtraTriangles)return Fail(TEXT("Actual ground guild recovery budget/role mismatch"));
        constexpr std::array<unsigned,3> BaseGuildCaps{G::GrassCap,G::FernCap,G::ShrubCap},LushGuildCaps{72u,48u,12u};
        if(ActualLushGuilds[0]+ActualLushGuilds[1]+ActualLushGuilds[2]!=ActualLushRoots)return Fail(TEXT("Actual lush role count mismatch"));
        for(unsigned GuildIndex=0;GuildIndex<3;++GuildIndex){
            if(ActualLushGuilds[GuildIndex]>ActualRecoveryGuilds[GuildIndex]||ActualLushGuilds[GuildIndex]>LushGuildCaps[GuildIndex]||
               ActualRecoveryGuilds[GuildIndex]-ActualLushGuilds[GuildIndex]>BaseGuildCaps[GuildIndex])return Fail(TEXT("Actual independent lush/base role cap mismatch"));
        }
        if(Plan.HabitatLush){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LUSH_GUILD_TILE tile=%d,%d eligible_cells=%u before_cells=%u after_cells=%u actual_extra=%u actual_extra_lod0_triangles=%u actual_extra_grass=%u actual_extra_fern=%u actual_extra_shrub=%u source_proxy_only=1 original_stock_retained=1 release=0"),Plan.X,Plan.Y,Plan.HabitatLushEligibleCells,Plan.HabitatLushBeforeCells,Plan.HabitatLushAfterCells,ActualLushRoots,ActualLushTriangles,ActualLushGuilds[0],ActualLushGuilds[1],ActualLushGuilds[2]);}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GUILD_RECOVERY_TILE tile=%d,%d eligible=%u actual=%u grass=%u fern=%u shrub=%u actual_lod0_triangles=%u source_scale=1 physical_seat=1 existing_stock_retained=1 optical_cover=0 release=0"),Plan.X,Plan.Y,Plan.HabitatRecoveryEligible,ActualRecoveryRoots,ActualRecoveryGuilds[0],ActualRecoveryGuilds[1],ActualRecoveryGuilds[2],ActualRecoveryTriangles);
    }

    if(CompleteRiverRockSeats&&unsigned(Out.SeatedItems.Num())!=Out.Instances)return Fail(TEXT("RiverRock complete native seat halo roster mismatch"));
    if(CompleteThe8Seats&&unsigned(Out.SeatedItems.Num())!=Out.Instances)return Fail(TEXT("The8 complete native seat halo roster mismatch"));
    if(CompleteCloverSeats&&unsigned(Out.SeatedItems.Num())!=Out.Instances)return Fail(TEXT("Clover complete native seat halo roster mismatch"));
    if(CompleteDenseSeats&&unsigned(Out.SeatedItems.Num())!=Out.Instances)return Fail(TEXT("Dense litter complete native seat halo roster mismatch"));
    if(CompleteBloomSeats&&unsigned(Out.SeatedItems.Num())!=Out.Instances)return Fail(TEXT("Bloom pocket complete native seat halo roster mismatch"));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioGroundAccentPositions"))||DryBranchesScope())
    {
        // Explicit read-only private witness; no new actor, transform, material
        // or biome selection. Keep exact accepted ID and ownership, not a
        // guessed candidate tile center or procedural bounds-only position.
        if(!SeatWitness||(!GroundArtRequested()&&!DryBranchesScope())||!FApp::IsUnattended()||
           !FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioCoverage")))
            return Fail(TEXT("Ground accent position witness needs exact private admitted coverage"));
        unsigned Count=0;
        for(const auto& Item:Out.SeatedItems)if(GroundAccent(Item.Kind))
        {
            FSeatProof Actual;
            if(!ReadNearestSeat(Out,*TerrainSurface,Item.InitialHeelWorld,Item.Kind,Actual,2.)||
               Actual.Id!=Item.Id||Actual.Variant!=Item.Variant||!Actual.NativeInstance||
               !Actual.SurfaceReadback||!Actual.Seated||Actual.MeshQueryCollision||Actual.ProxyQueryCollision||
               Actual.RootedContact!=GroundAccentLiving(Item.Kind)||Actual.WPOEnabled!=GroundAccentLiving(Item.Kind))
                return Fail(TEXT("Ground accent exact native instance/seat readback failed"));
            const FVector Local=Frame.InverseTransformPosition(Actual.TerrainWorld)*.01;
            if(Local.ContainsNaN()||FMath::FloorToInt(Local.X/TileM)!=Plan.X||FMath::FloorToInt(Local.Y/TileM)!=Plan.Y)
                return Fail(TEXT("Ground accent actual signed tile differs"));
            ++Count;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_ACCENT_POSITION tile=%d,%d role=%u variant=%u id=%016llx source=%s group_id=%u index=%d xy_m=%.5f,%.5f heel_cm=%.4f,%.4f,%.4f floor_cm=%.4f,%.4f,%.4f embed_cm=%.4f error_cm=%.4f rooted=%d wpo=%d query=0 native=1 optical_motion=0"),
                Plan.X,Plan.Y,unsigned(Actual.Kind),Actual.Variant,Actual.Id,*Actual.Source,Item.Component.IsValid()?Item.Component->GetUniqueID():0u,Item.StaticIndex,Local.X,Local.Y,
                Actual.ActualHeelWorld.X,Actual.ActualHeelWorld.Y,Actual.ActualHeelWorld.Z,Actual.TerrainWorld.X,Actual.TerrainWorld.Y,Actual.TerrainWorld.Z,
                Actual.BurialCm,Actual.SeatErrorCm,int32(Actual.RootedContact),int32(Actual.WPOEnabled));
        }
        if(Count!=unsigned(std::count_if(Plan.Items.begin(),Plan.Items.end(),[](const Placement& P){return GroundAccent(P.Kind);})))
            return Fail(TEXT("Ground accent actual position count mismatch"));
    }
#endif

    if(ShadeUnderstoryScope(FCommandLine::Get())||WildwoodStudio::HanamiPreview02Scope()||AreaCount){
        if(ActualShadeUnderstory!=Plan.ShadeUnderstoryAccepted||ActualShadeUnderstory>(AreaCount?ShadeCoverageCap:ShadeUnderstoryCap)||ActualShadeRoles!=Plan.ShadeUnderstoryRoles)return Fail(TEXT("Shade understory actual registered role totals differ"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHADE_UNDERSTORY_TILE tile=%d,%d requested=%u actual=%u fern=%u shrub=%u fringe=%u nettle=%u canopy_envelope_sum_m2=%.6f cap=%u optical_area_measured=0"),Plan.X,Plan.Y,Plan.ShadeUnderstoryRequested,ActualShadeUnderstory,ActualShadeRoles[0],ActualShadeRoles[1],ActualShadeRoles[2],ActualShadeRoles[3],Plan.ShadeUnderstoryEnvelopeM2,AreaCount?ShadeCoverageCap:ShadeUnderstoryCap);
    }
    if(SupplementalTravel){UE_LOG(LogTemp,Display,TEXT("STUDIO_TRAVEL_GRASS_SUBBUILD tile=%d,%d actual_instances=%u pose=%08x ids=%016llx max_seat_delta_cm=%.3f"),Plan.X,Plan.Y,Out.Instances,Out.PoseDigest,static_cast<unsigned long long>(Out.IdDigest),Out.MaxSeatDeltaCm);}
    else if(!AreaCount){UE_LOG(LogTemp,Display,TEXT("STUDIO_ART_TILE tile=%d,%d instances=%u assemblies=%u tree_collision=%u physical_scans=%u fallback_scan_collision=%u rooted=%u pose=%08x ids=%016llx max_seat_delta_cm=%.3f"),Plan.X,Plan.Y,Out.Instances,Plan.AcceptedAssemblies,Out.TreeColliders,Out.PhysicalScanInstances,Out.FallbackScanColliders,Out.RootedGroundInstances,Out.PoseDigest,static_cast<unsigned long long>(Out.IdDigest),Out.MaxSeatDeltaCm);}
    NativeSeatTiming.Report(Plan.X,Plan.Y,int32(Out.Instances),GFrameCounter);
    return true;
}
bool ReadNearestSeat(const FNativeTile& Tile,UPrimitiveComponent& Surface,const FVector& WorldProbe,Role Filter,FSeatProof& Out,double MaxDistanceCm)
{
    Out=FSeatProof{};
    if(!Surface.IsRegistered()||WorldProbe.ContainsNaN()||!FMath::IsFinite(MaxDistanceCm)||MaxDistanceCm<=0.)return false;
    double Best=MaxDistanceCm;
    for(const auto& Item:Tile.SeatedItems)
    {
        if(Filter!=Role::Count&&Filter!=Item.Kind)continue;
        // Cheap admission based on original native heel. The selected proof
        // itself uses current native transform, not cached procedural data.
        if(FVector::DistSquared2D(Item.InitialHeelWorld,WorldProbe)>FMath::Square(MaxDistanceCm+100.))continue;
        auto* Owner=Item.Component.Get();if(!Owner||!Owner->IsRegistered()||Owner->GetOwner()!=Surface.GetOwner())continue;
        FTransform Actual;FString Source;FBox StaticBounds(ForceInit);bool Query=false,RootedTag=false,WPO=false;
        if(auto* Skin=Cast<UInstancedSkinnedMeshComponent>(Owner))
        {
            if(!Item.SkinId.IsValid()||!Skin->GetInstanceTransform(Item.SkinId,Actual,true)||!Skin->GetSkinnedAsset())continue;
            Source=Skin->GetSkinnedAsset()->GetPathName();Query=Skin->IsQueryCollisionEnabled();WPO=Skin->bEvaluateWorldPositionOffset;RootedTag=Item.Kind==Role::BeachRose&&Skin->ComponentHasTag(TEXT("StudioNativeFloweringShrub"));
        }
        else if(auto* HISM=Cast<UHierarchicalInstancedStaticMeshComponent>(Owner))
        {
            if(Item.StaticIndex<0||!HISM->GetInstanceTransform(Item.StaticIndex,Actual,true)||!HISM->GetStaticMesh())continue;
            Source=HISM->GetStaticMesh()->GetPathName();StaticBounds=HISM->GetStaticMesh()->GetBoundingBox().TransformBy(Actual);Query=HISM->IsQueryCollisionEnabled();RootedTag=HISM->ComponentHasTag(TEXT("GroundContactRooted"));WPO=HISM->bEvaluateWorldPositionOffset;
        }
        else continue;
        if(Source!=ExactObjectPath(SourcePackage(Item.Kind,Item.Variant)))continue;
        const FVector Heel=Actual.TransformPosition(Item.SourceHeel);const double Distance=FVector::Dist2D(Heel,WorldProbe);
        if(Heel.ContainsNaN()||Distance>=Best)continue;
        FSeatProof Candidate;Candidate.Id=Item.Id;Candidate.AssemblyId=Item.AssemblyId;Candidate.Kind=Item.Kind;Candidate.Variant=Item.Variant;Candidate.Source=Source;
        Candidate.ActualStaticBounds=StaticBounds;Candidate.DistanceCm=Distance;Candidate.ActualHeelWorld=Heel;Candidate.NativeInstance=true;Candidate.MeshQueryCollision=Query;Candidate.RootedContact=RootedTag;Candidate.WPOEnabled=WPO;
        if(auto* Proxy=Item.PhysicalCollider.Get();Proxy&&Proxy->IsRegistered())Candidate.ProxyQueryCollision=Proxy->IsQueryCollisionEnabled();
        Candidate.BurialCm=Owner->GetComponentTransform().TransformVector(FVector(0,0,Item.EmbedCm)).Z;
        FHitResult Hit;
        Candidate.SurfaceReadback=Surface.LineTraceComponent(Hit,Heel+FVector(0,0,200.),Heel-FVector(0,0,200.),FCollisionQueryParams::DefaultQueryParam);
        if(Candidate.SurfaceReadback){Candidate.TerrainWorld=Hit.ImpactPoint;Candidate.SeatErrorCm=FMath::Abs(Heel.Z-Hit.ImpactPoint.Z+Candidate.BurialCm);Candidate.Seated=Candidate.SeatErrorCm<=1.;}
        Best=Distance;Out=MoveTemp(Candidate);
    }
    return Out.NativeInstance;
}
void LogNativeResidency(AActor& Owner,const FString& Stage)
{
    LogGrassBoundsWitness(Owner,Stage);
#if !UE_BUILD_SHIPPING
    if(!IsInGameThread()||Stage.IsEmpty()||!Owner.GetWorld()||!Owner.GetWorld()->IsGameWorld())return;
    struct FObserved
    {
        FString Source;
        const Nanite::FResources* Resource=nullptr;
        int32 Batches=0,Instances=0,RawBones=0,Poses=0,MissingProvider=0;
        TSet<uint32> Providers;
    };
    TArray<FObserved> Rows;
    TInlineComponentArray<UInstancedSkinnedMeshComponent*> Batches(&Owner);
    for(auto* Batch:Batches)
    {
        if(!IsValid(Batch)||!Batch->IsRegistered()||(!Batch->ComponentHasTag(TEXT("StudioNativeTree"))&&!Batch->ComponentHasTag(TEXT("StudioNativeFloweringShrub"))))continue;
        auto* Skin=Cast<USkeletalMesh>(Batch->GetSkinnedAsset());
        if(!Skin||Skin->IsCompiling())continue;
        const auto* Data=Skin->GetResourceForRendering();
        if(!Data||!Data->HasValidNaniteData())continue;
        const auto* Resource=Data->NaniteResourcesPtr.Get();
        if(!Resource)continue;
        const FString Source=Skin->GetPathName();
        auto* Match=Rows.FindByPredicate([&](const FObserved& R){return R.Resource==Resource;});
        if(!Match){FObserved New;New.Source=Source;New.Resource=Resource;Rows.Add(MoveTemp(New));Match=&Rows.Last();}
        ++Match->Batches;Match->Instances+=Batch->GetInstanceCount();
        Match->RawBones=Skin->GetRefSkeleton().GetRawBoneNum();
        if(auto* Provider=Batch->GetTransformProvider()){
            Match->Providers.Add(Provider->GetUniqueID());Match->Poses=int32(Provider->GetUniqueAnimationCount(Skin));
            if(!Provider->UsesSkeletonBatching()||!Provider->IsEnabled())++Match->MissingProvider;
        }else ++Match->MissingProvider;
    }
    Rows.Sort([](const FObserved& A,const FObserved& B){return A.Source<B.Source;});
    // Read actual registered component provider identities, not a synthetic
    // allocation estimate. Renderer capacity errors remain an independent gate.
    for(const auto& Row:Rows){
        const uint32 ProviderId=Row.Providers.Num()==1?*Row.Providers.CreateConstIterator():0u;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_BATCH stage=%s path=%s batches=%d instances=%d provider_count=%d provider_id=%u raw_bones=%d poses=%d missing=%d"),
            *Stage,*Row.Source,Row.Batches,Row.Instances,Row.Providers.Num(),ProviderId,Row.RawBones,Row.Poses,Row.MissingProvider);
    }
    const uint64 Requested=GFrameCounter;
    const auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("DynamicWind.Mode"));
    const int32 WindMode=Mode?Mode->GetInt():-1;
    // FResources belongs to the registered mesh render data. The game-thread
    // release path enqueues resource destruction after this command; no UObject
    // is dereferenced on the rendering thread, no asset is loaded by the probe.
    ENQUEUE_RENDER_COMMAND(StudioNativeNaniteReadback)(
        [Rows=MoveTemp(Rows),Stage,Requested,WindMode](FRHICommandListImmediate&)
        {
            const bool Ready=Nanite::GStreamingManager.IsInitialized()&&!Nanite::GStreamingManager.IsAsyncUpdateInProgress();
            UE_LOG(LogTemp,Display,TEXT("STUDIO_NANITE_RESIDENCY stage=%s game_frame=%llu render_frame=%u sources=%d manager_ready=%d quality=%.4f max_streaming_pages=%u max_root_pages=%u wind_mode=%d"),
                *Stage,Requested,GFrameNumberRenderThread,Rows.Num(),int32(Ready),
                Ready?Nanite::GStreamingManager.GetQualityScaleFactor():-1.f,
                Ready?Nanite::GStreamingManager.GetMaxStreamingPages():0u,Ready?Nanite::GStreamingManager.GetMaxRootPages():0u,WindMode);
            if(!Ready)return;
            for(const auto& Row:Rows)
            {
                const auto& R=*Row.Resource;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_NANITE_SOURCE stage=%s path=%s batches=%d instances=%d resource_id=%u root_pages=%u all_pages=%d resident_clusters=%u total_clusters=%u voxel_materials=%016llx"),
                    *Stage,*Row.Source,Row.Batches,Row.Instances,R.RuntimeResourceID,R.NumRootPages,R.PageStreamingStates.Num(),
                    R.NumResidentClusters,R.NumClusters,static_cast<unsigned long long>(R.VoxelMaterialsMask));
            }
        });
#endif
}
void RequestStudioVisualReadiness(AActor& Owner,const FVector& Eye,const FVector& Forward,
                                  TSharedRef<FStudioVisualReadiness,ESPMode::ThreadSafe> State)
{
    if(!IsInGameThread()||State->Pending.Exchange(true))return;
    const bool Attended=WildwoodStudio::HanamiAttendedPreviewEnabled(Owner.GetWorld());
    struct FObserved { const Nanite::FResources* Resource=nullptr; FString Path; int32 Batches=0,Instances=0; };
    TArray<FObserved> Sources;
    int32 RegisteredTrees=0,InRange=0,InView=0,Missing=0,Rendered=0;
    const FVector Aim=Forward.GetSafeNormal();
    const bool ValidEye=!Eye.ContainsNaN()&&!Aim.ContainsNaN()&&!Aim.IsNearlyZero();
    TInlineComponentArray<UInstancedSkinnedMeshComponent*> Batches(&Owner);
    for(auto* Batch:Batches){
        if(!IsValid(Batch)||!Batch->IsRegistered()||(!Batch->ComponentHasTag(TEXT("StudioNativeTree"))&&!Batch->ComponentHasTag(TEXT("StudioNativeFloweringShrub"))))continue;
        RegisteredTrees+=Batch->ComponentHasTag(TEXT("StudioNativeTree"))?1:0;
        const FVector Offset=Batch->Bounds.Origin-Eye;const double Distance=Offset.Size();
        if(Attended){
            const FBox Box=Batch->Bounds.GetBox();
            const double Radius=Batch->Bounds.SphereRadius;
            if(!ValidEye||Box.IsValid==0||!FMath::IsFinite(Radius)||Radius<=0.){++Missing;continue;}
            const double NearDistance=FMath::Sqrt(Box.ComputeSquaredDistanceToPoint(Eye));
            if(NearDistance>7200.)continue;
            ++InRange;
            // Conservative bounds, not only the tall/wide batch's center:
            // a crown crossing the near-facing plane is an actual candidate.
            if(NearDistance>800.&&FVector::DotProduct(Offset,Aim)+Radius<.05*FMath::Max(0.,Distance-Radius))continue;
        }else{
            if(Distance>7200.|| (Distance>800.&&FVector::DotProduct(Offset.GetSafeNormal(),Forward)<.05))continue;
            ++InRange;
        }
        ++InView;
        if(Batch->WasRecentlyRendered(.5f))++Rendered; // diagnostic only, not a visibility proof
        auto* Skin=Cast<USkeletalMesh>(Batch->GetSkinnedAsset());const auto* Data=Skin&&!Skin->IsCompiling()?Skin->GetResourceForRendering():nullptr;
        if(!Data||!Data->HasValidNaniteData()||!Data->NaniteResourcesPtr){++Missing;continue;}
        const auto* Resource=Data->NaniteResourcesPtr.Get();
        auto* Found=Sources.FindByPredicate([Resource](const FObserved& R){return R.Resource==Resource;});
        if(!Found){FObserved Row;Row.Resource=Resource;Row.Path=Skin->GetPathName();Sources.Add(MoveTemp(Row));Found=&Sources.Last();}
        ++Found->Batches;Found->Instances+=Batch->GetInstanceCount();
    }
    const uint64 Requested=GFrameCounter;
    const bool LogProbe=Attended&&(State->Completed.Load()%5==0);
    ENQUEUE_RENDER_COMMAND(StudioPlayerReadiness)([Sources=MoveTemp(Sources),State,Attended,LogProbe,Requested,Eye,Aim,RegisteredTrees,InRange,InView,Missing,Rendered](FRHICommandListImmediate&){
        int32 Count=0,Prefetched=0;TArray<uint32> ActualIds;
        const bool Initialized=Nanite::GStreamingManager.IsInitialized();
        const bool Async=Initialized&&Nanite::GStreamingManager.IsAsyncUpdateInProgress();
        const bool Safe=Initialized&&!Async&&(!Attended||Nanite::GStreamingManager.IsSafeForRendering());
        if(Safe)for(const auto& Row:Sources){
            const auto& R=*Row.Resource;
            // Original native threshold retained, no zero-source success.
            const uint32 Threshold=FMath::Min(R.NumClusters,FMath::Max(32u,R.NumRootPages*16u));
            const bool ResourceRegistered=R.RuntimeResourceID!=MAX_uint32;
            const bool Ready=R.NumClusters>0&&R.NumResidentClusters>=Threshold&&(!Attended||ResourceRegistered);
            if(Ready)++Count;
            if(ResourceRegistered)ActualIds.Add(R.RuntimeResourceID);
            bool RequestedPrefetch=false;
            if(Attended&&!Ready&&ResourceRegistered&&State->Completed.Load()>=2&&State->AttendedPrefetched.Num()<10&&!State->AttendedPrefetched.Contains(R.RuntimeResourceID)){
                // UE5.9 FStreamingManager::PrefetchResource requests only first
                // 16 non-root pages for at most 30 frames, no global CVar writes.
                // One request per registered native source in this curtain lease;
                // success still needs the actual cluster threshold readback.
                State->AttendedPrefetched.Add(R.RuntimeResourceID);
                Nanite::GStreamingManager.PrefetchResource(&R,30u);RequestedPrefetch=true;++Prefetched;
            }
            if(LogProbe||RequestedPrefetch)UE_LOG(LogTemp,Display,TEXT("STUDIO_CURTAIN_SOURCE frame=%llu source=%s batches=%d instances=%d id=%u registered=%d root_pages=%u clusters=%u resident_clusters=%u threshold=%u ready=%d prefetch_requested=%d"),
                static_cast<unsigned long long>(Requested),*Row.Path,Row.Batches,Row.Instances,R.RuntimeResourceID,int32(ResourceRegistered),R.NumRootPages,R.NumClusters,R.NumResidentClusters,Threshold,int32(Ready),int32(RequestedPrefetch));
        }
        if(Attended){
            ActualIds.Sort();
            const bool All=Safe&&Sources.Num()>0&&Missing==0&&Count==Sources.Num()&&ActualIds.Num()==Sources.Num();
            if(All){State->RenderReadyStreak=ActualIds==State->LastReadyResourceIds?State->RenderReadyStreak+1:1;State->LastReadyResourceIds=MoveTemp(ActualIds);}
            else {State->RenderReadyStreak=0;State->LastReadyResourceIds.Reset();}
            State->ConsecutiveReady.Store(State->RenderReadyStreak);
        }
        State->Sources.Store(Sources.Num());State->ReadySources.Store(Safe?Count:-1);State->InvalidCandidates.Store(Missing);
        if(LogProbe||Prefetched)UE_LOG(LogTemp,Display,TEXT("STUDIO_CURTAIN_PROBE game_frame=%llu render_frame=%u eye_cm=%.3f,%.3f,%.3f aim=%.6f,%.6f,%.6f registered_batches=%d near_batches=%d facing_batches=%d missing=%d recent_render=%d sources=%d native_ready=%d manager_initialized=%d manager_async=%d manager_safe=%d prefetch_new=%d prefetch_total=%d ready_streak=%d"),
            static_cast<unsigned long long>(Requested),GFrameNumberRenderThread,Eye.X,Eye.Y,Eye.Z,Aim.X,Aim.Y,Aim.Z,RegisteredTrees,InRange,InView,Missing,Rendered,Sources.Num(),Safe?Count:-1,int32(Initialized),int32(Async),int32(Safe),Prefetched,State->AttendedPrefetched.Num(),State->RenderReadyStreak);
        ++State->Completed;State->Pending.Store(false);
    });
}
FStudioWindModeLease::~FStudioWindModeLease(){End();}
bool FStudioWindModeLease::Begin(UWorld& World)
{
    if(!IsInGameThread()||!World.IsGameWorld()||World.GetNetMode()!=NM_Standalone)return false;
    auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("DynamicWind.Mode"));
    if(!Mode||Prior.IsSet())return false;
    Prior=Mode->GetInt();
    // Exact previous native Lantern spruce/aspen motion path. UE5.9 mode=0
    // is the authored stateless parametric branch animation, not actor sway.
    if(Mode->GetInt()!=0)Mode->SetWithCurrentPriority(0);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_MODE acquired previous=%d active=%d"),Prior.GetValue(),Mode->GetInt());
    if(Mode->GetInt()!=0){End();return false;}
    auto* Type=LoadClass<UTransformProviderData>(nullptr,TEXT("/Script/DynamicWind.DynamicWindData"));
    if(!Type){End();return false;}
    auto* Provider=NewObject<UTransformProviderData>(&World,Type,NAME_None,RF_Transient|RF_DuplicateTransient);
    if(!Provider||!Provider->IsEnabled()||!Provider->IsGpuOnly()||!Provider->UsesSkeletonBatching()){End();return false;}
    SharedProvider.Reset(Provider);OwnerWorld=&World;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_SHARED_PROVIDER begin provider_id=%u world=%s"),Provider->GetUniqueID(),*World.GetName());
    return true;
}
bool FStudioWindModeLease::AdmitAsset(USkeletalMesh& Mesh,FString& Error)
{
    static_assert(WildwoodStudio::WindBudget::PackedOffsetMax==SKINNING_BUFFER_TRANSFORM_OFFSET_MAX);
    auto* Provider=Cast<UTransformProviderData>(SharedProvider.Get());
    if(!IsInGameThread()||!OwnerWorld.IsValid()||!Provider||!Provider->UsesSkeletonBatching()||!Provider->IsEnabled()||Assets.Contains(Mesh.GetUniqueID()))
    {Error=TEXT("Invalid or duplicate shared native wind asset admission");return false;}
    // Match actual plugin render-proxy admission: exact wind metadata and
    // a skeleton are required; a still compiling metadata object would silently
    // choose a ref-pose renderer even with an otherwise valid mesh pointer.
    const auto* WindData=Mesh.GetAssetUserData<UDynamicWindSkeletalData>();
    if(!WindData||!Mesh.GetSkeleton()){Error=FString::Printf(TEXT("Studio wind metadata missing: %s"),*Mesh.GetPathName());return false;}
#if WITH_EDITOR
    if(WindData->IsCompiling()){Error=FString::Printf(TEXT("Studio wind metadata still compiling: %s"),*Mesh.GetPathName());return false;}
#endif
    const int32 Bones=Mesh.GetRefSkeleton().GetRawBoneNum();const uint32 Poses=Provider->GetUniqueAnimationCount(&Mesh);
    if(Bones<=0||!Budget.Add(uint32(Bones),Poses)){
        Error=FString::Printf(TEXT("Studio wind asset exceeds shared transform admission: %s bones=%d poses=%u"),*Mesh.GetPathName(),Bones,Poses);return false;}
    Assets.Add(Mesh.GetUniqueID(),TStrongObjectPtr<UObject>(&Mesh));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_ADMISSION path=%s asset_id=%u provider_id=%u raw_bones=%d poses=%u transforms=%llu total_transforms=%llu total_hierarchy=%llu total_object_space=%llu limit=%llu sources=%u metadata_bones=%d"),
        *Mesh.GetPathName(),Mesh.GetUniqueID(),Provider->GetUniqueID(),Bones,Poses,static_cast<unsigned long long>(2ull*uint32(Bones)*Poses),
        static_cast<unsigned long long>(Budget.Transforms),static_cast<unsigned long long>(Budget.Hierarchy),static_cast<unsigned long long>(Budget.ObjectSpace),
        static_cast<unsigned long long>(WildwoodStudio::WindBudget::StudioLimit),Budget.Sources,WindData->MeshBoneData.Num());
    return true;
}
UTransformProviderData* FStudioWindModeLease::ProviderFor(UWorld& World,const USkeletalMesh& Mesh) const
{
    // The old scopes were mutually exclusive. The mapped Oak-margin trial
    // admits the same actual Oak asset in addition to the real cherry source.
    int32 Expected=8+(OakCohortCommandScope()?1:0)+(HanamiYoshinoCommandScope()?1:0)+(HanamiIndyAdultRequested()?1:0);
    if(HanamiBeachRoseScope()){
#if STUDIO_BEACH_ROSE_PIN
        for(bool Approved:BeachRosePrivate::Approved)Expected+=Approved?1:0;
#else
        return nullptr;
#endif
    }
    int32 BCSources=0;
    if(HanamiBCScope()){
#if STUDIO_YOSHINO_BC_PIN
        // AdmitYoshinoBC requires both exact private B/C forms, even when
        // the currently resident tile contains only A or no cherries.
        BCSources=2;
#else
        return nullptr;
#endif
    }
    const int32 YoungSources=YoungGrowthNative::AssetCount(),BrackenSources=BrackenNearNative::AssetCount();
    const int32 TotalExpected=Expected+YoungSources+BrackenSources+BCSources;
    if(!IsInGameThread()||OwnerWorld.Get()!=&World||!Prior.IsSet())return nullptr;
    if(Assets.Num()!=TotalExpected){
        UE_LOG(LogTemp,Error,TEXT("STUDIO_WIND_PROVIDER_ROSTER_FAIL source=%s actual_sources=%d expected_sources=%d base_sources=%d young_sources=%d bracken_sources=%d bc_sources=%d"),*Mesh.GetPathName(),Assets.Num(),TotalExpected,Expected,YoungSources,BrackenSources,BCSources);
        return nullptr;
    }
    const auto* Exact=Assets.Find(Mesh.GetUniqueID());auto* Provider=Cast<UTransformProviderData>(SharedProvider.Get());
    const auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("DynamicWind.Mode"));
    if(!Exact||Exact->Get()!=&Mesh||!Provider||!Mode||Mode->GetInt()!=0||!Provider->UsesSkeletonBatching()||!Provider->IsEnabled()||
        Provider->GetUniqueAnimationCount(&Mesh)!=WildwoodStudio::WindBudget::CardinalPoses)return nullptr;
    return Provider;
}
bool FStudioWindModeLease::ApplyLeafTint(UWorld& World,const USkeletalMesh& Mesh,UInstancedSkinnedMeshComponent& Batch,FString& Error)
{
    using namespace WildwoodStudio::LeafTint;
    const EEndpoint Choice=Selection();if(Choice==EEndpoint::Absent)return true;
    if(Choice==EEndpoint::Invalid||!IsInGameThread()||OwnerWorld.Get()!=&World||!World.IsGameWorld()||World.GetNetMode()!=NM_Standalone){Error=TEXT("Invalid private Studio leaf tint diagnostic");return false;}
    int32 Leaves=0;
    for(int32 SlotIndex=0;SlotIndex<Mesh.GetMaterials().Num();++SlotIndex){
        UMaterialInterface* Source=Mesh.GetMaterials()[SlotIndex].MaterialInterface;
        if(!Source){Error=TEXT("Missing actual source tree material");return false;}
        const int32 SpeciesId=Species(Source->GetPathName());if(!SpeciesId)continue;
        ++Leaves;
        // FLinearColor default construction leaves components uninitialized.
        // An unsuccessful native getter still fails below; the initialized
        // sentinel cannot equal any of the authenticated source colors.
        FLinearColor Tint(ForceInit),Controls(ForceInit);
        if(!Source->GetMaterial()||Source->GetMaterial()->GetPathName()!=MasterMaterial||Source->GetNaniteOverride()!=nullptr||Batch.GetMaterial(SlotIndex)!=Source||
            !Source->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColor Tint")),Tint)||!Tint.Equals(Authored(SpeciesId),.00001f)||
            !Source->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColor Controls")),Controls)||!Controls.Equals(FLinearColor(1,1,1,0),.00001f)){
            Error=TEXT("Actual authored leaf material/tint differs from audited native source");return false;}
        if(!Neutral(Choice,SpeciesId))continue; // Both control and other species remain exact source material.
        auto* Held=LeafTintMaterials.Find(SpeciesId);UMaterialInstanceDynamic* MID=Held?Cast<UMaterialInstanceDynamic>(Held->Get()):nullptr;
        if(!MID){
            MID=UMaterialInstanceDynamic::Create(Source,&World);if(!MID){Error=TEXT("Private shared leaf MID creation failed");return false;}
            MID->SetVectorParameterValue(TEXT("BaseColor Tint"),EndpointTint(Tint,true));
            LeafTintMaterials.Add(SpeciesId,TStrongObjectPtr<UObject>(MID));
        }
        FLinearColor Actual(ForceInit),ActualControls(ForceInit);
        if(MID->Parent!=Source||MID->GetNaniteOverride()!=nullptr||MID->GetBlendMode()!=Source->GetBlendMode()||MID->IsTwoSided()!=Source->IsTwoSided()||MID->GetShadingModels()!=Source->GetShadingModels()||!MID->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColor Tint")),Actual)||!Actual.Equals(EndpointTint(Tint,true),.00001f)||
            !MID->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColor Controls")),ActualControls)||!ActualControls.Equals(Controls,.00001f)){
            Error=TEXT("Actual shared leaf MID provenance/value mismatch");return false;}
        Batch.SetMaterial(SlotIndex,MID);if(Batch.GetMaterial(SlotIndex)!=MID){Error=TEXT("Actual registered leaf slot binding refused");return false;}
    }
    if(Leaves!=1){Error=TEXT("Expected exactly one authenticated leaf slot per actual skeletal tree");return false;}
    return true;
}
bool FStudioWindModeLease::RetainValidatedStaticScan(UStaticMesh& Mesh,Role Kind,unsigned VariantIndex,FString& Error)
{
    const uint32 ScanKey=MeasuredScanLeaseKey(Kind,VariantIndex);
    if(!IsInGameThread()||!OwnerWorld.IsValid()||!Prior.IsSet()||!RetainMeasuredScanForRichFixture(Kind,VariantIndex)||
       ValidatedStaticScans.Num()>=MeasuredScanLeaseCap||ValidatedStaticScans.Contains(ScanKey)||
       Mesh.IsCompiling()||!Mesh.HasValidRenderData(true)||Mesh.GetPathName()!=ExactObjectPath(SourcePackage(Kind,VariantIndex)))
    {Error=TEXT("Studio exact measured static scan lease rejected");return false;}
    ValidatedStaticScans.Add(ScanKey,TStrongObjectPtr<UObject>(&Mesh));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SCAN_LEASE retain role=%u variant=%u source=%s object_id=%u count=%d cap=%d actual_ready=1 bounded_world=1"),
        unsigned(Kind),VariantIndex,*Mesh.GetPathName(),Mesh.GetUniqueID(),ValidatedStaticScans.Num(),MeasuredScanLeaseCap);
    return true;
}
UStaticMesh* FStudioWindModeLease::FindValidatedStaticScan(UWorld& World,Role Kind,unsigned VariantIndex)const
{
    if(!IsInGameThread()||OwnerWorld.Get()!=&World||!Prior.IsSet()||!RetainMeasuredScanForRichFixture(Kind,VariantIndex))return nullptr;
    const auto* Retained=ValidatedStaticScans.Find(MeasuredScanLeaseKey(Kind,VariantIndex));
    auto* Mesh=Retained?Cast<UStaticMesh>(Retained->Get()):nullptr;
    return Mesh&&Mesh->GetPathName()==ExactObjectPath(SourcePackage(Kind,VariantIndex))&&!Mesh->IsCompiling()&&Mesh->HasValidRenderData(true)?Mesh:nullptr;
}
void FStudioWindModeLease::End()
{
    if(!Prior.IsSet())return;
    if(!IsInGameThread()){ensureMsgf(false,TEXT("Studio wind mode lease must end on game thread"));return;}
    auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("DynamicWind.Mode"));
    const int32 Before=Mode?Mode->GetInt():-1;
    if(Mode&&Before==0&&Prior.GetValue()!=0)Mode->SetWithCurrentPriority(Prior.GetValue());
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_MODE released prior=%d before=%d active=%d outside_change=%d"),
        Prior.GetValue(),Before,Mode?Mode->GetInt():-1,int32(Before!=0));
    // EndStudio retired every tile before dropping the shared provider and
    // exact asset references; no active primitive loses its provider owner.
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_SHARED_PROVIDER end provider_id=%u sources=%u transforms=%llu"),SharedProvider.Get()?SharedProvider.Get()->GetUniqueID():0u,Budget.Sources,static_cast<unsigned long long>(Budget.Transforms));
    if(!ValidatedStaticScans.IsEmpty()){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SCAN_LEASE release count=%d cap=%d world_scoped=1"),ValidatedStaticScans.Num(),MeasuredScanLeaseCap);
        ValidatedStaticScans.Empty();
    }
    LeafTintMaterials.Empty();Assets.Empty();SharedProvider.Reset();OwnerWorld.Reset();Budget={};Prior.Reset();
}
void SetStudioWind(UWorld& World,const FVector2D& WindMps)
{
    // Real DynamicWind skeletal provider and real derived ground MPC; neither
    // set actor rotation nor implement a whole-tree wind wobble.
    Verdant::Lantern::ApplyWind(&World,WindMps,4.);
    if(auto* MPC=Resolve<UMaterialParameterCollection>(TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind")))
        if(auto* Live=World.GetParameterCollectionInstance(MPC))Live->SetVectorParameterValue(TEXT("WindVelocity"),FLinearColor(WindMps.X,WindMps.Y,0.f,0.f));
}
}

bool WildwoodStudio::HanamiOuterCanopyNative::Measure(const ForestArt::TilePlan& Plan,HanamiOuterCanopyStock::Candidate& Out)
{
    using namespace ForestArt;
    Out={};Out.Tile={Plan.X,Plan.Y};Out.Stock.Tiles=1;
    if(!IsInGameThread()||!Requested()||Plan.Truncated)return false;
    TSet<uint64> Unique;
    for(const auto& P:Plan.Items){
        if(!FarLayer(P))continue;
        if(!P.Id||Unique.Contains(P.Id))return false;Unique.Add(P.Id);Out.CanonicalDigest=Mix(Out.CanonicalDigest^P.Id);
        const FString Path=ExactObjectPath(SourcePackage(P.Kind,P.Variant));if(Path.IsEmpty())return false;
        const bool Skin=P.Kind==Role::BeachRose||Mature(P.Kind)||(Young(P.Kind)&&!StaticYoung(P.Kind));
        uint64 Fallback=0,Source=0;
        if(Skin){
            const auto* Mesh=FindObject<USkeletalMesh>(nullptr,*Path);if(!Mesh||Mesh->IsCompiling()||Mesh->GetPathName()!=Path)return false;
            if(!ReadOuterSkinGeometry(*Mesh,Fallback,Source))return false;
        }else{
            const auto* Mesh=FindObject<UStaticMesh>(nullptr,*Path);if(!Mesh||Mesh->IsCompiling()||Mesh->GetPathName()!=Path||!Mesh->HasValidRenderData(true))return false;
            const auto* Data=Mesh->GetRenderData();if(!Data||Data->LODResources.IsEmpty())return false;
            for(int32 L=0;L<Data->LODResources.Num();++L){const int32 Tri=Mesh->GetNumTriangles(L);if(Tri<=0)return false;Fallback=FMath::Max(Fallback,uint64(Tri));}
            // Actual Nanite input when present; conventional source LOD
            // bound otherwise. Native streaming/per-frame cost stays separate.
            if(Data->HasValidNaniteData()){
                if(!Data->NaniteResourcesPtr||!Data->NaniteResourcesPtr->NumInputTriangles)return false;
                Source=Data->NaniteResourcesPtr->NumInputTriangles;
            }else Source=Fallback;
        }
        ++Out.Stock.Instances;Out.Stock.Mature+=Mature(P.Kind);Out.Stock.FallbackTriangles+=Fallback;Out.Stock.SourceTriangles+=Source;
    }
    Out.CompletePlan=true;Out.ExactNativeSources=true;Out.MeasuredFallback=true;return true;
}


// Read-only geometry study on the exact registered mature source batches at
// the existing Bank witness. No asset load or mutation, no secondary tree.
bool WildwoodStudio::HanamiOuterCanopyNative::AuditFallbackSources(const TMap<FIntPoint,TUniquePtr<ForestArt::FNativeTile>>& Tiles)
{
    using namespace ForestArt;
    namespace L=WildwoodStudio::HanamiOuterCanopyLOD;
    if(!LODStudyRequested()||!IsInGameThread())return false;
    TMap<FString,const UInstancedSkinnedMeshComponent*> Sources;unsigned ActualInstances=0;
    for(const auto& Pair:Tiles){if(!Pair.Value)continue;
        for(const auto& Item:Pair.Value->SeatedItems){if(!Mature(Item.Kind))continue;
            const auto* B=Cast<UInstancedSkinnedMeshComponent>(Item.Component.Get());const auto* M=B?Cast<USkeletalMesh>(B->GetSkinnedAsset()):nullptr;
            if(!B||!B->IsRegistered()||!M||!Item.SkinId.IsValid()||M->IsCompiling()||!B->GetTransformProvider())return false;
            FTransform Actual;if(!B->GetInstanceTransform(Item.SkinId,Actual,true)||Actual.ContainsNaN())return false;
            ++ActualInstances;Sources.FindOrAdd(M->GetPathName(),B);
        }
    }
    TArray<FString> Names;Sources.GetKeys(Names);Names.Sort();unsigned Rows=0,Candidates=0;
    for(const auto& Path:Names){const auto* B=Sources.FindChecked(Path);const auto* M=Cast<USkeletalMesh>(B->GetSkinnedAsset());
        const auto* Data=M->GetResourceForRendering();uint64 Fallback=0,Input=0;
        if(!Data||!ReadOuterSkinGeometry(*M,Fallback,Input))return false;
        const FBox SourceBox=M->GetBounds().GetBox();if(!SourceBox.IsValid)return false;
        const FVector S=SourceBox.GetSize();
        for(int32 Index=0;Index<Data->LODRenderData.Num();++Index){const auto& D=Data->LODRenderData[Index];const auto* Info=M->GetLODInfo(Index);if(!Info)return false;
            L::LOD R;R.Index=unsigned(Index);R.Triangles=unsigned(D.GetTotalFaces());R.Vertices=D.GetNumVertices();R.SourceSlots=unsigned(M->GetMaterials().Num());R.SourceSpan={S.X,S.Y,S.Z};
            TSet<int32> Slots;uint64 FaceSum=0;bool Valid=true;
            for(int32 Section=0;Section<D.RenderSections.Num();++Section){const auto& Sec=D.RenderSections[Section];if(Sec.bDisabled||!Sec.NumTriangles)continue;
                int32 Slot=Sec.MaterialIndex;if(Index>0&&Info->LODMaterialMap.IsValidIndex(Section)&&M->IsValidMaterialIndex(Info->LODMaterialMap[Section]))Slot=Info->LODMaterialMap[Section];
                if(!M->IsValidMaterialIndex(Slot)||!B->GetMaterial(Slot)){Valid=false;continue;}
                Slots.Add(Slot);FaceSum+=Sec.NumTriangles;
            }
            R.CoveredSlots=unsigned(Slots.Num());R.ExactSections=Valid&&FaceSum==R.Triangles;
            const auto& Positions=D.StaticVertexBuffers.PositionVertexBuffer;FBox Box(ForceInit);
            R.CPUPositions=Positions.GetAllowCPUAccess()&&Positions.GetVertexData()!=nullptr&&Positions.GetNumVertices()==R.Vertices;
            if(R.CPUPositions){for(uint32 I=0;I<Positions.GetNumVertices();++I){const FVector V(Positions.VertexPosition(I));if(V.ContainsNaN()){R.CPUPositions=false;break;}Box+=V;}
                if(!Box.IsValid)R.CPUPositions=false;else{const auto F=Box.GetSize();R.FallbackSpan={F.X,F.Y,F.Z};}}
            const bool Candidate=L::GeometryCandidate(R);++Rows;Candidates+=unsigned(Candidate);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OUTER_LOD_SOURCE package=%s lod=%u native_input=%llu lod_faces=%u lod_vertices=%u source_slots=%u covered_slots=%u source_span_cm=%.3f,%.3f,%.3f fallback_span_cm=%.3f,%.3f,%.3f cpu_positions=%d exact_sections=%d geometry_candidate=%d actual_provider=1 actual_nanite=%d forced_lod=%d classic_render=NOT_RUN ray_motion=NOT_RUN optical=0"),*Path,R.Index,Input,R.Triangles,R.Vertices,R.SourceSlots,R.CoveredSlots,R.SourceSpan[0],R.SourceSpan[1],R.SourceSpan[2],R.FallbackSpan[0],R.FallbackSpan[1],R.FallbackSpan[2],int32(R.CPUPositions),int32(R.ExactSections),int32(Candidate),int32(B->ShouldNaniteSkin()),B->GetForcedLOD());
        }
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OUTER_LOD_AUDIT unique_source_packages=%d actual_mature_instances=%u lod_rows=%u geometry_candidates=%u native_classic=0 native_ray=0 tier_change=0 existing_budget=1 release=0"),Names.Num(),ActualInstances,Rows,Candidates);
    return Rows>0&&ActualInstances>0;
}
