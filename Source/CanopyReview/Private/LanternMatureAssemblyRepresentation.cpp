#include "LanternAssemblyReadback.h"
#include "LanternCoverageBVH.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/NaniteAssemblyData.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "StaticMeshResources.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "HAL/IConsoleManager.h"

namespace
{
namespace Ray=LanternRayWitness;
constexpr int32 Grid=32;
constexpr int64 ExpectedUnique=885116,ExpectedExpanded=34705751;
constexpr int64 MaxTriangles=2000000;
Ray::Vec Vec(const FVector& V){return {{V.X,V.Y,V.Z}};}
Ray::Vec Vec(const FVector3f& V){return {{V.X,V.Y,V.Z}};}
FVector UEVec(Ray::Vec V){return FVector(V[0],V[1],V[2]);}

bool SourceTree(UStaticMesh* Mesh,Ray::Tree& BVH)
{
    const auto* Desc=Mesh?Mesh->GetMeshDescription(0):nullptr;
    if(!Desc||Desc->Triangles().Num()>MaxTriangles||Mesh->GetStaticMaterials().Num()>3)return false;
    const FStaticMeshConstAttributes Attr(*Desc);
    const auto Positions=Attr.GetVertexPositions();
    const auto SlotNames=Attr.GetPolygonGroupMaterialSlotNames();
    std::vector<Ray::Triangle> Triangles;Triangles.reserve(Desc->Triangles().Num());
    for(const FTriangleID ID:Desc->Triangles().GetElementIDs())
    {
        const FName Slot=SlotNames[Desc->GetTrianglePolygonGroup(ID)];
        int32 Role=INDEX_NONE;
        for(int32 I=0;I<Mesh->GetStaticMaterials().Num();++I)
            if(Mesh->GetStaticMaterials()[I].MaterialSlotName==Slot){if(Role!=INDEX_NONE)return false;Role=I;}
        const auto V=Desc->GetTriangleVertexInstances(ID);
        if(Role==INDEX_NONE||V.Num()!=3)return false;
        Triangles.push_back({Vec(Positions[Desc->GetVertexInstanceVertex(V[0])]),
            Vec(Positions[Desc->GetVertexInstanceVertex(V[1])]),Vec(Positions[Desc->GetVertexInstanceVertex(V[2])]),uint32_t(Role)});
    }
    return BVH.Build(std::move(Triangles));
}
bool BufferTree(const FStaticMeshVertexBuffers* VB,const FRawStaticIndexBuffer* IB,const FStaticMeshSectionArray* Sections,Ray::Tree& BVH,FString& Reason)
{
    if(!VB||!IB||!Sections){Reason=TEXT("buffers_missing");return false;}
    const auto& P=VB->PositionVertexBuffer;
    if(!P.GetVertexData()||IB->GetIndexDataSize()<=0||IB->GetNumIndices()%3!=0)
    {Reason=TEXT("cpu_buffer_unavailable");return false;}
    const auto Indices=IB->GetArrayView();
    if(Indices.Num()!=IB->GetNumIndices()||Indices.Num()/3>MaxTriangles)
    {Reason=TEXT("index_count_or_triangle_bound");return false;}
    std::vector<Ray::Triangle> Triangles;Triangles.reserve(Indices.Num()/3);
    // Verify sections cover every index exactly once, not merely equal count.
    TBitArray<> Covered(false,Indices.Num()/3);
    for(const auto& Section:*Sections)
    {
        if(uint32(Section.MaterialIndex)>=3||Section.FirstIndex%3||
            int64(Section.FirstIndex)+3ll*Section.NumTriangles>Indices.Num())
        {Reason=TEXT("invalid_section");return false;}
        for(uint32 I=0;I<Section.NumTriangles;++I)
        {
            const uint32 J=Section.FirstIndex+3*I;
            if(Covered[J/3]){Reason=TEXT("overlapping_section");return false;}Covered[J/3]=true;
            const uint32 A=Indices[J],B=Indices[J+1],C=Indices[J+2];
            if(A>=P.GetNumVertices()||B>=P.GetNumVertices()||C>=P.GetNumVertices())
            {Reason=TEXT("invalid_vertex");return false;}
            Triangles.push_back({Vec(P.VertexPosition(A)),Vec(P.VertexPosition(B)),Vec(P.VertexPosition(C)),uint32_t(Section.MaterialIndex)});
        }
    }
    if(int64(Triangles.size())*3!=Indices.Num()||!BVH.Build(std::move(Triangles)))
    {Reason=TEXT("incomplete_geometry");return false;}
    return true;
}
struct FSampleRay{Ray::Vec O,D;double MaxT=0;int32 Axis=0;Ray::Spans Source;};
TSharedPtr<FJsonObject> Candidate(const FStaticMeshVertexBuffers* VB,const FRawStaticIndexBuffer* IB,
    const FStaticMeshSectionArray* Sections,const TArray<FSampleRay>& Rays,const Ray::Box& Bounds)
{
    auto Out=MakeShared<FJsonObject>();Out->SetBoolField(TEXT("measured"),false);
    Ray::Tree BVH;FString Reason;
    if(IB)Out->SetNumberField(TEXT("indices"),IB->GetNumIndices());
    if(!BufferTree(VB,IB,Sections,BVH,Reason)){Out->SetStringField(TEXT("reason"),Reason);return Out;}
    Out->SetNumberField(TEXT("triangles"),BVH.Count());
    bool bOutside=false;
    TArray<TSharedPtr<FJsonValue>> BoundsDelta;
    for(int32 A=0;A<3;++A)
    {
        const double Low=BVH.Bounds().Min[A]-Bounds.Min[A],High=BVH.Bounds().Max[A]-Bounds.Max[A];
        bOutside|=Low<-.01||High>.01;
        auto Pair=MakeShared<FJsonObject>();Pair->SetNumberField(TEXT("min_delta_cm"),Low);Pair->SetNumberField(TEXT("max_delta_cm"),High);
        BoundsDelta.Add(MakeShared<FJsonValueObject>(Pair));
    }
    Out->SetBoolField(TEXT("outside_source_bounds"),bOutside);Out->SetArrayField(TEXT("bounds_delta"),BoundsDelta);
    struct FMetrics{int32 Source=0,Actual=0,Extra=0,Missing=0,Shared=0;double DepthSum=0,DepthMax=0;};
    FMetrics Metrics[3][4]; // bark, foliage, decoration and distinct total union
    for(const auto& R:Rays)
    {
        Ray::Spans C;
        if(!BVH.Trace(R.O,R.D,R.MaxT,C)){Out->SetStringField(TEXT("reason"),TEXT("ray_invalid"));return Out;}
        Ray::Span AllS,AllC;
        for(int32 Role=0;Role<3;++Role){AllS.Merge(R.Source[Role]);AllC.Merge(C[Role]);}
        for(int32 Role=0;Role<4;++Role)
        {
            const Ray::Span& A=Role==3?AllS:R.Source[Role];const Ray::Span& B=Role==3?AllC:C[Role];
            auto& M=Metrics[R.Axis][Role];
            M.Source+=int32(A.Hit());M.Actual+=int32(B.Hit());
            M.Extra+=int32(!A.Hit()&&B.Hit());M.Missing+=int32(A.Hit()&&!B.Hit());
            if(A.Hit()&&B.Hit())
            {
                ++M.Shared;const double Near=FMath::Abs(A.Near-B.Near),Far=FMath::Abs(A.Far-B.Far);
                M.DepthSum+=Near+Far;M.DepthMax=FMath::Max3(M.DepthMax,Near,Far);
            }
        }
    }
    TArray<TSharedPtr<FJsonValue>> Rows;
    const TCHAR* const Names[]={TEXT("bark"),TEXT("foliage"),TEXT("decoration"),TEXT("union")};
    for(int32 Axis=0;Axis<3;++Axis)for(int32 Role=0;Role<4;++Role)
    {
        const auto& M=Metrics[Axis][Role];auto Row=MakeShared<FJsonObject>();
        Row->SetNumberField(TEXT("axis"),Axis);Row->SetStringField(TEXT("role"),Names[Role]);
        Row->SetNumberField(TEXT("source_hits"),M.Source);Row->SetNumberField(TEXT("candidate_hits"),M.Actual);
        Row->SetNumberField(TEXT("extra_occluding_samples"),M.Extra);Row->SetNumberField(TEXT("missing_source_samples"),M.Missing);
        Row->SetNumberField(TEXT("shared_hits"),M.Shared);
        if(M.Shared){Row->SetNumberField(TEXT("mean_bidirectional_first_hit_delta_cm"),M.DepthSum/(2.*M.Shared));
            Row->SetNumberField(TEXT("max_bidirectional_first_hit_delta_cm"),M.DepthMax);}
        Rows.Add(MakeShared<FJsonValueObject>(Row));
    }
    Out->SetArrayField(TEXT("rows"),Rows);Out->SetBoolField(TEXT("measured"),true);return Out;
}
}

