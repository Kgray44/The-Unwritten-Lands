#include "LanternAssemblyReadback.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/NaniteAssemblyData.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "StaticMeshResources.h"
#include "DistanceFieldAtlas.h"

namespace
{
TSharedPtr<FJsonValue> Num(double N){return MakeShared<FJsonValueNumber>(N);}
TArray<TSharedPtr<FJsonValue>> TransformMatrix(const FMatrix& M)
{
    TArray<TSharedPtr<FJsonValue>> Out;
    for(int32 I=0;I<4;++I) for(int32 J=0;J<4;++J) Out.Add(Num(M.M[I][J]));
    return Out;
}
}

FString ULanternAssemblyReadback::Inspect(USkeletalMesh* Mesh)
{
    if(!Mesh || !Mesh->GetPathName().StartsWith(TEXT("/Game/Megaplant_Library/"))) return {};
    const auto& Data=Mesh->GetNaniteSettings().NaniteAssemblyData;
    const auto& Skeleton=Mesh->GetRefSkeleton();
    const auto& Local=Skeleton.GetRefBonePose();
    TArray<FTransform> Composed;Composed.SetNum(Local.Num());
    for(int32 I=0;I<Local.Num();++I)
    {
        const int32 Parent=Skeleton.GetParentIndex(I);
        if(Parent>=I) return {};
        Composed[I]=Parent==INDEX_NONE?Local[I]:Local[I]*Composed[Parent];
    }
    auto Root=MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("asset"),Mesh->GetPathName());
    Root->SetBoolField(TEXT("assembly"),Data.IsValid());
    TArray<TSharedPtr<FJsonValue>> Parts,Nodes;
    for(const auto& P:Data.Parts)
    {
        auto Obj=MakeShared<FJsonObject>();
        Obj->SetStringField(TEXT("mesh"),P.MeshObjectPath.ToString());
        TArray<TSharedPtr<FJsonValue>> Remap;
        for(int32 M:P.MaterialRemap)Remap.Add(Num(M));
        Obj->SetArrayField(TEXT("remap"),Remap);
        Parts.Add(MakeShared<FJsonValueObject>(Obj));
    }
    for(const auto& N:Data.Nodes)
    {
        if(!Data.Parts.IsValidIndex(N.PartIndex))return {};
        auto Obj=MakeShared<FJsonObject>();
        Obj->SetNumberField(TEXT("part"),N.PartIndex);
        const bool Relative=N.TransformSpace==ENaniteAssemblyNodeTransformSpace::BoneRelative;
        Obj->SetBoolField(TEXT("bone_relative"),Relative);
        const FMatrix Raw=FTransform(N.Transform).ToMatrixWithScale();
        Obj->SetArrayField(TEXT("matrix"),TransformMatrix(Raw));
        TArray<TSharedPtr<FJsonValue>> Weights;
        int32 Count=0,Bone=INDEX_NONE;
        for(const auto& B:N.BoneInfluences)
        {
            if(FMath::IsNearlyZero(B.BoneWeight))continue;
            if(!Composed.IsValidIndex(B.BoneIndex))return {};
            auto W=MakeShared<FJsonObject>();W->SetNumberField(TEXT("bone"),B.BoneIndex);W->SetNumberField(TEXT("weight"),B.BoneWeight);
            Weights.Add(MakeShared<FJsonValueObject>(W));++Count;Bone=B.BoneIndex;
        }
        Obj->SetArrayField(TEXT("weights"),Weights);
        // For rigid single-bone nodes this is exactly the rest-pose matrix
        // used by the native assembly builder. Flag blended nodes rather
        // than pretending a single transform is lossless.
        if(!Relative || Count<=1)
        {
            const FMatrix Resolved=Relative&&Count==1?Raw*Composed[Bone].ToMatrixWithScale():Raw;
            Obj->SetArrayField(TEXT("rest_matrix"),TransformMatrix(Resolved));
            const FTransform T(Resolved);
            if(T.ToMatrixWithScale().Equals(Resolved,0.001))
            {
                auto V=T.GetTranslation();auto Q=T.GetRotation();auto S=T.GetScale3D();
                Obj->SetArrayField(TEXT("translation"),{Num(V.X),Num(V.Y),Num(V.Z)});
                Obj->SetArrayField(TEXT("rotation"),{Num(Q.X),Num(Q.Y),Num(Q.Z),Num(Q.W)});
                Obj->SetArrayField(TEXT("scale"),{Num(S.X),Num(S.Y),Num(S.Z)});
            }
        }
        Nodes.Add(MakeShared<FJsonValueObject>(Obj));
    }
    Root->SetArrayField(TEXT("parts"),Parts);Root->SetArrayField(TEXT("nodes"),Nodes);
    FString Output;
    const auto Writer=TJsonWriterFactory<>::Create(&Output);
    if(!FJsonSerializer::Serialize(Root,Writer))return {};
    return Output;
}


