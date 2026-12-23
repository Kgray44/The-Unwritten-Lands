#include "LanternPivotAuditCommandlet.h"
#include "Modules/ModuleManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Animation/Skeleton.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "ImageCore.h"
#include "DynamicWindImportData.h"
#include "DynamicWindSkeletalData.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, LanternPivotAudit)

namespace
{
constexpr TCHAR SimplePath[]=TEXT("/Game/BlackAlder/Geometry/SimpleWind/SM_BlackAlder_Forest_04.SM_BlackAlder_Forest_04");
constexpr TCHAR PivotPath[]=TEXT("/Game/BlackAlder/Geometry/PivotPainter/SM_BlackAlder_Forest_04_PP.SM_BlackAlder_Forest_04_PP");
constexpr TCHAR PositionPath[]=TEXT("/Game/BlackAlder/Textures/PivotPainter/Forest/T_BlackAlder_Forest_04_PivotPos.T_BlackAlder_Forest_04_PivotPos");
constexpr TCHAR DirectionPath[]=TEXT("/Game/BlackAlder/Textures/PivotPainter/Forest/T_BlackAlder_Forest_04_XVector.T_BlackAlder_Forest_04_XVector");
constexpr TCHAR MaterialPath[]=TEXT("/Game/BlackAlder/Materials/PivotPainter/Forest/Forest_04/MAI_BlackAlder_Forest_04.MAI_BlackAlder_Forest_04");
constexpr TCHAR ReferenceWindPath[]=TEXT("/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_A.Tree_European_Aspen_01_A");

bool CloneExact(const UStaticMesh& Mesh,FMeshDescription& Out,FString& Kind)
{
    if (Mesh.CloneHiResMeshDescription(Out)) { Kind=TEXT("HiRes");return true; }
    Kind=TEXT("LOD0");return Mesh.CloneMeshDescription(0,Out);
}

bool SameTriangles(FMeshDescription& A,FMeshDescription& B)
{
    if(A.Vertices().Num()!=B.Vertices().Num() || A.Triangles().Num()!=B.Triangles().Num() ||
       A.VertexInstances().Num()!=B.VertexInstances().Num()) return false;
    FStaticMeshAttributes AA(A),BB(B);
    const auto P=AA.GetVertexPositions(),Q=BB.GetVertexPositions();
    // Exact ordered corner positions and polygon-group identity; never
    // substitute simplified triangles. IDs may have been compacted.
    TArray<FTriangleID> TA,TB;
    for(auto I:A.Triangles().GetElementIDs()) TA.Add(I);
    for(auto I:B.Triangles().GetElementIDs()) TB.Add(I);
    for(int32 I=0;I<TA.Num();++I)
    {
        const auto VA=A.GetTriangleVertices(TA[I]),VB=B.GetTriangleVertices(TB[I]);
        if(VA.Num()!=3 || VB.Num()!=3 || A.GetTrianglePolygonGroup(TA[I]).GetValue()!=B.GetTrianglePolygonGroup(TB[I]).GetValue())return false;
        for(int32 K=0;K<3;++K)if(P.Get(VA[K])!=Q.Get(VB[K]))return false;
    }
    return true;
}

bool DecodeParent(const FLinearColor& C,int32 Pivot,int32& Parent)
{
    if(!FMath::IsFinite(C.A)||!FMath::IsFinite(C.R)||!FMath::IsFinite(C.G)||!FMath::IsFinite(C.B))return false;
    uint32 FloatBits=0; FMemory::Memcpy(&FloatBits,&C.A,sizeof(FloatBits));
    const int32 Exponent=int32((FloatBits>>23)&0xff)-127+15;
    if(Exponent<0||Exponent>30)return false;
    const uint32 Bits=((FloatBits>>16)&0x8000)|(uint32(Exponent)<<10)|((FloatBits>>13)&0x3ff);
    if(Bits<1024)return false;
    const int32 SourceParent=int32(Bits-1024);
    Parent=SourceParent==Pivot?0:SourceParent;
    return true;
}

struct FUVProof { int32 UV=-1,Pivots=0,Trunk=0,Branch=0,Leaves=0,MaxInfluence=0,Outside=0;uint64 Corners=0,Centered=0;FString Reason; };

FUVProof AuditUV(FMeshDescription& Mesh,const FImage& Image,int32 UVIndex)
{
    FUVProof Out;Out.UV=UVIndex;
    FStaticMeshAttributes Attributes(Mesh);const auto UVs=Attributes.GetVertexInstanceUVs();
    auto Fail=[&](const TCHAR* Why){Out.Reason=Why;return Out;};
    if(UVIndex<0||UVIndex>=UVs.GetNumChannels()||Image.SizeX<=0||Image.SizeY<=0)return Fail(TEXT("channel_or_source_image"));
    TMap<FVector2f,int32> UVToPivot; TSet<int32> Used;
    auto Pixel=[&](FVector2f V)
    {
        if(V.X<0||V.X>=1||V.Y<0||V.Y>=1)return 0;
        return FMath::TruncToInt(V.X*Image.SizeX)+FMath::TruncToInt(V.Y*Image.SizeY)*Image.SizeX;
    };
    for(const FTriangleID T:Mesh.Triangles().GetElementIDs())
    {
        for(const FVertexInstanceID C:Mesh.GetTriangleVertexInstances(T))
        {
            const FVector2f V=UVs.Get(C,UVIndex);
            if(!FMath::IsFinite(V.X)||!FMath::IsFinite(V.Y))return Fail(TEXT("nonfinite_uv"));
            const int32 K=Pixel(V);Used.Add(K);UVToPivot.Add(V,K);
            if(V.X<0||V.X>=1||V.Y<0||V.Y>=1)++Out.Outside;
            else if(K!=0)
            {
                ++Out.Corners;
                const double X=double(V.X)*Image.SizeX,Y=double(V.Y)*Image.SizeY;
                if(FMath::Abs(X-FMath::FloorToDouble(X)-.5)<.06 && FMath::Abs(Y-FMath::FloorToDouble(Y)-.5)<.06)++Out.Centered;
            }
        }
    }
    Used.Add(0);Out.Pivots=Used.Num();
    // Ordinary UVs are not pivot texel-center addresses. Require strong
    // source evidence and exactly one admitted channel at caller.
    if(Out.Pivots<4||Out.Corners==0||100*Out.Centered<99*Out.Corners)return Fail(TEXT("not_unique_authored_texel_centers"));
    TMap<int32,int32> Parents;Parents.Add(0,INDEX_NONE);
    TSet<int32> HasChildren;
    for(int32 K:Used)
    {
        if(K==0)continue;
        int32 Parent;
        if(!DecodeParent(Image.GetOnePixelLinear(K%Image.SizeX,K/Image.SizeX),K,Parent) ||
           !Used.Contains(Parent))return Fail(TEXT("invalid_or_missing_parent"));
        Parents.Add(K,Parent);HasChildren.Add(Parent);
    }
    // UE converter sorts by numeric parent only. Ensure parent comes first,
    // even under arbitrary ties, and never enter a cyclic parent chain.
    for(int32 K:Used)
    {
        if(K==0)continue;
        const int32 P=Parents.FindChecked(K);
        if(P!=0 && Parents.FindChecked(P)>=P)return Fail(TEXT("converter_parent_sort_unsafe"));
        TSet<int32> Chain;int32 Current=K;
        while(Current!=INDEX_NONE)
        {
            if(Chain.Contains(Current)||!Parents.Contains(Current))return Fail(TEXT("parent_cycle"));
            Chain.Add(Current);Current=Parents.FindChecked(Current);
        }
        if(P==0)++Out.Trunk;
        else if(HasChildren.Contains(K))++Out.Branch;
        else ++Out.Leaves;
    }
    if(!Out.Trunk||!Out.Branch||!Out.Leaves)return Fail(TEXT("missing_branch_or_leaf_hierarchy"));
    for(const FVertexID V:Mesh.Vertices().GetElementIDs())
    {
        TSet<int32> Influences;
        for(const FVertexInstanceID Inst:Mesh.GetVertexVertexInstanceIDs(V))
        {
            const auto* K=UVToPivot.Find(UVs.Get(Inst,UVIndex));
            if(!K)return Fail(TEXT("unvisited_vertex_instance"));
            Influences.Add(*K);
        }
        Out.MaxInfluence=FMath::Max(Out.MaxInfluence,Influences.Num());
        if(Influences.IsEmpty()||Influences.Num()>3)return Fail(TEXT("converter_fixed_three_slot_capacity"));
    }
    return Out;
}

bool NativeConvert(UStaticMesh* Source,UTexture2D* Position,int32 UV,USkeletalMesh* Skeletal,USkeleton* Skeleton)
{
    FModuleManager::Get().LoadModule(TEXT("DynamicWindEditor"));
    UClass* Lib=FindObject<UClass>(nullptr,TEXT("/Script/DynamicWindEditor.DynamicWindBlueprintLibrary"));
    UFunction* Func=Lib?Lib->FindFunctionByName(TEXT("ConvertPivotPainterTreeToSkeletalMesh")):nullptr;
    if(!Func)return false;
    FStructOnScope Parameters(Func);uint8* Memory=Parameters.GetStructMemory();
    auto SetObject=[&](const TCHAR* Name,UObject* Value)
    {
        auto* P=FindFProperty<FObjectPropertyBase>(Func,FName(Name));
        if(!P)return false;
        P->SetObjectPropertyValue_InContainer(Memory,Value);return true;
    };
    auto* UVProperty=FindFProperty<FIntProperty>(Func,TEXT("TreePivotUVIndex"));
    auto* Return=FindFProperty<FBoolProperty>(Func,TEXT("ReturnValue"));
    if(!UVProperty||!Return||!SetObject(TEXT("TreeStaticMesh"),Source)||!SetObject(TEXT("TreePivotPosTexture"),Position)||
       !SetObject(TEXT("TargetSkeletalMesh"),Skeletal)||!SetObject(TEXT("TargetSkeleton"),Skeleton))return false;
    UVProperty->SetPropertyValue_InContainer(Memory,UV);
    Lib->GetDefaultObject()->ProcessEvent(Func,Memory);
    return Return->GetPropertyValue_InContainer(Memory);
}
}

