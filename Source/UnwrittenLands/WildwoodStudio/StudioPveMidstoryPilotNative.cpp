#include "StudioPveMidstoryPilotNative.h"
#include "StudioRoute.h"
#include "PveMidstoryPilot.h"
#include "Misc/SecureHash.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/NaniteResources.h"
#include "DynamicWindSkeletalData.h"
#include "Materials/MaterialInterface.h"
#if WITH_EDITOR && __has_include("StudioPveMidstoryPilotPrivate.h")
#include "StudioPveMidstoryPilotPrivate.h"
#define STUDIO_PVE_PILOT_PIN 1
#else
#define STUDIO_PVE_PILOT_PIN 0
#endif
namespace WildwoodStudio::PveMidstoryPilot
{
#if STUDIO_PVE_PILOT_PIN
namespace {
constexpr TCHAR Source[]=TEXT("/ProceduralVegetationEditor/SampleAssets/StarterContent/DeciduousTree_01/PVE_Deciduous_Tree_01.PVE_Deciduous_Tree_01");
bool Match(const FString& File,const TCHAR* Expected)
{
    TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.IsEmpty())return false;
    uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
}
bool Scope(UWorld& World,FString& Dir)
{
    const TCHAR* Args=FCommandLine::Get();
    if(!IsInGameThread()||!Visiting(&World)||LocalPreviewRequested()||!FApp::IsUnattended())return false;
    for(const TCHAR* F:{TEXT("StudioPveMidstoryPilot"),TEXT("WildwoodStudioCoverage"),TEXT("StudioSeatWitness"),TEXT("SaveToUserDir"),TEXT("WaymarkTest"),TEXT("RenderOffscreen"),TEXT("WayfinderReview")})if(!FParse::Param(Args,F))return false;
    for(const TCHAR* F:{TEXT("StudioPvePilotPopulation"),TEXT("StudioWoodOcclusionTrial"),TEXT("StudioLeafTintWitness"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioShrub03OpticalWitness"),TEXT("StudioBermudaOpticalWitness"),TEXT("StudioBermudaNearTrial"),TEXT("StudioGroundArtTrial"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioControlledGustStrong"),TEXT("StudioControlledGustFront")})if(FParse::Param(Args,F))return false;
    if(!FParse::Value(Args,TEXT("UserDir="),Dir))return false;FPaths::NormalizeDirectoryName(Dir);
    return FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-PvePilot-"));
}
}
#endif
USkeletalMesh* ResolveReviewedReadySource(UWorld& World,uint64 StableId,FString& Error)
{
#if STUDIO_PVE_PILOT_PIN
    FString Dir;
    // Private header must be generated only after exact actual closure, native
    // geometry, existing slot fit and separate reviewed receipt. There is no
    // checked-in generated pin and no fallback path.
    if(!Scope(World,Dir)||!PvePilotPrivate::ApprovedOnePhysicalSlot||PvePilotPrivate::SlotId==0||uint64(PvePilotPrivate::SlotId)!=StableId||
       UE_ARRAY_COUNT(PvePilotPrivate::Packages)!=70||UE_ARRAY_COUNT(PvePilotPrivate::PackageSHA1)!=70||
       !Match(Dir/TEXT("StudioPvePilotReceipt.json"),PvePilotPrivate::ReceiptSHA1)){Error=TEXT("No reviewed one-slot private PVE pilot authority");return nullptr;}
    TSet<FString> Seen;
    for(int32 I=0;I<70;++I)
    {
        const FString Package=PvePilotPrivate::Packages[I];
        if((!Package.StartsWith(TEXT("/Engine/"))&&!Package.StartsWith(TEXT("/ProceduralVegetationEditor/")))||Seen.Contains(Package)||
           !FPackageName::DoesPackageExist(Package)||!Match(FPackageName::LongPackageNameToFilename(Package,FPackageName::GetAssetPackageExtension()),PvePilotPrivate::PackageSHA1[I]))
        {Error=TEXT("Exact installed PVE source dependency seal differs");return nullptr;}
        Seen.Add(Package);
    }
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,Source);
    if(!Mesh||Mesh->GetPathName()!=Source||Mesh->IsCompiling()||!Mesh->HasCachedNaniteAssemblyReferences()||Mesh->HasAnyDependenciesCompiling()||!Mesh->GetSkeleton())
    {Error=TEXT("Actual installed PVE assembly not ready; no runtime-derived bake or source mutation");return nullptr;}
    const auto* Data=Mesh->GetResourceForRendering();const auto* Meta=Mesh->GetAssetUserData<UDynamicWindSkeletalData>();
    if(!Data||!Data->HasValidNaniteData()||!Data->NaniteResourcesPtr||!Meta||Meta->GetOuter()!=Mesh||Meta->IsCompiling()||!Meta->bIsEnabled||
       Meta->SimulationGroups.Num()!=3||Meta->MeshBoneData.Num()!=int32(RawBones)||Mesh->GetRefSkeleton().GetRawBoneNum()!=int32(RawBones))
    {Error=TEXT("Exact native skeletal wind metadata/assembly not ready");return nullptr;}
    int32 Trunks=0;for(const auto& G:Meta->SimulationGroups)Trunks+=G.bIsTrunkGroup?1:0;
    const auto& Assembly=Data->NaniteResourcesPtr->MeshBounds;
    const FBox Box=Mesh->GetBounds().GetBox();const FVector D=Box.GetSize();
    const FBox NativeAssembly(FVector(Assembly.Origin)-FVector(Assembly.BoxExtent),FVector(Assembly.Origin)+FVector(Assembly.BoxExtent));
    if(Trunks!=1||!Box.IsValid||!Box.Min.Equals(NativeAssembly.Min,.01)||!Box.Max.Equals(NativeAssembly.Max,.01)||
       !Near(D.X*.01,NativeWidthM,.002)||!Near(D.Y*.01,NativeDepthM,.002)||!Near(D.Z*.01,NativeHeightM,.002)||!Near(Box.Min.Z*.01,NativeRootOffsetM,.0001))
    {Error=TEXT("Actual PVE bounds/source trunk-group mismatch");return nullptr;}
    const auto& Mats=Mesh->GetMaterials();
    if(Mats.Num()!=2||!Mats[0].MaterialInterface||!Mats[1].MaterialInterface||
       Mats[0].MaterialInterface->GetPathName()!=TEXT("/ProceduralVegetationEditor/SampleAssets/StarterContent/DeciduousTree_01/Materials/MI_PVE_Tree_01_Bark.MI_PVE_Tree_01_Bark")||
       Mats[1].MaterialInterface->GetPathName()!=TEXT("/ProceduralVegetationEditor/SampleAssets/StarterContent/DeciduousTree_01/Materials/MI_LeafTree_01_Foliage.MI_LeafTree_01_Foliage"))
    {Error=TEXT("Exact original PVE material graph identity mismatch");return nullptr;}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_PVE_PILOT_SOURCE source=%s bones=%u groups=3 root_offset_cm=%.6f width_cm=%.6f depth_cm=%.6f height_cm=%.6f dependencies=70 slot=%016llx actual_ready=1 release=0"),Source,RawBones,Box.Min.Z,D.X,D.Y,D.Z,uint64(PvePilotPrivate::SlotId));
    return Mesh;
#else
    (void)World;(void)StableId;Error=TEXT("No private PVE pilot admission; ordinary forest unchanged");return nullptr;
#endif
}
}