static bool MakeStaticSettings(USkeletalMesh* Source,UStaticMesh* Target,const TArray<UStaticMesh*>& Parts,FMeshNaniteSettings& Settings)
{
    const FString Prefix=TEXT("/Game/Foundry/LanternRTProxy/");
    if(!Source || !Target || !Source->GetPathName().StartsWith(TEXT("/Game/Megaplant_Library/")) ||
       !Target->GetPathName().StartsWith(Prefix) || Target->GetName()!=TEXT("SM_RT_")+Source->GetName())return false;
    const auto& Original=Source->GetNaniteSettings().NaniteAssemblyData;
    if(!Original.IsValid() || Parts.Num()!=Original.Parts.Num()){UE_LOG(LogTemp,Error,TEXT("LANTERN_PROXY_PART_COUNT expected=%d actual=%d"),Original.Parts.Num(),Parts.Num());return false;}
    const auto& Skeleton=Source->GetRefSkeleton();
    const auto& Local=Skeleton.GetRefBonePose();
    TArray<FTransform> Composed;Composed.SetNum(Local.Num());
    for(int32 I=0;I<Local.Num();++I)
    {
        const int32 Parent=Skeleton.GetParentIndex(I);
        if(Parent>=I)return false;
        Composed[I]=Parent==INDEX_NONE?Local[I]:Local[I]*Composed[Parent];
    }
    Settings=Source->GetNaniteSettings();
    Settings.bEnabled=true;
    auto& Assembly=Settings.NaniteAssemblyData;
    for(int32 I=0;I<Parts.Num();++I)
    {
        auto* Part=Parts[I];
        if(!Part || !Part->GetPathName().StartsWith(Prefix) ||
           Part->GetName()!=TEXT("SM_RT_")+Original.Parts[I].MeshObjectPath.GetAssetName() ||
           !Part->IsNaniteEnabled() || Part->IsNaniteAssembly()) { UE_LOG(LogTemp,Error,TEXT("LANTERN_PROXY_PART_REJECT idx=%d source=%s expected=%s actual=%s enabled=%d assembly=%d"),I,*Source->GetName(),*Original.Parts[I].MeshObjectPath.GetAssetName(),Part?*Part->GetPathName():TEXT("null"),Part?int(Part->IsNaniteEnabled()):0,Part?int(Part->IsNaniteAssembly()):0);return false; }
        Assembly.Parts[I].MeshObjectPath=FSoftObjectPath(Part);
    }
    for(auto& Node:Assembly.Nodes)
    {
        if(!Assembly.Parts.IsValidIndex(Node.PartIndex))return false;
        FMatrix M=FTransform(Node.Transform).ToMatrixWithScale();
        if(Node.TransformSpace==ENaniteAssemblyNodeTransformSpace::BoneRelative)
        {
            int32 Bone=INDEX_NONE,Count=0;
            for(const auto& W:Node.BoneInfluences)if(!FMath::IsNearlyZero(W.BoneWeight))
            {
                if(!Composed.IsValidIndex(W.BoneIndex))return false;
                Bone=W.BoneIndex;++Count;
            }
            if(Count>1)return false;
            if(Count==1)M*=Composed[Bone].ToMatrixWithScale();
        }
        const FTransform T(M);
        if(!T.ToMatrixWithScale().Equals(M,0.001))return false;
        Node.Transform=FTransform3f(T);
        Node.TransformSpace=ENaniteAssemblyNodeTransformSpace::Local;
        Node.BoneInfluences.Reset();
    }
    // Source node geometry/material mapping retained; the static proxy has
    // the exact native reference pose and independently generated cards.
    return true;
}