int32 ULanternPivotAuditCommandlet::Main(const FString& Params)
{
    FString ReportPath;
    FString ProjectPath=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());FPaths::NormalizeDirectoryName(ProjectPath);
    if(!FParse::Value(*Params,TEXT("PivotReport="),ReportPath)||!ProjectPath.StartsWith(TEXT("D:/")))return 11;
    ReportPath=FPaths::ConvertRelativePathToFull(ReportPath);
    FString Saved=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());FPaths::NormalizeDirectoryName(Saved);
    FPaths::NormalizeFilename(ReportPath);
    if(!ReportPath.StartsWith(Saved+TEXT("/"))||FPaths::FileExists(ReportPath))return 12;
    auto* Simple=LoadObject<UStaticMesh>(nullptr,SimplePath);
    auto* Pivot=LoadObject<UStaticMesh>(nullptr,PivotPath);
    auto* Position=LoadObject<UTexture2D>(nullptr,PositionPath);
    auto* Direction=LoadObject<UTexture2D>(nullptr,DirectionPath);
    auto* SourceMaterial=LoadObject<UMaterialInterface>(nullptr,MaterialPath);
    if(!Simple||!Pivot||!Position||!Direction||!SourceMaterial||!Position->Source.IsValid()||!Direction->Source.IsValid()||Position->SRGB||Direction->SRGB)
    {
        UE_LOG(LogTemp,Error,TEXT("LANTERN_PP_SOURCE_REJECT simple=%d pivot=%d position=%d direction=%d material=%d source_image_position=%d source_image_direction=%d srgb_position=%d srgb_direction=%d"),
            Simple!=nullptr,Pivot!=nullptr,Position!=nullptr,Direction!=nullptr,SourceMaterial!=nullptr,Position&&Position->Source.IsValid(),Direction&&Direction->Source.IsValid(),Position&&Position->SRGB,Direction&&Direction->SRGB);
        return 13;
    }
    // Exact names come from the owner Forest04 MAI source material. Read
    // actual effective native values (not guessed UV2 or a shader imitation).
    bool Advanced=false;FGuid SwitchGuid;float GraphUV=-1.f;UTexture* GraphPosition=nullptr;UTexture* GraphDirection=nullptr;
    const bool HasAdvanced=SourceMaterial->GetStaticSwitchParameterValue(FHashedMaterialParameterInfo(TEXT("Advanced Wind")),Advanced,SwitchGuid);
    const bool HasUV=SourceMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("UVChannelIndex")),GraphUV);
    const bool HasPosition=SourceMaterial->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("Position and Index Texture")),GraphPosition);
    const bool HasDirection=SourceMaterial->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("X-Vector And X-Extent Texture")),GraphDirection);
    if(!HasAdvanced||!Advanced||!HasUV||!HasPosition||!HasDirection||GraphPosition!=Position||GraphDirection!=Direction||!FMath::IsFinite(GraphUV)||GraphUV<0.f||!FMath::IsNearlyEqual(GraphUV,float(FMath::RoundToInt(GraphUV))))
    {
        UE_LOG(LogTemp,Error,TEXT("LANTERN_PP_MATERIAL_REJECT wind_found=%d advanced=%d uv_found=%d uv=%.5f pos_found=%d pos=%s dir_found=%d dir=%s"),
            HasAdvanced,Advanced,HasUV,GraphUV,HasPosition,*GetPathNameSafe(GraphPosition),HasDirection,*GetPathNameSafe(GraphDirection));
        return 13;
    }
    IAssetRegistry& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
    Registry.SearchAllAssets(true);
    TArray<FName> Pending;
    for(const UObject* Obj:{static_cast<const UObject*>(Simple),static_cast<const UObject*>(Pivot),static_cast<const UObject*>(Position),static_cast<const UObject*>(Direction),static_cast<const UObject*>(SourceMaterial)})
        Pending.Add(Obj->GetOutermost()->GetFName());
    TSet<FName> Seen;
    while(!Pending.IsEmpty())
    {
        const FName Name=Pending.Pop();
        if(Seen.Contains(Name))continue;
        Seen.Add(Name);
        if(!FPackageName::DoesPackageExist(Name.ToString())) { UE_LOG(LogTemp,Error,TEXT("LANTERN_PP_MISSING source=%s"),*Name.ToString()); return 13; }
        TArray<FName> Dependencies;
        Registry.GetDependencies(Name,Dependencies,UE::AssetRegistry::EDependencyCategory::Package);
        for(const FName Dependency:Dependencies)
        {
            const FString Path=Dependency.ToString();
            if(Path.StartsWith(TEXT("/Script/")))continue;
            if(!FPackageName::DoesPackageExist(Path)) { UE_LOG(LogTemp,Error,TEXT("LANTERN_PP_MISSING parent=%s dependency=%s"),*Name.ToString(),*Path); return 13; }
            if(Path.StartsWith(TEXT("/Game/")))Pending.Add(Dependency);
        }
    }
    FMeshDescription A,B;FString KindA,KindB;
    if(!CloneExact(*Simple,A,KindA)||!CloneExact(*Pivot,B,KindB)||!SameTriangles(A,B))return 14;
    if(Simple->GetStaticMaterials().Num()!=Pivot->GetStaticMaterials().Num())return 15;
    for(int32 Slot=0;Slot<Pivot->GetStaticMaterials().Num();++Slot)
    {
        if(!Simple->GetStaticMaterials()[Slot].MaterialInterface||!Pivot->GetStaticMaterials()[Slot].MaterialInterface||
           Simple->GetStaticMaterials()[Slot].MaterialSlotName!=Pivot->GetStaticMaterials()[Slot].MaterialSlotName)return 15;
    }
    FImage Image,VectorImage;
    if(!Position->Source.GetMipImage(Image,0)||!Direction->Source.GetMipImage(VectorImage,0)||Image.SizeX!=VectorImage.SizeX||Image.SizeY!=VectorImage.SizeY)return 16;
    FStaticMeshAttributes Attr(B);const auto UV=Attr.GetVertexInstanceUVs();
    FString Report=FString::Printf(TEXT("LANTERN_PP_SOURCE simple=%s pivot=%s simple_mesh=%s pivot_mesh=%s vertices=%d triangles=%d slots=%d texture=%dx%d channels=%d\n"),
        SimplePath,PivotPath,*KindA,*KindB,B.Vertices().Num(),B.Triangles().Num(),Pivot->GetStaticMaterials().Num(),Image.SizeX,Image.SizeY,UV.GetNumChannels());
    Report+=FString::Printf(TEXT("LANTERN_PP_DEPENDENCY_CLOSURE source_packages=%d missing=0\n"),Seen.Num());
    Report+=FString::Printf(TEXT("LANTERN_PP_AUTHORED_MATERIAL asset=%s advanced=1 uv=%d exact_position=1 exact_direction=1\n"),MaterialPath,FMath::RoundToInt(GraphUV));
    TArray<FUVProof> Passed;
    for(int32 Index=0;Index<UV.GetNumChannels();++Index)
    {
        const FUVProof P=AuditUV(B,Image,Index);
        Report+=FString::Printf(TEXT("LANTERN_PP_UV channel=%d pivots=%d trunk=%d branches=%d leaves=%d max_influences=%d centers=%llu/%llu outside=%d status=%s\n"),
            P.UV,P.Pivots,P.Trunk,P.Branch,P.Leaves,P.MaxInfluence,P.Centered,P.Corners,P.Outside,P.Reason.IsEmpty()?TEXT("PASS"):*P.Reason);
        if(P.Reason.IsEmpty())Passed.Add(P);
    }
    if(Passed.Num()!=1||Passed[0].UV!=FMath::RoundToInt(GraphUV)){FFileHelper::SaveStringToFile(Report,*ReportPath);return 17;}
    Report+=FString::Printf(TEXT("LANTERN_PP_PREFLIGHT PASS selected_uv=%d exact_geometry=1 source_only=1\n"),Passed[0].UV);
    if(!FParse::Param(*Params,TEXT("Convert")))
        return FFileHelper::SaveStringToFile(Report,*ReportPath)?0:18;
    // Conversion is deliberately transient: a prior independently reviewed
    // exact audit is required; no original or runtime packages are saved.
    FString ApprovedPath,Approved;
    if(!FParse::Value(*Params,TEXT("ApprovedPreflight="),ApprovedPath))return 19;
    ApprovedPath=FPaths::ConvertRelativePathToFull(ApprovedPath);FPaths::NormalizeFilename(ApprovedPath);
    if(!ApprovedPath.StartsWith(Saved+TEXT("/"))||!FFileHelper::LoadFileToString(Approved,*ApprovedPath)||Approved!=Report)return 19;
    auto* Target=NewObject<USkeletalMesh>(GetTransientPackage());
    auto* Skeleton=NewObject<USkeleton>(GetTransientPackage());
    if(!NativeConvert(Pivot,Position,Passed[0].UV,Target,Skeleton))return 20;
    const FMeshDescription* Converted=Target->GetMeshDescription(0);
    if(!Converted)return 21;
    FMeshDescription Snapshot=*Converted;
    if(!SameTriangles(B,Snapshot)||Target->GetMaterials().Num()!=Pivot->GetStaticMaterials().Num())return 22;
    const FMeshNaniteSettings& StaticNanite=Pivot->GetNaniteSettings();
    const FMeshNaniteSettings& SkeletalNanite=Target->GetNaniteSettings();
    if(!FMeshNaniteSettings::StaticStruct()->CompareScriptStruct(&StaticNanite,&SkeletalNanite,0))return 22;
    for(int32 I=0;I<Target->GetMaterials().Num();++I)
        if(Target->GetMaterials()[I].MaterialInterface!=Pivot->GetStaticMaterials()[I].MaterialInterface)return 23;
    const auto& Raw=Target->GetRefSkeleton().GetRawRefBoneInfo();
    if(Raw.Num()!=Passed[0].Pivots||Raw[0].Name!=FName(TEXT("Root"))||Raw[0].ParentIndex!=INDEX_NONE)return 24;
    auto* Reference=LoadObject<USkeletalMesh>(nullptr,ReferenceWindPath);
    const auto* Wind=Reference?Reference->GetAssetUserData<UDynamicWindSkeletalData>():nullptr;
    if(!Wind||!Wind->bIsEnabled||Wind->SimulationGroups.Num()!=3||!Wind->SimulationGroups[0].bIsTrunkGroup||Wind->SimulationGroups[1].bIsTrunkGroup||Wind->SimulationGroups[2].bIsTrunkGroup)return 25;
    FDynamicWindSkeletalImportData Import;Import.SimulationGroups=Wind->SimulationGroups;Import.bIsGroundCover=false;
    // Root stays unassigned/anchored; source topology supplies trunk,
    // branch and leaf hierarchy. Actual owned authored native reference
    // group parameters are initial calibration, not invented PP radii.
    for(int32 I=1;I<Raw.Num();++I)
    {
        if(Raw[I].ParentIndex<0||Raw[I].ParentIndex>=I)return 26;
        const FString N=Raw[I].Name.ToString();
        FDynamicWindJointImportData Joint;Joint.JointName=Raw[I].Name;
        if(N.StartsWith(TEXT("Trunk")))Joint.SimulationGroupIndex=0;
        else if(N.StartsWith(TEXT("Branch")))Joint.SimulationGroupIndex=1;
        else if(N.StartsWith(TEXT("Leaf")))Joint.SimulationGroupIndex=2;
        else return 27;
        Import.Joints.Add(MoveTemp(Joint));
    }
    const auto* Native=DynamicWind::ImportSkeletalData(*Target,Import);
    if(!Native||!Native->bIsEnabled||Native->SimulationGroups.Num()!=3||Native->SimulationGroupBones.IsEmpty()||Native->BoneChains.IsEmpty())return 28;
    Report+=FString::Printf(TEXT("LANTERN_PP_TRANSIENT_CONVERSION PASS ref_bones=%d simulation_groups=%d group_bones=%d chains=%d source_triangles=%d unchanged_geometry=1 copied_materials=1 nanite=1 save=0\n"),
        Raw.Num(),Native->SimulationGroups.Num(),Native->SimulationGroupBones.Num(),Native->BoneChains.Num(),Snapshot.Triangles().Num());
    return FFileHelper::SaveStringToFile(Report,*ReportPath)?0:29;
}