FString ULanternAssemblyReadback::InspectMatureTreeRepresentation(USkeletalMesh* Source,UStaticMesh* Target,const TArray<UStaticMesh*>& Parts)
{
    auto Out=MakeShared<FJsonObject>();Out->SetBoolField(TEXT("source_geometry_verified"),false);Out->SetBoolField(TEXT("representation_complete"),false);
    auto Report=[&](const TCHAR* Reason)
    {
        Out->SetStringField(TEXT("reason"),Reason);
        UE_LOG(LogTemp,Display,TEXT("LANTERN_MATURE_PROXY_RESULT reason=%s source=%d complete=%d"),Reason,
            int32(Out->GetBoolField(TEXT("source_geometry_verified"))),int32(Out->GetBoolField(TEXT("representation_complete"))));
        FString Json;const auto Writer=TJsonWriterFactory<>::Create(&Json);
        if(!FJsonSerializer::Serialize(Out,Writer))return FString();return Json;
    };
    if(!Source||!Target||Source->GetPathName()!=TEXT("/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_C.Tree_Norway_Spruce_01_C")||
        Target->GetPathName()!=TEXT("/Game/Foundry/LanternRTProxy/SM_RT_Tree_Norway_Spruce_01_C.SM_RT_Tree_Norway_Spruce_01_C")||Parts.Num()!=18)
        return Report(TEXT("exact_single_mature_tree_required"));
    Out->SetStringField(TEXT("source_asset"),Source->GetPathName());Out->SetStringField(TEXT("static_asset"),Target->GetPathName());
    if(!VerifyStaticAssembly(Source,Target,Parts))return Report(TEXT("assembly_transform_provenance_mismatch"));
    const auto& Assembly=Target->GetNaniteSettings().NaniteAssemblyData;
    if(Assembly.Nodes.Num()!=906||Assembly.Parts.Num()!=18||Target->GetStaticMaterials().Num()!=3)
        return Report(TEXT("assembly_count_mismatch"));
    const TCHAR* const RoleNames[]={TEXT("MI_Norway_Spruce_Bark_01"),TEXT("MI_Norway_Spruce_Foliage_01"),TEXT("MI_Norway_Spruce_Decorations_01")};
    for(int32 I=0;I<3;++I)if(GetNameSafe(Target->GetMaterial(I))!=RoleNames[I])return Report(TEXT("root_material_roles_mismatch"));
    TArray<UStaticMesh*> Compiling;
    if(Target->IsCompiling())Compiling.Add(Target);
    for(auto* Part:Parts)if(Part&&Part->IsCompiling())Compiling.Add(Part);
    Out->SetNumberField(TEXT("already_compiling_meshes"),Compiling.Num());
    if(Compiling.Num())FStaticMeshCompilingManager::Get().FinishCompilation(Compiling);
    if(Target->IsCompiling())return Report(TEXT("root_compilation_unfinished"));
    for(auto* Part:Parts)if(!Part||Part->IsCompiling())return Report(TEXT("part_missing_or_compilation_unfinished"));
    Ray::Tree Root;
    if(!SourceTree(Target,Root)||Root.Count()!=71915)return Report(TEXT("exact_root_source_unavailable"));
    TArray<TUniquePtr<Ray::Tree>> MeshTrees;int64 Unique=Root.Count();
    for(auto* Part:Parts)
    {
        auto Tree=MakeUnique<Ray::Tree>();if(!SourceTree(Part,*Tree))return Report(TEXT("part_source_unavailable"));
        Unique+=Tree->Count();if(Unique>MaxTriangles)return Report(TEXT("unique_source_budget_exceeded"));MeshTrees.Add(MoveTemp(Tree));
    }
    struct FInstance{int32 Part=0;FTransform Transform;int32 Remap[3]{INDEX_NONE,INDEX_NONE,INDEX_NONE};};
    TArray<FInstance> Instances;Ray::Box Bounds=Root.Bounds();int64 Expanded=Root.Count();
    for(const auto& N:Assembly.Nodes)
    {
        if(!MeshTrees.IsValidIndex(N.PartIndex)||N.TransformSpace!=ENaniteAssemblyNodeTransformSpace::Local||N.BoneInfluences.Num()!=0)
            return Report(TEXT("nonlocal_or_blended_node"));
        FInstance Item;Item.Part=N.PartIndex;Item.Transform=FTransform(N.Transform);
        if(Item.Transform.ContainsNaN()||Item.Transform.GetScale3D().GetAbsMin()<1e-6)return Report(TEXT("invalid_instance_transform"));
        const auto& Remap=Assembly.Parts[N.PartIndex].MaterialRemap;
        if(Remap.Num()!=Parts[N.PartIndex]->GetStaticMaterials().Num()||Remap.Num()>3)return Report(TEXT("node_material_remap_mismatch"));
        for(int32 I=0;I<Remap.Num();++I){if(Remap[I]<0||Remap[I]>=3)return Report(TEXT("invalid_remap_role"));Item.Remap[I]=Remap[I];}
        const auto& B=MeshTrees[N.PartIndex]->Bounds();
        for(int32 Mask=0;Mask<8;++Mask)
        {
            Ray::Vec P;for(int32 A=0;A<3;++A)P[A]=(Mask&(1<<A))?B.Max[A]:B.Min[A];
            Bounds.Add(Vec(Item.Transform.TransformPosition(UEVec(P))));
        }
        Expanded+=MeshTrees[N.PartIndex]->Count();Instances.Add(Item);
    }
    Out->SetNumberField(TEXT("unique_source_triangles"),Unique);Out->SetNumberField(TEXT("expanded_source_triangles"),Expanded);
    Out->SetNumberField(TEXT("actual_instances"),Instances.Num());
    if(Unique!=ExpectedUnique||Expanded!=ExpectedExpanded||!Bounds.Valid())return Report(TEXT("expanded_exact_count_or_bounds_mismatch"));
    Out->SetBoolField(TEXT("source_geometry_verified"),true);Out->SetNumberField(TEXT("ray_grid"),Grid);
    TArray<FSampleRay> Rays;Rays.Reserve(Grid*Grid*3);
    for(int32 A=0;A<3;++A)
    {
        const int32 X=(A+1)%3,Y=(A+2)%3;
        for(int32 J=0;J<Grid;++J)for(int32 I=0;I<Grid;++I)
        {
            FSampleRay R;R.Axis=A;R.O[A]=Bounds.Min[A]-1.;R.D[A]=1.;R.MaxT=Bounds.Max[A]-Bounds.Min[A]+2.;
            R.O[X]=Bounds.Min[X]+(I+.5)/Grid*(Bounds.Max[X]-Bounds.Min[X]);
            R.O[Y]=Bounds.Min[Y]+(J+.5)/Grid*(Bounds.Max[Y]-Bounds.Min[Y]);
            if(!Root.Trace(R.O,R.D,R.MaxT,R.Source))return Report(TEXT("root_ray_invalid"));
            // Preserve global ray parameter under exact inverse affine transform;
            // no local direction normalization, no expansion of repeated triangles.
            for(const auto& Node:Instances)
            {
                Ray::Spans Local;
                const auto O=Vec(Node.Transform.InverseTransformPosition(UEVec(R.O)));
                const auto D=Vec(Node.Transform.InverseTransformVector(UEVec(R.D)));
                if(!MeshTrees[Node.Part]->Trace(O,D,R.MaxT,Local))return Report(TEXT("part_ray_invalid"));
                for(int32 Role=0;Role<3;++Role)if(Local[Role].Hit())
                {
                    if(Node.Remap[Role]==INDEX_NONE)return Report(TEXT("unmapped_ray_role"));
                    R.Source[Node.Remap[Role]].Merge(Local[Role]);
                }
            }
            Rays.Add(R);
        }
    }
    Out->SetNumberField(TEXT("actual_source_ray_count"),Rays.Num());
    const auto* Data=Target->GetRenderData();
    if(!Data||Data->LODResources.Num()==0)return Report(TEXT("root_render_data_missing"));
    const auto& L=Data->LODResources[0];
    const auto Fallback=Candidate(&L.VertexBuffers,&L.IndexBuffer,&L.Sections,Rays,Bounds);
    Out->SetObjectField(TEXT("render_fallback"),Fallback);
    const auto* Proxy=Data->RayTracingProxy;Out->SetBoolField(TEXT("rt_proxy_exists"),Proxy!=nullptr);
    const auto& RT=Target->GetRayTracingProxySettings();
    Out->SetBoolField(TEXT("rt_proxy_requested"),RT.bEnabled);Out->SetNumberField(TEXT("rt_proxy_foliage_bias"),RT.FoliageOverOcclusionBias);
    const auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("r.RayTracing.Nanite.Mode"));
    Out->SetNumberField(TEXT("rt_nanite_mode"),Mode?Mode->GetInt():-1);
    bool bRTMeasured=false;
    if(Proxy)
    {
        Out->SetBoolField(TEXT("rt_proxy_uses_render_lods"),Proxy->bUsingRenderingLODs);
        if(Proxy->LODs.Num()>8)return Report(TEXT("rt_lod_budget"));
        TArray<TSharedPtr<FJsonValue>> RTLODs;
        for(const auto& P:Proxy->LODs)
        {
            const bool bAlias=P.VertexBuffers==&L.VertexBuffers&&P.IndexBuffer==&L.IndexBuffer&&P.Sections==&L.Sections;
            auto Row=bAlias?Fallback:Candidate(P.VertexBuffers,P.IndexBuffer,P.Sections,Rays,Bounds);
            if(bAlias)Row->SetBoolField(TEXT("rt_and_raster_same_cpu_buffers"),true);
            bRTMeasured|=Row->GetBoolField(TEXT("measured"));RTLODs.Add(MakeShared<FJsonValueObject>(Row));
        }
        Out->SetArrayField(TEXT("rt_proxy_lods"),RTLODs);
    }
    const bool bFull=Fallback->GetBoolField(TEXT("measured"))&&bRTMeasured;
    Out->SetBoolField(TEXT("representation_complete"),bFull);
    return Report(bFull?TEXT("none"):TEXT("actual_representation_partial"));
}