bool ULanternAssemblyReadback::ConfigureStaticAssembly(USkeletalMesh* Source,UStaticMesh* Target,const TArray<UStaticMesh*>& Parts)
{
    FMeshNaniteSettings Settings;
    if (!MakeStaticSettings(Source,Target,Parts,Settings))return false;
    auto& Sections=Target->GetSectionInfoMap();
    const int32 Previous=Sections.GetSectionNumber(0);
    int32 Next=Previous;
    for(int32 Slot=0;Slot<Target->GetStaticMaterials().Num();++Slot)
    {
        bool Present=false;
        for(int32 I=0;I<Previous;++I)Present|=Sections.Get(0,I).MaterialIndex==Slot;
        if(!Present)Sections.Set(0,Next++,FMeshSectionInfo(Slot));
    }
    Target->SetNaniteSettings(Settings);
    Target->RecacheNaniteAssemblyReferences(true);
    if(!Target->HasCachedNaniteAssemblyReferences())return false;
    Target->PostEditChange();Target->MarkPackageDirty();
    return VerifyStaticAssembly(Source,Target,Parts);
}

bool ULanternAssemblyReadback::VerifyStaticAssembly(USkeletalMesh* Source,UStaticMesh* Target,const TArray<UStaticMesh*>& Parts)
{
    FMeshNaniteSettings Settings;
    if(!MakeStaticSettings(Source,Target,Parts,Settings))return false;
    const bool Match=Target->GetNaniteSettings().NaniteAssemblyData==Settings.NaniteAssemblyData;
    UE_LOG(LogTemp,Display,TEXT("LANTERN_PROXY_ASSEMBLY_VERIFY asset=%s active=%d match=%d actual_parts=%d actual_nodes=%d"),*Target->GetName(),int(Target->IsNaniteAssembly()),int(Match),Target->GetNaniteSettings().NaniteAssemblyData.Parts.Num(),Target->GetNaniteSettings().NaniteAssemblyData.Nodes.Num());
    return Target->IsNaniteAssembly() && Match;
}
FString ULanternAssemblyReadback::InspectStaticDistanceField(UStaticMesh* Mesh)
{
    if(!Mesh || !Mesh->GetPathName().StartsWith(TEXT("/Game/Foundry/LanternRTProxy/")) || !Mesh->IsNaniteAssembly())return {};
    const auto* Resource=Mesh->GetRenderData();
    const auto* D=Resource && Resource->LODResources.Num()>0 ? Resource->LODResources[0].DistanceFieldData : nullptr;
    auto Data=MakeShared<FJsonObject>();
    Data->SetStringField(TEXT("asset"),Mesh->GetPathName());
    Data->SetBoolField(TEXT("valid"),D && !D->bAsyncBuilding && D->IsValid());
    Data->SetBoolField(TEXT("compiling"),Mesh->IsCompiling() || (D && D->bAsyncBuilding));
    Data->SetBoolField(TEXT("assembly"),Mesh->IsNaniteAssembly());
    Data->SetNumberField(TEXT("nodes"),Mesh->GetNaniteSettings().NaniteAssemblyData.Nodes.Num());
    const auto B=Mesh->GetBoundingBox();
    Data->SetArrayField(TEXT("mesh_min"),{Num(B.Min.X),Num(B.Min.Y),Num(B.Min.Z)});
    Data->SetArrayField(TEXT("mesh_max"),{Num(B.Max.X),Num(B.Max.Y),Num(B.Max.Z)});
    if(D && D->IsValid())
    {
        const auto S=D->LocalSpaceMeshBounds;
        Data->SetArrayField(TEXT("distance_min"),{Num(S.Min.X),Num(S.Min.Y),Num(S.Min.Z)});
        Data->SetArrayField(TEXT("distance_max"),{Num(S.Max.X),Num(S.Max.Y),Num(S.Max.Z)});
        const auto V=D->Mips[0].IndirectionDimensions;
        Data->SetArrayField(TEXT("indirection_dimensions"),{Num(V.X),Num(V.Y),Num(V.Z)});
        Data->SetBoolField(TEXT("mostly_two_sided"),D->bMostlyTwoSided);
        Data->SetNumberField(TEXT("always_loaded_bytes"),D->AlwaysLoadedMip.Num());
    }
    FString Output;
    const auto Writer=TJsonWriterFactory<>::Create(&Output);
    if(!FJsonSerializer::Serialize(Data,Writer))return {};
    return Output;
}
