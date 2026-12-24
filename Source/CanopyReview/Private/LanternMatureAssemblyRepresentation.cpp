#include "LanternAssemblyReadback.h"
#include "LanternCoverageBVH.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/NaniteAssemblyData.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "StaticMeshResources.h"
#include "Rendering/NaniteResources.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "HAL/IConsoleManager.h"

namespace
{
namespace Ray=LanternRayWitness;
constexpr int32 Grid=32;
constexpr int64 ExpectedUnique=885116,ExpectedExpanded=34705751;
constexpr int64 MaxTriangles=2000000;
constexpr uint32 QualityTarget=20000;
constexpr uint32 QualityHardCap=40000;
constexpr TCHAR QualityPath[]=TEXT("/Game/Foundry/LanternRTQuality/SM_RT_Tree_Norway_Spruce_01_C_Quality20K.SM_RT_Tree_Norway_Spruce_01_C_Quality20K");
constexpr TCHAR OriginalPath[]=TEXT("/Game/Foundry/LanternRTProxy/SM_RT_Tree_Norway_Spruce_01_C.SM_RT_Tree_Norway_Spruce_01_C");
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
    Out->SetNumberField(TEXT("cpu_position_buffer_bytes"),double(VB->PositionVertexBuffer.GetAllocatedSize()));
    Out->SetNumberField(TEXT("cpu_index_buffer_bytes"),IB->GetIndexDataSize());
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
    FMetrics Metrics[5][4]; // bark, foliage, decoration and distinct total union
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
    for(int32 Axis=0;Axis<(Rays.Num()>Grid*Grid*3?5:3);++Axis)for(int32 Role=0;Role<4;++Role)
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

static bool ExactPrivateRoot(UStaticMesh* Original,UStaticMesh* Candidate)
{
    if(!Original||!Candidate||Original->GetPathName()!=OriginalPath||Candidate->GetPathName()!=QualityPath||
        !(Original->GetNaniteSettings()==Candidate->GetNaniteSettings())||
        Original->GetStaticMaterials().Num()!=Candidate->GetStaticMaterials().Num())return false;
    for(int32 I=0;I<Original->GetStaticMaterials().Num();++I)
        if(Original->GetMaterial(I)!=Candidate->GetMaterial(I)||
            Original->GetStaticMaterials()[I].MaterialSlotName!=Candidate->GetStaticMaterials()[I].MaterialSlotName)return false;
    const auto* A=Original->GetMeshDescription(0);const auto* B=Candidate->GetMeshDescription(0);
    if(!A||!B||A->Vertices().Num()!=B->Vertices().Num()||A->Triangles().Num()!=B->Triangles().Num()||
        A->VertexInstances().Num()!=B->VertexInstances().Num()||A->PolygonGroups().Num()!=B->PolygonGroups().Num())return false;
    const FStaticMeshConstAttributes AA(*A),BB(*B);
    const auto AP=AA.GetVertexPositions(),BP=BB.GetVertexPositions();
    const auto AS=AA.GetPolygonGroupMaterialSlotNames(),BS=BB.GetPolygonGroupMaterialSlotNames();
    const auto AU=AA.GetVertexInstanceUVs(),BU=BB.GetVertexInstanceUVs();
    if(AU.GetNumChannels()!=BU.GetNumChannels())return false;
    for(const FVertexID V:A->Vertices().GetElementIDs())
        if(!B->Vertices().IsValid(V)||AP[V]!=BP[V])return false;
    for(const FVertexInstanceID V:A->VertexInstances().GetElementIDs())
    {
        if(!B->VertexInstances().IsValid(V)||A->GetVertexInstanceVertex(V)!=B->GetVertexInstanceVertex(V))return false;
        for(int32 I=0;I<AU.GetNumChannels();++I)if(AU.Get(V,I)!=BU.Get(V,I))return false;
    }
    for(const FTriangleID T:A->Triangles().GetElementIDs())
    {
        if(!B->Triangles().IsValid(T)||AS[A->GetTrianglePolygonGroup(T)]!=BS[B->GetTrianglePolygonGroup(T)])return false;
        const auto AV=A->GetTriangleVertexInstances(T),BV=B->GetTriangleVertexInstances(T);
        for(int32 I=0;I<3;++I)if(AV[I]!=BV[I])return false;
    }
    return true;
}
static bool SameRasterFallback(const FStaticMeshLODResources& A,const FStaticMeshLODResources& B)
{
    const auto& AP=A.VertexBuffers.PositionVertexBuffer;const auto& BP=B.VertexBuffers.PositionVertexBuffer;
    if(!AP.GetVertexData()||!BP.GetVertexData()||A.IndexBuffer.GetIndexDataSize()<=0||B.IndexBuffer.GetIndexDataSize()<=0||
        AP.GetNumVertices()!=BP.GetNumVertices()||A.IndexBuffer.GetNumIndices()!=B.IndexBuffer.GetNumIndices()||A.Sections.Num()!=B.Sections.Num())return false;
    for(uint32 I=0;I<AP.GetNumVertices();++I)if(AP.VertexPosition(I)!=BP.VertexPosition(I))return false;
    const auto AI=A.IndexBuffer.GetArrayView(),BI=B.IndexBuffer.GetArrayView();
    if(AI.Num()!=BI.Num())return false;
    for(int32 I=0;I<AI.Num();++I)if(AI[I]!=BI[I])return false;
    for(int32 I=0;I<A.Sections.Num();++I)
        if(A.Sections[I].FirstIndex!=B.Sections[I].FirstIndex||A.Sections[I].NumTriangles!=B.Sections[I].NumTriangles||
            A.Sections[I].MaterialIndex!=B.Sections[I].MaterialIndex)return false;
    return true;
}
FString ULanternAssemblyReadback::ConfigureMatureQualityProxy(UStaticMesh* Original,UStaticMesh* Candidate)
{
    auto Out=MakeShared<FJsonObject>();
    auto Status=[&](const TCHAR* State,const TCHAR* Reason)
    {
        Out->SetStringField(TEXT("status"),State);Out->SetStringField(TEXT("reason"),Reason);
        UE_LOG(LogTemp,Display,TEXT("LANTERN_MATURE_QUALITY_CONFIG state=%s reason=%s"),State,Reason);
        FString Json;const auto Writer=TJsonWriterFactory<>::Create(&Json);
        if(!FJsonSerializer::Serialize(Out,Writer))return FString();
        return Json;
    };
    if(!ExactPrivateRoot(Original,Candidate))return Status(TEXT("REJECTED"),TEXT("exact_private_root_mismatch"));
    if(Original->IsCompiling()||Candidate->IsCompiling())
    {
        TArray<UStaticMesh*> Pending;
        if(Original->IsCompiling())Pending.Add(Original);
        if(Candidate->IsCompiling())Pending.Add(Candidate);
        FStaticMeshCompilingManager::Get().FinishCompilation(Pending);
    }
    const auto* Data=Original->GetRenderData();
    const auto* Enabled=IConsoleManager::Get().FindConsoleVariable(TEXT("r.StaticMesh.RayTracingProxies"));
    const auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("r.RayTracing.Nanite.Mode"));
    if(!Data||!Data->NaniteResourcesPtr.IsValid()||!Enabled||Enabled->GetInt()!=1||!Mode||Mode->GetInt()!=0||
        !Original->bSupportRayTracing||!Candidate->bSupportRayTracing||Original->GetRayTracingProxySettings().bEnabled||
        !(Original->GetRayTracingProxySettings()==Candidate->GetRayTracingProxySettings()))return Status(TEXT("REJECTED"),TEXT("rt_proxy_capability_or_original_settings_mismatch"));
    // Builder uses Intermediate.NumInputTriangles as denominator, not the
    // expanded assembly count by assumption. Actual serialized Nanite resource
    // exposes that count. Request a 20k target (not a guaranteed exact cap).
    const uint32 Denominator=Data->NaniteResourcesPtr.Get()->NumInputTriangles;
    Out->SetNumberField(TEXT("actual_builder_input_triangles"),Denominator);
    if(Denominator<QualityTarget||Denominator>uint32(ExpectedExpanded))return Status(TEXT("REJECTED"),TEXT("builder_input_count_outside_bound"));
    auto Settings=Candidate->GetRayTracingProxySettings();
    Settings.bEnabled=true;Settings.FallbackTarget=ENaniteFallbackTarget::PercentTriangles;
    Settings.FallbackPercentTriangles=float(QualityTarget)/float(Denominator);
    Settings.FallbackRelativeError=0.f;Settings.FoliageOverOcclusionBias=0.f;
    Candidate->SetRayTracingProxySettings(Settings);
    Candidate->NotifyRayTracingProxySettingsChanged(); // one fresh duplicate only
    Candidate->MarkPackageDirty();

    Out->SetNumberField(TEXT("requested_target_triangles"),QualityTarget);
    Out->SetNumberField(TEXT("hard_review_cap_triangles"),QualityHardCap);
    Out->SetNumberField(TEXT("requested_fraction"),Settings.FallbackPercentTriangles);
    Out->SetNumberField(TEXT("foliage_bias"),Settings.FoliageOverOcclusionBias);
    return Status(TEXT("CONFIGURED"),TEXT("none"));
}
static FString InspectMatureTreeCore(USkeletalMesh* Source,UStaticMesh* Target,const TArray<UStaticMesh*>& Parts,UStaticMesh* Quality)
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
    if(!ULanternAssemblyReadback::VerifyStaticAssembly(Source,Target,Parts))return Report(TEXT("assembly_transform_provenance_mismatch"));
    const auto& Assembly=Target->GetNaniteSettings().NaniteAssemblyData;
    if(Assembly.Nodes.Num()!=906||Assembly.Parts.Num()!=18||Target->GetStaticMaterials().Num()!=3)
        return Report(TEXT("assembly_count_mismatch"));
    const TCHAR* const RoleNames[]={TEXT("MI_Norway_Spruce_Bark_01"),TEXT("MI_Norway_Spruce_Foliage_01"),TEXT("MI_Norway_Spruce_Decorations_01")};
    for(int32 I=0;I<3;++I)if(GetNameSafe(Target->GetMaterial(I))!=RoleNames[I])return Report(TEXT("root_material_roles_mismatch"));
    TArray<UStaticMesh*> Compiling;
    if(Target->IsCompiling())Compiling.Add(Target);
    if(Quality&&Quality->IsCompiling())Compiling.Add(Quality);
    for(auto* Part:Parts)if(Part&&Part->IsCompiling())Compiling.Add(Part);
    Out->SetNumberField(TEXT("already_compiling_meshes"),Compiling.Num());
    if(Compiling.Num())FStaticMeshCompilingManager::Get().FinishCompilation(Compiling);
    if(Target->IsCompiling()||(Quality&&Quality->IsCompiling()))return Report(TEXT("root_compilation_unfinished"));
    if(Quality&&!ExactPrivateRoot(Target,Quality))return Report(TEXT("quality_root_source_mismatch"));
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
    TArray<FSampleRay> Rays;Rays.Reserve(Grid*Grid*(Quality?5:3));
    for(int32 Axis=0;Axis<(Quality?5:3);++Axis)
    {
        const int32 A=Axis>=3?Axis-3:Axis;
        const int32 X=(A+1)%3,Y=(A+2)%3;
        Ray::Box Sampling=Bounds;
        if(Axis>=3)
        {
            Sampling=Root.Bounds();
            Sampling.Max[2]=FMath::Min(Sampling.Max[2],Sampling.Min[2]+300.);
        }
        for(int32 J=0;J<Grid;++J)for(int32 I=0;I<Grid;++I)
        {
            FSampleRay R;R.Axis=Axis;R.O[A]=Bounds.Min[A]-1.;R.D[A]=1.;R.MaxT=Bounds.Max[A]-Bounds.Min[A]+2.;
            R.O[X]=Sampling.Min[X]+(I+.5)/Grid*(Sampling.Max[X]-Sampling.Min[X]);
            R.O[Y]=Sampling.Min[Y]+(J+.5)/Grid*(Sampling.Max[Y]-Sampling.Min[Y]);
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
    if(Quality)Out->SetStringField(TEXT("root_stem_axes"),TEXT("3,4 lower 300cm original root bounds"));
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
    if(!Quality)return Report(bFull?TEXT("none"):TEXT("actual_representation_partial"));
    if(!bFull)return Report(TEXT("original_representation_unmeasured"));
    Out->SetBoolField(TEXT("representation_complete"),false);
    const auto* Q=Quality->GetRenderData();
    if(!Q||Q->LODResources.Num()==0||!Q->RayTracingProxy)return Report(TEXT("quality_rt_proxy_missing"));
    const auto& Settings=Quality->GetRayTracingProxySettings();
    Out->SetBoolField(TEXT("quality_exact_root_and_nanite_settings"),ExactPrivateRoot(Target,Quality));
    Out->SetBoolField(TEXT("quality_same_raster_fallback"),SameRasterFallback(L,Q->LODResources[0]));
    Out->SetBoolField(TEXT("quality_dedicated_proxy"),!Q->RayTracingProxy->bUsingRenderingLODs);
    Out->SetBoolField(TEXT("quality_requested"),Settings.bEnabled);
    Out->SetNumberField(TEXT("quality_bias"),Settings.FoliageOverOcclusionBias);
    Out->SetNumberField(TEXT("quality_fraction"),Settings.FallbackPercentTriangles);
    if(Data->NaniteResourcesPtr.IsValid())
        Out->SetNumberField(TEXT("quality_builder_input_triangles"),Data->NaniteResourcesPtr.Get()->NumInputTriangles);
    Out->SetNumberField(TEXT("quality_target_mode"),int32(Settings.FallbackTarget));
    if(!Settings.bEnabled||Settings.FoliageOverOcclusionBias!=0.f||
        Settings.FallbackTarget!=ENaniteFallbackTarget::PercentTriangles||Q->RayTracingProxy->bUsingRenderingLODs)
        return Report(TEXT("quality_settings_or_dedicated_buffer_mismatch"));
    if(Q->RayTracingProxy->LODs.Num()==0||Q->RayTracingProxy->LODs.Num()>8)return Report(TEXT("quality_lod_count"));
    TArray<TSharedPtr<FJsonValue>> QualityLODs;
    bool bQuality0=false;
    for(int32 I=0;I<Q->RayTracingProxy->LODs.Num();++I)
    {
        const auto& P=Q->RayTracingProxy->LODs[I];
        auto Row=MakeShared<FJsonObject>();Row->SetBoolField(TEXT("measured"),false);
        // Bound candidate count before building BVH; do not spend resources
        // measuring a wildly oversized asset.
        if(P.IndexBuffer&&P.IndexBuffer->GetNumIndices()/3<=int32(QualityHardCap))
            Row=Candidate(P.VertexBuffers,P.IndexBuffer,P.Sections,Rays,Bounds);
        else Row->SetStringField(TEXT("reason"),TEXT("quality_proxy_over_hard_cap_or_missing"));
        Row->SetNumberField(TEXT("serialized_buffer_bytes"),P.BuffersSize);
        Row->SetNumberField(TEXT("serialized_offline_bvh_bytes"),P.OfflineBVHSize);
        if(I==0)bQuality0=Row->GetBoolField(TEXT("measured"));
        QualityLODs.Add(MakeShared<FJsonValueObject>(Row));
    }
    Out->SetArrayField(TEXT("quality_rt_proxy_lods"),QualityLODs);
    Out->SetBoolField(TEXT("representation_complete"),bQuality0);
    return Report(bQuality0?TEXT("none"):TEXT("quality_lod0_unmeasured"));
}
FString ULanternAssemblyReadback::InspectMatureTreeRepresentation(USkeletalMesh* Source,UStaticMesh* Target,const TArray<UStaticMesh*>& Parts)
{
    return InspectMatureTreeCore(Source,Target,Parts,nullptr);
}
FString ULanternAssemblyReadback::InspectMatureQualityProxy(USkeletalMesh* Source,UStaticMesh* Target,const TArray<UStaticMesh*>& Parts,UStaticMesh* Candidate)
{
    if(!Candidate)return FString();
    return InspectMatureTreeCore(Source,Target,Parts,Candidate);
}
